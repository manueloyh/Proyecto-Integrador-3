"""Real session owner + transceiver, fake SB/KNX. No physical IO."""
import asyncio
import json
from pathlib import Path
import struct
from types import SimpleNamespace
import unittest
from host_control import control, decode_reply, split_frames, PeerError, HELLO, ACTIVATE
from host_protocol import build_host_frame, parse_host_frame
from host_session import SessionState
from serial_gateway import SerialGateway
from xknx.core.connection_state import XknxConnectionState
from test_knx_tx import TxClient, RX, CONFIRM, request

class Transport:
    def __init__(self):
        self.active = False
        self.calls = []
        self.application = []
        self.txs = []
        self.done = 3
        self.mismatch = False
        self.timeout = False
        self.error = 0
        self.reset = False
        self.faults = 0
        self.failed = 0
    async def exchange(self, op, seq, epoch, raw):
        self.calls.append((op, seq, epoch, raw))
        if self.timeout:
            raise TimeoutError("injected")
        f = parse_host_frame(raw) if raw else None
        if f and f.message_type == 5:
            command = f.payload[1]
            if command == 1:
                self.active = False
            elif command == 3:
                self.active = True
            elif command == 2:
                self.active = False
        elif f and f.message_type == 4:
            self.active = False
        elif f:
            self.application.append(raw)
        if self.reset:
            self.active = False
            self.error = 3
        flags = (1 if self.done == 3 else 0) | (2 if self.active else 0)
        status = build_host_frame(5, seq & 255, struct.pack("<6BI", 1, 0x81, flags, self.done, self.failed, 3, self.faults))
        if self.error:
            status += build_host_frame(4, 255, bytes((1, self.error, 0, 255)))
        elif self.txs and self.active:
            status += self.txs.pop(0)
        return 0x83, seq + int(self.mismatch), epoch, status

class Codecs(unittest.TestCase):
    def test_shared_reference_vectors(self):
        fixture = Path(__file__).resolve().parents[4] / "tests/fixtures/kvt-v1/control-profile1.json"
        for vector in json.loads(fixture.read_text())["vectors"]:
            raw = build_host_frame(vector["type"], vector["seq"], bytes.fromhex(vector["payload"]))
            self.assertEqual(raw.hex(), vector["hex"])
        self.assertEqual(control(1, HELLO, 0x10ff).hex(), "a55a01050104000101ff10" + bytes.fromhex(json.loads(fixture.read_text())["vectors"][0]["hex"])[-2:].hex())
    def test_status_and_malformed_control(self):
        status = build_host_frame(5, 7, bytes.fromhex("01810303000300000000"))
        decoded, extra = decode_reply(status, 7)
        self.assertTrue(decoded.active)
        self.assertIsNone(extra)
        for invalid in (status[:-1], b"noise"+status, status+status, status+request()+request()):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                decode_reply(invalid, 7)
        with self.assertRaises(ValueError): decode_reply(status, 8)
        for i in range(len(status)):
            bad = bytearray(status);bad[i] ^= 128
            with self.assertRaises(ValueError): decode_reply(bytes(bad), 7)
        with self.assertRaises(ValueError): control(1, HELLO, 0)
        with self.assertRaises(ValueError): split_frames(b"x"*61)
    def test_error_is_distinct_from_tx_con(self):
        status = build_host_frame(5, 1, bytes.fromhex("01810103000300000000"))
        with self.assertRaises(PeerError) as ctx:
            decode_reply(status+build_host_frame(4, 42, bytes((1,6,1,42))), 1)
        self.assertEqual((ctx.exception.code, ctx.exception.certainty, ctx.exception.reference), (6,1,42))

class SerialTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.transport = Transport()
        self.client = TxClient()
        self.client.current_address = SimpleNamespace(raw=0x10ff)
        self.gateway = SerialGateway(self.transport, client=self.client, epoch=0x26001111)
        self.addAsyncCleanup(self.gateway.stop)
    async def test_start_closed_then_ready_activate_actual_tunnel_source(self):
        await self.gateway._sink(build_host_frame(1, 0, bytes.fromhex("bc10010002e1008130")))
        self.assertEqual(self.gateway.startup_discarded, 1)
        self.assertTrue(self.gateway._output.empty())
        await self.gateway.start()
        self.assertTrue(self.gateway.active)
        hello = parse_host_frame(self.transport.calls[0][3])
        self.assertEqual(hello.payload, bytes.fromhex("0101ff10"))
        self.assertEqual(parse_host_frame(self.transport.calls[1][3]).payload, b"\x01\x03")
        self.assertIs(self.gateway.guard.state, SessionState.ACTIVE)
    async def test_initial_connecting_is_not_a_lost_active_connection(self):
        original = self.client.start
        async def start_with_connecting():
            self.client.connection_manager.connection_state_changed(XknxConnectionState.CONNECTING)
            await asyncio.sleep(0)
            await original()
        self.client.start = start_with_connecting
        await self.gateway.start()
        self.assertTrue(self.gateway.active)
        self.assertIsNone(self.gateway.failure)

    async def test_bidirectional_kvt_and_exact_tx_con(self):
        await self.gateway.start()
        self.client.cemi_handler.handle_raw_cemi(RX)
        await asyncio.sleep(.01)
        await self.gateway.step()
        self.assertEqual(parse_host_frame(self.transport.application[0]).payload.hex(), "bc10010002e1008130")
        async def confirm():
            self.client.cemi_handler.handle_raw_cemi(CONFIRM)
        self.client.action = confirm
        self.transport.txs.append(request())
        await self.gateway.step()
        await asyncio.wait_for(self.client.send_entered.wait(), 1)
        await asyncio.sleep(.01)
        await self.gateway.step()
        self.assertEqual(self.transport.application[-1], build_host_frame(3, 42, b"\x00"))
        self.assertEqual(self.gateway.transceiver.tx.ok, 1)
    async def test_mismatch_closes_gate_and_never_replays(self):
        await self.gateway.start()
        self.transport.mismatch = True
        with self.assertRaises(ConnectionError): await self.gateway.step()
        self.assertFalse(self.gateway.active)
        with self.assertRaises(ConnectionError): await self.gateway.step()
        self.assertEqual(self.transport.application, [])
    async def test_reset_rejects_old_context(self):
        await self.gateway.start()
        self.transport.reset = True
        with self.assertRaises(PeerError): await self.gateway.step()
        self.assertFalse(self.gateway.active)
        self.assertIs(self.gateway.guard.state, SessionState.RECOVERING)
    async def test_timeout_cannot_resend_a_dequeued_command(self):
        await self.gateway.start()
        raw = build_host_frame(1, 0, bytes.fromhex("bc10010002e1008130"))
        await self.gateway._sink(raw)
        self.transport.timeout = True
        with self.assertRaises(TimeoutError): await self.gateway.step()
        self.assertTrue(self.gateway._output.empty())
        await self.gateway.stop()
        self.assertEqual(self.transport.application, [])
    async def test_queue_saturation_aborts_instead_of_losing_stop_silently(self):
        await self.gateway.start()
        raw = build_host_frame(1, 0, bytes.fromhex("bc10010002e1008130"))
        for _ in range(8): await self.gateway._sink(raw)
        with self.assertRaises(BufferError): await self.gateway._sink(raw)
        self.assertFalse(self.gateway.active)
    async def test_degraded_ready_is_not_healthy_dali(self):
        self.transport.failed = self.transport.faults = 2
        await self.gateway.start()
        self.assertTrue(self.gateway.active)
        self.assertEqual(self.gateway.last_status.snapshot.init_failed_mask, 2)
    async def test_not_ready_deadline_is_absolute(self):
        self.transport.done = 0
        self.gateway.guard._ready_timeout = .01
        with self.assertRaises(RuntimeError): await self.gateway.start()
        self.assertFalse(self.gateway.active)
    async def test_knx_disconnect_invalidates_and_cleans_callbacks(self):
        await self.gateway.start()
        await self.client.stop()
        self.assertFalse(self.gateway.active)
        await self.gateway.stop()
        self.assertIsNone(self.gateway._unregister)
    async def test_stop_is_idempotent_and_clears_queues(self):
        await self.gateway.start()
        await self.gateway.stop()
        calls = len(self.transport.calls)
        await self.gateway.stop()
        self.assertEqual(len(self.transport.calls), calls)
        self.assertTrue(self.gateway._output.empty())
