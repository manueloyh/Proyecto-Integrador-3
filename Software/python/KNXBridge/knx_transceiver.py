"""Transceiver KNX/IP <-> TP <-> KVT, con ciclo de vida por instancia.

Adaptador para XKNX 3.20.0, tunneling sin threaded ni daemon_mode.
No instala parches de clase. El host_sink async recibe frames KVT completos;
no debe bloquear el event loop y debe permitir cancelación al cerrar.

TX: una petición activa; no hay cola ni reintentos automáticos. Una segunda
petición se rechaza localmente como ocupada, sin enviarla ni fabricar TX_CON.
Tras timeout, cancelación incierta o fallo de conexión se requiere stop/start.
L_Data.con confirma el enlace local, no la actuación KNX/DALI.
"""

import asyncio
from collections.abc import Awaitable, Callable
from dataclasses import dataclass
import logging

from host_protocol import (
    TYPE_KNX_RX_IND, TYPE_KNX_TX_REQ, TYPE_KNX_TX_CON,
    build_host_frame, parse_host_frame,
)
from knx_tp import cemi_to_tp, tp_to_cemi

logger = logging.getLogger(__name__)

TX_OK = 0x00
KNX_CONFIRM_ERROR = 0x01
CONFIRM_TIMEOUT = 0x02


class TxError(RuntimeError):
    """Error local de API; no tiene código KVT v1 inventado."""


class TxBusyError(TxError):
    """Hay una petición activa; la nueva no fue admitida."""


class TxUnavailableError(TxError):
    """Sin conexión lista o recuperación stop/start requerida."""


class TxTransportError(TxError):
    """Fallo de transporte; el resultado en el enlace puede ser incierto."""


class TxStoppedError(TxError):
    """Petición interrumpida por stop()."""


class TxOutputError(TxError):
    """Se obtuvo un resultado pero falló la entrega de TX_CON al host."""


@dataclass
class RxCounters:
    delivered: int = 0
    rejected: int = 0
    dropped: int = 0
    output_errors: int = 0


@dataclass
class TxCounters:
    accepted: int = 0
    ok: int = 0
    confirm_errors: int = 0
    timeouts: int = 0
    ignored_confirmations: int = 0
    rejected_confirmations: int = 0
    local_errors: int = 0
    output_errors: int = 0


@dataclass
class _PendingTx:
    sequence: int
    request: bytes
    confirmation: asyncio.Future


class _RawCemiObserver:
    """Delegar al handler existente conservando su estado y sus métodos.

    En XKNX 3.20.0 el cliente permite sustituir cemi_handler por instancia;
    el acceso raw entra por KNXIPInterface.cemi_received. Los demás métodos
    se delegan al handler original. Este acoplamiento requiere regresión al
    cambiar de versión de XKNX.
    """

    def __init__(self, original, capture):
        self.original = original
        self.capture = capture

    def __getattr__(self, name):
        return getattr(self.original, name)

    def handle_raw_cemi(self, raw_cemi: bytes) -> None:
        try:
            self.capture(raw_cemi)
        except Exception:
            # Un fallo del observador no debe interrumpir el handler XKNX.
            logger.exception("Error en observador cEMI")
        finally:
            self.original.handle_raw_cemi(raw_cemi)


