"""Enlace host KVT en memoria; sin UART ni lógica funcional KNX/DALI.

Todos los objetos se usan en un único event loop. MemoryHostLink posee el
transceiver y es su único llamador TX. Los límites y tiempos son configuración
de software obligatoria, no parámetros físicos de UART.
"""

import asyncio
from dataclasses import dataclass
import math
import time

from xknx.core.connection_state import XknxConnectionState

from host_protocol import HostStreamParser, TYPE_KNX_RX_IND, TYPE_KNX_TX_REQ, parse_host_frame
from host_session import HostSession, RecoveryReason, SessionState
from knx_tp import validate_tp_frame
from knx_transceiver import KnxTransceiver, TxError, TxBusyError, CONFIRM_TIMEOUT


class SessionNotReadyError(RuntimeError):
    """El canal protegido requiere READY vigente antes de start()."""


def _positive_int(name, value):
    if not isinstance(value, int) or isinstance(value, bool) or value < 1:
        raise ValueError(f"{name} debe ser entero positivo")


@dataclass
class ByteCounters:
    read: int = 0
    written: int = 0
    discarded: int = 0
    peak_buffered: int = 0
    largest_read: int = 0


class MemoryEndpoint:
    """Un extremo de un par creado con memory_pair().

    read(n) devuelve hasta n bytes; b'' indica cierre. write() aplica
    backpressure al llenar el buffer del par y serializa escritores. La
    cancelación de write() aborta ambos extremos para no continuar un frame
    parcialmente escrito. close() también aborta el par y despierta esperas;
    no drena datos ni permite reabrir estos mismos extremos.
    """

    def __init__(self, capacity):
        _positive_int("capacity", capacity)
        self._capacity = capacity
        self._buffer = bytearray()
        self._data = asyncio.Event()
        self._space = asyncio.Event()
        self._space.set()
        self._write_lock = asyncio.Lock()
        self._peer = None
        self._closed = False
        self.stats = ByteCounters()

    @property
    def buffered_bytes(self):
        return len(self._buffer)

    @property
    def closed(self):
        return self._closed

    async def read(self, size: int) -> bytes:
        _positive_int("size", size)
        while not self._buffer:
            if self._closed:
                return b""
            await self._data.wait()
        raw = bytes(self._buffer[:size])
        del self._buffer[:size]
        if not self._buffer:
            self._data.clear()
        self._space.set()
        self.stats.read += len(raw)
        self.stats.largest_read = max(self.stats.largest_read, len(raw))
        return raw

    async def write(self, data: bytes) -> None:
        if not isinstance(data, bytes):
            raise TypeError("write requiere bytes inmutables")
        if self._peer is None:
            raise RuntimeError("Usar memory_pair()")
        try:
            async with self._write_lock:
                offset = 0
                while True:
                    if self._closed or self._peer._closed:
                        raise ConnectionError("Sesión de bytes cerrada")
                    if offset == len(data):
                        return
                    peer = self._peer
                    room = peer._capacity - len(peer._buffer)
                    if room == 0:
                        await peer._space.wait()
                        continue
                    count = min(room, len(data) - offset)
                    peer._buffer.extend(memoryview(data)[offset:offset + count])
                    offset += count
                    self.stats.written += count
                    peer.stats.peak_buffered = max(peer.stats.peak_buffered, len(peer._buffer))
                    peer._data.set()
                    if len(peer._buffer) == peer._capacity:
                        peer._space.clear()
        except asyncio.CancelledError:
            self.close()
            raise

    def close(self) -> None:
        for endpoint in (self, self._peer):
            if endpoint is not None:
                endpoint._closed = True
                endpoint.stats.discarded += len(endpoint._buffer)
                endpoint._buffer.clear()
                endpoint._data.set()
                endpoint._space.set()


def memory_pair(capacity: int) -> tuple[MemoryEndpoint, MemoryEndpoint]:
    """Dos buffers independientes de capacity bytes, uno por sentido."""
    host, device = MemoryEndpoint(capacity), MemoryEndpoint(capacity)
    host._peer, device._peer = device, host
    return host, device


@dataclass(frozen=True)
class HostLinkEvent:
    session: int
    sequence: int | None
    reason: str


@dataclass
class HostLinkCounters:
    reads: int = 0
    polls: int = 0
    queued: int = 0
    completed: int = 0
    rejected: int = 0
    tx_errors: int = 0
    discarded: int = 0
    events_dropped: int = 0
    peak_tx_queued: int = 0
    guard_stops: int = 0
    output_discarded: int = 0


