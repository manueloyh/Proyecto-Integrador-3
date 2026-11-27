"""Session owner for opaque KVT over a polled PA3 bridge (ADR0007).

All GA/DPT/DALI interpretation stays in STM32. No transport retries, reconnect
or replay. One event loop owns the transceiver and bounded application queues.
"""
import asyncio
import secrets
import time
from host_protocol import parse_host_frame
from host_session import HostSession, SessionState, RecoveryReason
from host_control import control, error_frame, decode_reply, HELLO, QUERY, CLOSE, ACTIVATE
from knx_transceiver import KnxTransceiver
from xknx.core.connection_state import XknxConnectionState

class SerialGateway:
    def __init__(self, transport, *, client=None, epoch=None, ready_timeout=15., clock=time.monotonic, trace=None):
        self.transport = transport
        self.trace = trace
        self.epoch = epoch if epoch is not None else secrets.randbelow(0xffffffff) + 1
        if type(self.epoch) is not int or not 1 <= self.epoch <= 0xffffffff:
            raise ValueError("epoch must be nonzero uint32")
        self.sequence = 0
        self.guard = HostSession(ready_timeout=ready_timeout, clock=clock)
        self.transceiver = KnxTransceiver(self._sink, client=client, confirm_timeout=.5, send_timeout=.25)
        self.active = False
        self.failure = None
        self.last_status = None
        self.exchanges = 0
        self.startup_discarded = 0
        self._output = asyncio.Queue(maxsize=8)
        self._requests = asyncio.Queue(maxsize=1)
        self._worker = None
        self._tx_busy = False
        self._tx_reference = 255
        self._unregister = None
        self._rx_drop_base = 0
        self._stopped = False
        self._connected_once = False

    def _fail(self, error, reason=RecoveryReason.LINK_ERROR):
        self.failure = error
        self.active = False
        self.guard.invalidate(reason)

    def _connection(self, state):
        if state is XknxConnectionState.CONNECTED:
            self._connected_once = True
        elif self._connected_once and self.guard.state is not SessionState.OFFLINE:
            self._fail(ConnectionError("KNX tunnel disconnected"), RecoveryReason.DISCONNECTED)

    async def _sink(self, raw):
        if not self.active or self.guard.state is not SessionState.ACTIVE:
            self.startup_discarded += 1
            return
        frame = parse_host_frame(raw)
        if frame.message_type == 1 and not self.guard.admit_application_frame(raw):
            return
        if frame.message_type not in (1, 3) or len(frame.payload) > 32:
            self._fail(ValueError("Unsupported KVT direction/length"))
            raise self.failure
        try:
            self._output.put_nowait(raw)
        except asyncio.QueueFull:
            self._fail(BufferError("PC KVT queue full; session aborted"))
            raise self.failure

    async def _rpc(self, raw=b"", *, opcode=None, source=None):
        if self.sequence == 0xffffffff:
            raise ConnectionError("SB sequence exhausted; start a fresh epoch")
        self.sequence += 1
        seq = self.sequence
        if opcode is not None:
            raw = control(seq & 255, opcode, source)
        operation, sequence, epoch, payload = await self.transport.exchange(3, seq, self.epoch, raw)
        if (operation, sequence, epoch) != (0x83, seq, self.epoch):
            raise ConnectionError(f"Invalid/failed bridge reply op={operation:#x}")
        status, extra = decode_reply(payload, seq)
        self.last_status = status
        self.exchanges += 1
        return status, extra

    async def start(self):
        if self._worker is not None or self.guard.state is not SessionState.OFFLINE:
            raise RuntimeError("Create a fresh SerialGateway after close/recovery")
        self.guard.begin()
        self._unregister = self.transceiver.client.connection_manager.register_connection_state_changed_cb(self._connection)
        try:
            await self.transceiver.start()  # RX gate remains CLOSED during tunnel startup.
            source = self.transceiver.client.current_address.raw
            first = True
            while self.guard.state is not SessionState.ACTIVE:
                query = self.guard.next_status_query()
                status, extra = await self._rpc(opcode=HELLO if first else QUERY, source=source if first else None)
                first = False
                if extra is not None or status.active:
                    raise ConnectionError("Application traffic before ACTIVATE")
                self.guard.accept_status(query, status.snapshot)
                if self.guard.state is not SessionState.ACTIVE:
                    await asyncio.sleep(.1)
            status, extra = await self._rpc(opcode=ACTIVATE)
            if not status.active or extra is not None or self.failure is not None:
                raise ConnectionError("ACTIVATE not acknowledged")
            self.transceiver.discard_pending_rx()
            self._rx_drop_base = self.transceiver.rx.dropped
            self.active = True
            self._worker = asyncio.create_task(self._tx_loop(), name="serial-knx-tx")
        except BaseException as error:
            self._fail(error)
            await self.stop()
            raise

    async def _tx_loop(self):
        while True:
            raw = await self._requests.get()
            self._tx_busy = True
            self._tx_reference = parse_host_frame(raw).sequence
            try:
                await self.transceiver.handle_host_frame(raw)
            except asyncio.CancelledError:
                raise
            except Exception as error:
                self._fail(error, RecoveryReason.TX_UNCERTAIN)
                return
            finally:
                self._tx_busy = False
                self._requests.task_done()

    async def step(self):
        try:
            if not self.active or self.failure is not None:
                raise ConnectionError("Host session is closed")
            if not self.transceiver.client.connection_manager.connected.is_set():
                raise ConnectionError("KNX tunnel disconnected")
            if self.transceiver.rx.dropped != self._rx_drop_base:
                raise BufferError("KNX ingress lost data; stop instead of replay")
            raw = self._output.get_nowait() if not self._output.empty() else b""
            if raw and self.trace is not None:
                self.trace("PC->STM", raw)
            status, extra = await self._rpc(raw)
            if not status.active or not status.snapshot.ready or status.snapshot.config_valid_mask != 3:
                raise ConnectionError("MCU session reset/closed; fresh synchronization required")
            if extra is not None:
                if self.trace is not None:
                    self.trace("STM->PC", extra)
                if not self.guard.admit_application_frame(extra):
                    raise ConnectionError("TX_REQ outside READY")
                if self._tx_busy or not self._requests.empty():
                    raise BufferError("More than one STM32 TX_REQ outstanding")
                self._requests.put_nowait(extra)
            return status
        except BaseException as error:
            self._fail(error)
            raise

    async def stop(self):
        if self._stopped:
            return
        self._stopped = True
        self.active = False
        if self._worker is not None:
            self._worker.cancel()
            await asyncio.gather(self._worker, return_exceptions=True)
            self._worker = None
        try:
            if self.sequence:
                if self.failure is not None:
                    await self._rpc(error_frame(self._tx_reference, 6, 1))
                else:
                    await self._rpc(opcode=CLOSE)
        except Exception:
            pass  # Bounded best effort. MCU also expires the3s lease.
        if self._unregister is not None:
            self._unregister()
            self._unregister = None
        await self.transceiver.stop()
        for queue in (self._output, self._requests):
            while not queue.empty():
                queue.get_nowait()
        if self.failure is None:
            self.guard.close()