class KnxTransceiver:
    """Un cliente, una cola RX y como máximo una transacción TX activa.

    queue_capacity=64 es un límite de software configurable, no un requisito
    UART. En desborde se descarta la indicación nueva y aumenta rx.dropped.
    Al cerrar se descartan las entradas pendientes; no hay garantía de entrega
    al host. Los contadores y SEQ persisten entre start/stop de este objeto.
    Los métodos de ciclo de vida se usan desde el mismo event loop. Si se
    inyecta un cliente, debe estar sin arrancar y ser de uso exclusivo.
    No se deben originar telegramas por otras APIs del cliente XKNX: cEMI
    no aporta identificador de petición. La correlación compara todos los
    campos del cEMI enviado excepto Message Code y el flag CONFIRM_ERROR.
    Una copia tardía idéntica durante un nuevo envío idéntico no es
    distinguible; requiere validación de la interfaz y no se promete dedup
    universal. Las salidas RX y TX_CON se entregan al sink serializadas;
    el sink no debe esperar métodos de este mismo transceiver.
    """

    def __init__(
        self,
        host_sink: Callable[[bytes], Awaitable[None]],
        *,
        client=None,
        gateway_ip: str = "127.0.0.1",
        gateway_port: int = 3671,
        queue_capacity: int = 64,
        shutdown_timeout: float = 3.0,
        confirm_timeout: float = 3.0,
        send_timeout: float = 3.0,
    ):
        if queue_capacity < 1:
            raise ValueError("queue_capacity debe ser positivo")
        if shutdown_timeout <= 0:
            raise ValueError("shutdown_timeout debe ser positivo")
        if confirm_timeout <= 0 or send_timeout <= 0:
            raise ValueError("Los timeouts TX deben ser positivos")
        if client is None:
            from xknx import XKNX
            from xknx.io import ConnectionConfig, ConnectionType

            client = XKNX(connection_config=ConnectionConfig(
                connection_type=ConnectionType.TUNNELING,
                gateway_ip=gateway_ip,
                gateway_port=gateway_port,
                threaded=False,
            ))
        if client.daemon_mode or client.knxip_interface.connection_config.threaded:
            raise ValueError("Se requiere XKNX sin daemon_mode ni threaded")
        self.client = client
        self.rx = RxCounters()
        self.tx = TxCounters()
        self._host_sink = host_sink
        self._queue_capacity = queue_capacity
        self._shutdown_timeout = shutdown_timeout
        self._confirm_timeout = confirm_timeout
        self._send_timeout = send_timeout
        self._sequence = 0
        self._lock = asyncio.Lock()
        self._output_lock = asyncio.Lock()
        self._loop = None
        self._queue = None
        self._worker = None
        self._observer = None
        self._active = False
        self._ready = False
        self._pending_tx = None
        self._tx_task = None
        self._tx_blocked = False
        self._tx_disconnected = False
        self._unregister_connection = None
        self._close_failed = False

    async def start(self) -> None:
        loop = asyncio.get_running_loop()
        if self._loop is not None and self._loop is not loop:
            raise RuntimeError("Usar el mismo event loop durante toda la vida del objeto")
        async with self._lock:
            if self._active:
                return
            if self._close_failed:
                raise TxUnavailableError("Cierre anterior fallido; crear otro cliente/transceiver")
            self._loop = loop
            self._queue = asyncio.Queue(maxsize=self._queue_capacity)
            self._observer = _RawCemiObserver(self.client.cemi_handler, self._capture)
            self.client.cemi_handler = self._observer
            self._active = True
            self._worker = asyncio.create_task(self._receive_loop(), name="knx-kvt-rx")
            try:
                self._unregister_connection = (
                    self.client.connection_manager.register_connection_state_changed_cb(
                        self._connection_changed
                    )
                )
                await self.client.start()
                self._tx_blocked = False
                self._tx_disconnected = False
                self._ready = True
            except BaseException:
                try:
                    await self._close()
                except Exception:
                    logger.exception("Error limpiando un arranque XKNX fallido")
                raise

    def discard_pending_rx(self) -> None:
        """Discard startup indications while the owner's application gate is closed.

        Same event loop only; no await between this call and enabling that gate.
        Does not reset SEQ, consume confirmations or alter mapping.
        """
        if self._queue is not None:
            while not self._queue.empty():
                self._queue.get_nowait()
                self._queue.task_done()
                self.rx.dropped += 1

    async def stop(self) -> None:
        if self._loop is not None and self._loop is not asyncio.get_running_loop():
            raise RuntimeError("Cerrar desde el mismo event loop")
        async with self._lock:
            if self._active:
                await self._close()

    async def _close(self) -> None:
        self._active = False
        self._ready = False
        completed = False
        try:
            if self._tx_task is not None:
                task = self._tx_task
                task.cancel()
                try:
                    await task
                except (asyncio.CancelledError, TxError):
                    pass
                self._tx_task = None
            if self._worker is not None:
                self._worker.cancel()
                try:
                    await self._worker
                except asyncio.CancelledError:
                    pass
            await asyncio.wait_for(self.client.stop(), timeout=self._shutdown_timeout)
            completed = True
        finally:
            self._close_failed = not completed
            if self._unregister_connection is not None:
                self._unregister_connection()
                self._unregister_connection = None
            # No sobrescribir un reemplazo hecho por otro componente.
            if self.client.cemi_handler is self._observer:
                self.client.cemi_handler = self._observer.original
            if self._queue is not None:
                self.rx.dropped += self._queue.qsize()
            self._queue = None
            self._worker = None
            self._observer = None

    def _capture(self, raw_cemi: bytes) -> None:
        if not self._active or not raw_cemi:
            return
        if raw_cemi[0] == 0x2E:
            self._capture_confirmation(bytes(raw_cemi))
            return
        if raw_cemi[0] != 0x29:
            return
        try:
            self._queue.put_nowait(bytes(raw_cemi))
        except asyncio.QueueFull:
            self.rx.dropped += 1
            logger.warning("Cola RX llena; indicación descartada (total=%d)", self.rx.dropped)

    async def _receive_loop(self) -> None:
        while True:
            raw = await self._queue.get()
            try:
                try:
                    tp = cemi_to_tp(raw)
                except (ValueError, NotImplementedError) as error:
                    self.rx.rejected += 1
                    logger.warning("Indicación cEMI rechazada: %s", error)
                    continue
                frame = build_host_frame(TYPE_KNX_RX_IND, self._sequence, tp)
                self._sequence = (self._sequence + 1) & 0xFF
                try:
                    await self._emit(frame)
                except asyncio.CancelledError:
                    self.rx.dropped += 1
                    raise
                except Exception:
                    self.rx.output_errors += 1
                    logger.exception("Error entregando KVT al host")
                else:
                    self.rx.delivered += 1
            finally:
                self._queue.task_done()

    async def _emit(self, frame: bytes) -> None:
        async with self._output_lock:
            await self._host_sink(frame)

    def _connection_changed(self, state) -> None:
        from xknx.core.connection_state import XknxConnectionState

        if self._ready and state != XknxConnectionState.CONNECTED:
            self._tx_blocked = True
            self._tx_disconnected = True
            if self._tx_task is not None:
                self._tx_task.cancel()

    def _capture_confirmation(self, raw: bytes) -> None:
        try:
            # Usar el validador estructural existente; no interpretar APCI/DPT.
            cemi_to_tp(b"\x29" + raw[1:])
        except (ValueError, NotImplementedError):
            self.tx.rejected_confirmations += 1
            return
        pending = self._pending_tx
        if (
            pending is None
            or pending.confirmation.done()
            or (raw[2] & 0xFE) != (pending.request[2] & 0xFE)
            or raw[3:] != pending.request[3:]
        ):
            self.tx.ignored_confirmations += 1
            return
        pending.confirmation.set_result(KNX_CONFIRM_ERROR if raw[2] & 1 else TX_OK)

    async def handle_host_frame(self, raw: bytes) -> bytes:
        """Procesar un frame KVT completo TX_REQ y entregar/devolver TX_CON.

        Valida KVT/TP antes de admitir. Levanta ValueError para entrada
        inválida o tipo no TX_REQ; TxError para rechazo o fallo local.
        00/01 proceden de L_Data.con; 02 indica ausencia de confirmación
        tras finalizar send_cemi. La devolución no es una segunda entrega:
        el frame ya fue enviado al host_sink. No hay formato ERROR/STATUS
        definido aún; esos fallos se comunican al llamador por excepciones.
        """
        if self._loop is not asyncio.get_running_loop() or not self._ready or self._tx_blocked:
            raise TxUnavailableError("TX no disponible; iniciar o recuperar con stop/start")
        if self._tx_task is not None:
            raise TxBusyError("Ya existe una solicitud TX activa")
        parsed = parse_host_frame(raw)
        if parsed.message_type != TYPE_KNX_TX_REQ:
            raise ValueError("Se esperaba KVT KNX_TX_REQ")
        raw_cemi = tp_to_cemi(parsed.payload)
        from xknx.cemi.cemi_frame import CEMIFrame

        try:
            cemi = CEMIFrame.from_knx(raw_cemi)
        except Exception as error:
            raise ValueError("TP no representable por XKNX 3.20.0") from error
        # Comparar con la serialización efectiva que recibirá send_cemi.
        request = cemi.to_knx()
        self.tx.accepted += 1
        task = asyncio.create_task(self._transmit(parsed.sequence, request, cemi), name="knx-kvt-tx")
        self._tx_task = task
        try:
            return await asyncio.shield(task)
        except asyncio.CancelledError:
            self._tx_blocked = True
            task.cancel()
            try:
                await task
            except (asyncio.CancelledError, TxError):
                pass
            if task.cancelled():
                self.tx.local_errors += 1
                if not self._active:
                    raise TxStoppedError("TX interrumpido antes de iniciar el envío") from None
                if self._tx_disconnected:
                    raise TxTransportError("Conexión perdida antes de iniciar el envío") from None
            raise
        finally:
            if self._tx_task is task:
                self._tx_task = None

    async def _transmit(self, sequence: int, request: bytes, cemi) -> bytes:
        future = asyncio.get_running_loop().create_future()
        self._pending_tx = _PendingTx(sequence, request, future)
        try:
            try:
                await asyncio.wait_for(
                    self.client.knxip_interface.send_cemi(cemi), timeout=self._send_timeout,
                )
            except Exception as error:
                self._tx_blocked = True
                self.tx.local_errors += 1
                raise TxTransportError("Fallo de envío KNX/IP; resultado incierto") from error
            try:
                status = await asyncio.wait_for(future, timeout=self._confirm_timeout)
            except TimeoutError:
                status = CONFIRM_TIMEOUT
                self._tx_blocked = True
            self._pending_tx = None
            if status == TX_OK:
                self.tx.ok += 1
            elif status == KNX_CONFIRM_ERROR:
                self.tx.confirm_errors += 1
            else:
                self.tx.timeouts += 1
            frame = build_host_frame(TYPE_KNX_TX_CON, sequence, bytes([status]))
            try:
                await self._emit(frame)
            except Exception as error:
                self.tx.output_errors += 1
                raise TxOutputError("No se pudo entregar TX_CON al host") from error
            return frame
        except asyncio.CancelledError:
            self._tx_blocked = True
            self.tx.local_errors += 1
            if not self._active:
                raise TxStoppedError("TX interrumpido al cerrar") from None
            if self._tx_disconnected:
                raise TxTransportError("Conexión perdida durante TX") from None
            raise
        finally:
            self._pending_tx = None
            if not future.done():
                future.cancel()