class MemoryHostLink:
    """Dueño de sesión, lectura, polling y despacho TX FIFO acotado.

    start() devuelve el extremo host para la STM32 simulada. El extremo
    dispositivo entrega RX/TX_CON mediante el sink del transceiver.

    La cola TX admite tx_queue_capacity frames EN ESPERA, más uno activo.
    Al llenarse, se rechaza la nueva petición con evento local. Una ocupación
    inesperada por otro llamador se reporta como TxBusyError sin reintentar.
    Tras un resultado incierto se respeta el bloqueo del transceiver: los
    siguientes frames generan eventos locales, no reenvíos ni nuevos status.

    events es diagnóstico Python acotado; no viaja como ERROR/STATUS KVT.
    Conserva eventos hasta el siguiente start, identificados por session.
    close() del extremo host dispara limpieza; await wait_closed() espera su
    finalización. El cierre aborta, no drena. Los contadores son acumulativos.

    session_guard es optativo para conservar ensayos de transporte existentes.
    Con guard, start exige ACTIVE y fija su contexto. Un reset/cambio de contexto
    cierra los extremos y obliga a otra sincronización antes de start. El control
    READY sigue fuera de banda: este enlace no implementa payloads STATUS/ERROR.
    """

    def __init__(
        self, *, max_payload_length: int, frame_timeout: float,
        read_size: int, stream_capacity: int, tx_queue_capacity: int,
        poll_interval: float, event_capacity: int = 32, clock=time.monotonic,
        client=None, confirm_timeout=3.0, send_timeout=3.0, shutdown_timeout=3.0,
        session_guard: HostSession | None = None,
    ):
        for name, value in (("read_size", read_size), ("stream_capacity", stream_capacity),
                            ("tx_queue_capacity", tx_queue_capacity), ("event_capacity", event_capacity)):
            _positive_int(name, value)
        if not math.isfinite(poll_interval) or poll_interval <= 0:
            raise ValueError("poll_interval debe ser positivo y finito")
        if session_guard is not None and not isinstance(session_guard, HostSession):
            raise TypeError("session_guard debe ser HostSession o None")
        self._session_guard = session_guard
        self._guard_context = None
        self._guard_lost = False
        self._guard_unsubscribe = None
        self.parser = HostStreamParser(max_payload_length=max_payload_length,
                                       frame_timeout=frame_timeout, clock=clock)
        self.stats = HostLinkCounters()
        self.events = asyncio.Queue(maxsize=event_capacity)
        self.transceiver = KnxTransceiver(
            self._host_output, client=client, confirm_timeout=confirm_timeout,
            send_timeout=send_timeout, shutdown_timeout=shutdown_timeout,
        )
        self.session = 0
        self.host = None
        self._device = None
        self._read_size = read_size
        self._stream_capacity = stream_capacity
        self._tx_queue_capacity = tx_queue_capacity
        self._poll_interval = poll_interval
        self._tx_queue = None
        self._tasks = []
        self._active = False
        self._lock = asyncio.Lock()
        self._closed = asyncio.Event()
        self._closed.set()
        self._loop = None
        self._failure = None
        self._closing_task = None

    async def start(self) -> MemoryEndpoint:
        loop = asyncio.get_running_loop()
        if self._loop is not None and self._loop is not loop:
            raise RuntimeError("Usar el mismo event loop")
        async with self._lock:
            if self._active:
                if not self._check_guard():
                    raise SessionNotReadyError("Esperar wait_closed() y sincronizar otra vez")
                if self.host.closed:
                    raise RuntimeError("Esperar wait_closed() antes de abrir otra sesión")
                return self.host
            if self._session_guard is not None:
                self._session_guard.poll()
                if self._session_guard.state is not SessionState.ACTIVE:
                    raise SessionNotReadyError("Confirmar READY vigente antes de start()")
                self._guard_context = self._session_guard.session_context
            self._guard_lost = False
            self._loop = loop
            self.parser.reset()
            while not self.events.empty():
                self.events.get_nowait()
                self.events.task_done()
                self.stats.events_dropped += 1
            self.session += 1
            self.host, self._device = memory_pair(self._stream_capacity)
            self._tx_queue = asyncio.Queue(maxsize=self._tx_queue_capacity)
            self._failure = None
            self._closed.clear()
            self._active = True
            try:
                await self.transceiver.start()
                if self._session_guard is not None:
                    self._guard_unsubscribe = (
                        self.transceiver.client.connection_manager.register_connection_state_changed_cb(
                            self._connection_changed
                        )
                    )
                    if not self.transceiver.client.connection_manager.connected.is_set():
                        self._invalidate_guard(RecoveryReason.DISCONNECTED)
                    if not self._check_guard():
                        raise SessionNotReadyError("La sesión cambió durante start()")
                self._tasks = [asyncio.create_task(self._read_loop(), name="host-read"),
                               asyncio.create_task(self._tx_loop(), name="host-tx")]
            except BaseException as error:
                self._invalidate_guard(RecoveryReason.LINK_ERROR)
                self._failure = error
                try:
                    await self._finish_close()
                except Exception:
                    pass
                raise
            return self.host

    async def stop(self) -> None:
        if self._loop is not None and self._loop is not asyncio.get_running_loop():
            raise RuntimeError("Cerrar desde el mismo event loop")
        async with self._lock:
            if self._active:
                await self._finish_close()

    async def _finish_close(self):
        # Mantener la limpieza viva aunque el llamador cancele stop(). El
        # lock de ciclo de vida sigue tomado hasta que termine la limpieza.
        task = asyncio.create_task(self._close(), name="host-cleanup")
        try:
            await asyncio.shield(task)
        except asyncio.CancelledError:
            try:
                await task
            except Exception:
                pass
            raise

    async def wait_closed(self) -> None:
        await self._closed.wait()
        if self._failure is not None:
            raise self._failure

    async def _close(self) -> None:
        self._active = False
        if (self._session_guard is not None
                and self._session_guard.session_context == self._guard_context
                and self._session_guard.state is SessionState.ACTIVE):
            self._session_guard.close()
        self._device.close()
        try:
            for task in self._tasks:
                task.cancel()
            await asyncio.gather(*self._tasks, return_exceptions=True)
            while self._tx_queue is not None and not self._tx_queue.empty():
                raw = self._tx_queue.get_nowait()
                self._tx_queue.task_done()
                self.stats.discarded += 1
                self._event(parse_host_frame(raw).sequence, "session_closed")
            await self.transceiver.stop()
        except BaseException as error:
            self._invalidate_guard(RecoveryReason.LINK_ERROR)
            self._failure = error
            raise
        finally:
            if self._guard_unsubscribe is not None:
                self._guard_unsubscribe()
                self._guard_unsubscribe = None
            self.parser.reset()
            self._tx_queue = None
            self._tasks = []
            self._closed.set()

    def _check_guard(self):
        if self._session_guard is None:
            return True
        if not self._active:
            return False
        self._session_guard.poll()
        if (self.host.closed
                and self._session_guard.session_context == self._guard_context
                and self._session_guard.state is SessionState.ACTIVE):
            self._session_guard.invalidate(RecoveryReason.DISCONNECTED)
        if (not self._guard_lost
                and self._session_guard.state is SessionState.ACTIVE
                and self._session_guard.session_context == self._guard_context):
            return True
        if not self._guard_lost:
            self._guard_lost = True
            self.stats.guard_stops += 1
            self._event(None, "host_session_invalidated")
            # Cierre sin await: bloquear bytes antiguos antes de ceder CPU.
            self._device.close()
            self._schedule_close()
        return False

    def _invalidate_guard(self, reason):
        if (self._session_guard is not None
                and self._session_guard.session_context == self._guard_context):
            if (self._session_guard.state is not SessionState.RECOVERING
                    and not (self._session_guard.state is SessionState.OFFLINE
                             and reason is RecoveryReason.DISCONNECTED)):
                self._session_guard.invalidate(reason)
            self._check_guard()

    def _connection_changed(self, state):
        if self._active and state != XknxConnectionState.CONNECTED:
            self._invalidate_guard(RecoveryReason.DISCONNECTED)

    async def _host_output(self, raw: bytes) -> None:
        if not self._check_guard():
            self.stats.output_discarded += 1
            return
        if self._session_guard is not None:
            parsed = parse_host_frame(raw)
            if parsed.message_type == TYPE_KNX_RX_IND:
                if not self._session_guard.admit_application_frame(raw):
                    self.stats.output_discarded += 1
                    self._check_guard()
                    return
        try:
            await self._device.write(raw)
        except Exception:
            self._invalidate_guard(RecoveryReason.LINK_ERROR)
            raise

    def _event(self, sequence, reason):
        try:
            self.events.put_nowait(HostLinkEvent(self.session, sequence, reason))
        except asyncio.QueueFull:
            self.stats.events_dropped += 1

    def _dispatch(self, frames):
        for raw in frames:
            parsed = parse_host_frame(raw)
            try:
                if parsed.message_type != TYPE_KNX_TX_REQ:
                    raise ValueError("not_tx_req")
                validate_tp_frame(parsed.payload)
            except (ValueError, NotImplementedError):
                self.stats.rejected += 1
                self._event(parsed.sequence, "invalid_request")
                continue
            if not self._check_guard():
                self.stats.rejected += 1
                self._event(parsed.sequence, "host_session_not_active")
                continue
            try:
                self._tx_queue.put_nowait(raw)
            except asyncio.QueueFull:
                self.stats.rejected += 1
                self._event(parsed.sequence, "queue_full")
            else:
                self.stats.queued += 1
                self.stats.peak_tx_queued = max(self.stats.peak_tx_queued, self._tx_queue.qsize())

    async def _read_loop(self):
        pending_read = None
        try:
            while self._active:
                if not self._check_guard():
                    break
                if pending_read is None:
                    pending_read = asyncio.create_task(self._device.read(self._read_size))
                done, _ = await asyncio.wait({pending_read}, timeout=self._poll_interval)
                if not self._check_guard():
                    break
                if not done:
                    self.stats.polls += 1
                    self._dispatch(self.parser.poll())
                    continue
                raw = pending_read.result()
                pending_read = None
                if not raw:
                    break
                self.stats.reads += 1
                self._dispatch(self.parser.feed(raw))
        except asyncio.CancelledError:
            raise
        except Exception as error:
            self._invalidate_guard(RecoveryReason.LINK_ERROR)
            self._failure = error
            self._event(None, "read_error")
        finally:
            if pending_read is not None:
                pending_read.cancel()
                await asyncio.gather(pending_read, return_exceptions=True)
            if self._active:
                self._invalidate_guard(RecoveryReason.DISCONNECTED)
                self._schedule_close()

    def _schedule_close(self):
        # No esperar stop() desde el reader que stop() debe cancelar.
        if self._closing_task is not None and not self._closing_task.done():
            return
        session = self.session

        async def close():
            try:
                async with self._lock:
                    if self._active and self.session == session:
                        await self._finish_close()
            except Exception:
                # _close ya registró el fallo para wait_closed().
                pass

        self._closing_task = asyncio.create_task(close(), name="host-close")

    async def _tx_loop(self):
        while True:
            raw = await self._tx_queue.get()
            sequence = parse_host_frame(raw).sequence
            try:
                if not self._check_guard():
                    self.stats.discarded += 1
                    self._event(sequence, "host_session_not_active")
                    continue
                if self._session_guard is not None:
                    if not self._session_guard.admit_application_frame(raw):
                        self.stats.discarded += 1
                        self._event(sequence, "host_session_not_active")
                        self._check_guard()
                        continue
                try:
                    result = await self.transceiver.handle_host_frame(raw)
                except (TxError, ValueError, NotImplementedError) as error:
                    self.stats.tx_errors += 1
                    self._event(sequence, type(error).__name__)
                    if isinstance(error, TxError) and not isinstance(error, TxBusyError):
                        self._invalidate_guard(RecoveryReason.TX_UNCERTAIN)
                else:
                    if not self._check_guard():
                        self.stats.discarded += 1
                        self._event(sequence, "host_session_not_active")
                    else:
                        self.stats.completed += 1
                        if (self._session_guard is not None
                                and parse_host_frame(result).payload == bytes([CONFIRM_TIMEOUT])):
                            self._invalidate_guard(RecoveryReason.TX_UNCERTAIN)
            except asyncio.CancelledError:
                self.stats.discarded += 1
                self._event(sequence, "session_closed")
                raise
            except Exception as error:
                self._invalidate_guard(RecoveryReason.LINK_ERROR)
                self.stats.tx_errors += 1
                self._failure = error
                self._event(sequence, "dispatch_error")
                self._schedule_close()
                return
            finally:
                self._tx_queue.task_done()
