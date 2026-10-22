"""Enlace host KVT en memoria; sin UART ni lógica funcional KNX/DALI.

Todos los objetos se usan en un único event loop. MemoryHostLink posee el
transceiver y es su único llamador TX. Los límites y tiempos son configuración
de software obligatoria, no parámetros físicos de UART.
"""

import asyncio
from dataclasses import dataclass
import math
import time

from host_protocol import HostStreamParser, TYPE_KNX_TX_REQ, parse_host_frame
from knx_tp import validate_tp_frame
from knx_transceiver import KnxTransceiver, TxError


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
    """

    def __init__(
        self, *, max_payload_length: int, frame_timeout: float,
        read_size: int, stream_capacity: int, tx_queue_capacity: int,
        poll_interval: float, event_capacity: int = 32, clock=time.monotonic,
        client=None, confirm_timeout=3.0, send_timeout=3.0, shutdown_timeout=3.0,
    ):
        for name, value in (("read_size", read_size), ("stream_capacity", stream_capacity),
                            ("tx_queue_capacity", tx_queue_capacity), ("event_capacity", event_capacity)):
            _positive_int(name, value)
        if not math.isfinite(poll_interval) or poll_interval <= 0:
            raise ValueError("poll_interval debe ser positivo y finito")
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
                if self.host.closed:
                    raise RuntimeError("Esperar wait_closed() antes de abrir otra sesión")
                return self.host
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
                self._tasks = [asyncio.create_task(self._read_loop(), name="host-read"),
                               asyncio.create_task(self._tx_loop(), name="host-tx")]
            except BaseException as error:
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
            self._failure = error
            raise
        finally:
            self.parser.reset()
            self._tx_queue = None
            self._tasks = []
            self._closed.set()

    async def _host_output(self, raw: bytes) -> None:
        await self._device.write(raw)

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
                if pending_read is None:
                    pending_read = asyncio.create_task(self._device.read(self._read_size))
                done, _ = await asyncio.wait({pending_read}, timeout=self._poll_interval)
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
            self._failure = error
            self._event(None, "read_error")
        finally:
            if pending_read is not None:
                pending_read.cancel()
                await asyncio.gather(pending_read, return_exceptions=True)
            if self._active:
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
                try:
                    await self.transceiver.handle_host_frame(raw)
                except (TxError, ValueError, NotImplementedError) as error:
                    self.stats.tx_errors += 1
                    self._event(sequence, type(error).__name__)
                else:
                    self.stats.completed += 1
            except asyncio.CancelledError:
                self.stats.discarded += 1
                self._event(sequence, "session_closed")
                raise
            except Exception as error:
                self.stats.tx_errors += 1
                self._failure = error
                self._event(sequence, "dispatch_error")
                self._schedule_close()
                return
            finally:
                self._tx_queue.task_done()
