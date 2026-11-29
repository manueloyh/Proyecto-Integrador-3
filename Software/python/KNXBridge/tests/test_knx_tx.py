"""TX serializado y correlación con dobles de KNX/IP, sin red real."""

import asyncio
from types import SimpleNamespace
import unittest
from unittest.mock import AsyncMock, patch

from xknx.core.connection_manager import ConnectionManager
from xknx.core.connection_state import XknxConnectionState

from host_protocol import HostStreamParser, build_host_frame, parse_host_frame
from knx_tp import knx_tp_checksum
from knx_transceiver import (
    KnxTransceiver, TxBusyError, TxUnavailableError,
    TxTransportError, TxStoppedError, TxOutputError,
)

TP = bytes.fromhex("BC10FF0003E10081CF")
REQUEST = bytes.fromhex("1100BCE010FF0003010081")
CONFIRM = bytes.fromhex("2E00BCE010FF0003010081")
RX = bytes.fromhex("2900BCE010010002010081")


def request(sequence=0x2A, tp=TP):
    return build_host_frame(2, sequence, tp)


class TxClient:
    def __init__(self):
        self.daemon_mode = False
        self.connection_manager = ConnectionManager()
        self.received = []
        self.cemi_handler = SimpleNamespace(handle_raw_cemi=self.received.append)
        self.knxip_interface = SimpleNamespace(
            connection_config=SimpleNamespace(threaded=False), send_cemi=self.send_cemi,
        )
        self.sent = []
        self.send_entered = asyncio.Event()
        self.action = None

    async def start(self):
        self.connection_manager.connection_state_changed(XknxConnectionState.CONNECTED)

    async def stop(self):
        self.connection_manager.connection_state_changed(XknxConnectionState.DISCONNECTED)

    async def send_cemi(self, cemi):
        self.sent.append(cemi.to_knx())
        self.send_entered.set()
        if self.action:
            await self.action()


class TxTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.client = TxClient()
        self.output = []

        async def sink(raw):
            self.output.append(raw)

        self.bridge = KnxTransceiver(sink, client=self.client,
                                     confirm_timeout=1.0, send_timeout=1.0)
        self.addAsyncCleanup(self.bridge.stop)
        await self.bridge.start()

    def confirm(self, raw=CONFIRM):
        self.client.cemi_handler.handle_raw_cemi(raw)

    async def begin(self, raw=None):
        self.client.send_entered.clear()
        task = asyncio.create_task(self.bridge.handle_host_frame(raw or request()))
        await asyncio.wait_for(self.client.send_entered.wait(), 1)
        return task

    async def immediate_confirmation(self):
        self.confirm()

    async def test_exact_historical_nominal_cycle(self):
        self.client.action = self.immediate_confirmation
        result = await self.bridge.handle_host_frame(
            bytes.fromhex("A55A01022A0900BC10FF0003E10081CF0B2B"),
        )
        expected = bytes.fromhex("A55A01032A010000B7CD")
        self.assertEqual(self.client.sent, [REQUEST])
        self.assertEqual(self.output, [expected])
        self.assertEqual(result, expected)
        self.assertEqual(self.client.received, [CONFIRM])
        self.assertEqual(self.bridge.tx.ok, 1)

    async def test_off_feedback_cycle(self):
        confirmation = bytes.fromhex("2E00BCE010FF0003010080")

        async def confirm_off():
            self.confirm(confirmation)

        self.client.action = confirm_off
        result = await self.bridge.handle_host_frame(
            bytes.fromhex("A55A01022A0900BC10FF0003E10080CE1B08"),
        )
        expected = bytes.fromhex("A55A01032A010000B7CD")
        self.assertEqual(self.client.sent, [bytes.fromhex("1100BCE010FF0003010080")])
        self.assertEqual(self.output, [expected])
        self.assertEqual(result, expected)
        self.assertEqual(self.client.received, [confirmation])
        self.assertEqual(self.bridge.tx.accepted, 1)
        self.assertEqual(self.bridge.tx.ok, 1)

    async def test_on_confirmation_does_not_complete_off_request(self):
        async def confirm_on_then_off():
            self.confirm(CONFIRM)
            self.assertEqual(self.output, [])
            self.assertEqual(self.bridge.tx.ok, 0)
            self.confirm(bytes.fromhex("2E00BCE010FF0003010080"))

        self.client.action = confirm_on_then_off
        result = await self.bridge.handle_host_frame(
            bytes.fromhex("A55A01022A0900BC10FF0003E10080CE1B08"),
        )
        expected = bytes.fromhex("A55A01032A010000B7CD")
        self.assertEqual(result, expected)
        self.assertEqual(self.output, [expected])
        self.assertEqual(self.bridge.tx.ignored_confirmations, 1)
        self.assertEqual(self.bridge.tx.ok, 1)

    async def test_fragmented_bidirectional_stream_with_rx_and_tx(self):
        host_input = HostStreamParser(max_payload_length=9, frame_timeout=1)
        host_output = HostStreamParser(max_payload_length=9, frame_timeout=1)
        recovered_output = []

        async def sink(raw):
            for offset in range(0, len(raw), 3):
                recovered_output.extend(host_output.feed(raw[offset:offset + 3]))

        async def receive_and_confirm():
            self.confirm(RX)
            self.confirm()

        self.bridge._host_sink = sink
        self.client.action = receive_and_confirm
        bad = bytearray(request(7))
        bad[-1] ^= 1
        stream = b"\xFF\x00" + bytes(bad) + request(0xFF) + request(0)
        recovered_input = []
        for offset in range(0, len(stream), 5):
            recovered_input.extend(host_input.feed(stream[offset:offset + 5]))
        for raw in recovered_input:
            await self.bridge.handle_host_frame(raw)
        await asyncio.wait_for(self.bridge._queue.join(), 1)
        frames = [parse_host_frame(raw) for raw in recovered_output]
        self.assertEqual([frame.sequence for frame in frames if frame.message_type == 3], [0xFF, 0])
        self.assertEqual([frame.payload for frame in frames if frame.message_type == 3], [b"\x00"] * 2)
        self.assertEqual([frame.sequence for frame in frames if frame.message_type == 1], [0, 1])
        self.assertEqual(self.client.sent, [REQUEST, REQUEST])
        self.assertEqual(host_input.stats.crc_errors, 1)
        self.assertEqual(host_input.buffered_bytes, 0)
        self.assertEqual(host_output.buffered_bytes, 0)

    async def test_negative_confirmation_returns_status_one(self):
        async def negative():
            self.confirm(CONFIRM[:2] + b"\xBD" + CONFIRM[3:])

        self.client.action = negative
        result = parse_host_frame(await self.bridge.handle_host_frame(request(17)))
        self.assertEqual((result.message_type, result.sequence, result.payload), (3, 17, b"\x01"))
        self.assertEqual(self.bridge.tx.confirm_errors, 1)

    async def test_confirmation_can_arrive_before_send_returns(self):
        release = asyncio.Event()

        async def confirm_then_wait():
            self.confirm()
            await release.wait()

        self.client.action = confirm_then_wait
        task = await self.begin()
        self.assertEqual(self.output, [])
        self.assertFalse(task.done())
        release.set()
        self.assertEqual(parse_host_frame(await task).payload, b"\x00")

    async def test_tunneling_send_alone_never_means_tx_ok(self):
        self.bridge._confirm_timeout = 0.01
        task = await self.begin()
        self.assertEqual(self.output, [])
        result = parse_host_frame(await task)
        self.assertEqual((result.sequence, result.payload), (42, b"\x02"))
        self.assertEqual(self.bridge.tx.ok, 0)
        self.assertEqual(self.bridge.tx.timeouts, 1)

    async def test_timeout_blocks_identical_request_and_ignores_late_confirm(self):
        self.bridge._confirm_timeout = 0.01
        await self.bridge.handle_host_frame(request())
        self.confirm()
        with self.assertRaises(TxUnavailableError):
            await self.bridge.handle_host_frame(request(43))
        self.assertEqual(len(self.client.sent), 1)
        self.assertEqual(len(self.output), 1)
        self.assertEqual(self.bridge.tx.ignored_confirmations, 1)

    async def test_stop_start_recovers_after_timeout(self):
        self.bridge._confirm_timeout = 0.01
        await self.bridge.handle_host_frame(request())
        await self.bridge.stop()
        await self.bridge.start()
        # An old indication while idle is not carried into the next request.
        self.confirm()
        self.client.action = self.immediate_confirmation
        result = parse_host_frame(await self.bridge.handle_host_frame(request(43)))
        self.assertEqual((result.sequence, result.payload), (43, b"\x00"))

    async def test_second_simultaneous_request_is_rejected_without_send(self):
        first = await self.begin()
        with self.assertRaises(TxBusyError):
            await self.bridge.handle_host_frame(request(43))
        self.confirm()
        self.assertEqual(parse_host_frame(await first).sequence, 42)
        self.assertEqual(len(self.client.sent), 1)
        self.assertEqual(self.bridge.tx.accepted, 1)

    async def test_sequential_requests_preserve_seq_ff_zero_and_reuse(self):
        self.client.action = self.immediate_confirmation
        for sequence in (0xFE, 0xFF, 0, 0x2A, 0x2A):
            result = parse_host_frame(await self.bridge.handle_host_frame(request(sequence)))
            self.assertEqual((result.sequence, result.payload), (sequence, b"\x00"))
        self.assertEqual(len(self.output), 5)

    async def test_other_telegram_fields_do_not_confirm_current_request(self):
        task = await self.begin()
        for offset in (2, 3, 4, 5, 6, 7, 9, 10):
            raw = bytearray(CONFIRM)
            raw[offset] ^= 0x04 if offset == 2 else 0x10 if offset == 3 else 1
            self.confirm(bytes(raw))
        self.assertEqual(self.output, [])
        self.assertEqual(self.bridge.tx.ignored_confirmations, 8)
        self.confirm()
        self.assertEqual(parse_host_frame(await task).payload, b"\x00")

    async def test_malformed_and_unsupported_confirmations_do_not_complete_tx(self):
        task = await self.begin()
        frames = (
            b"\x2E", CONFIRM[:-1], CONFIRM + b"\x00",
            CONFIRM[:1] + b"\x01" + CONFIRM[2:],
            CONFIRM[:2] + b"\x3C" + CONFIRM[3:],
            CONFIRM[:3] + b"\xE1" + CONFIRM[4:],
            CONFIRM[:8] + b"\x11" + CONFIRM[9:],
        )
        for raw in frames:
            self.confirm(raw)
        self.assertEqual(self.bridge.tx.rejected_confirmations, len(frames))
        self.assertFalse(task.done())
        self.confirm()
        await task

    async def test_duplicate_confirmation_is_ignored(self):
        async def duplicate():
            self.confirm()
            self.confirm(CONFIRM[:2] + b"\xBD" + CONFIRM[3:])

        self.client.action = duplicate
        await self.bridge.handle_host_frame(request())
        self.confirm()
        self.assertEqual(len(self.output), 1)
        self.assertEqual(self.bridge.tx.ok, 1)
        self.assertEqual(self.bridge.tx.ignored_confirmations, 2)

    async def test_previous_different_confirmation_does_not_confirm_next(self):
        self.client.action = self.immediate_confirmation
        await self.bridge.handle_host_frame(request())
        self.client.action = None
        body = TP[:-2] + b"\x80"
        off = body + bytes([knx_tp_checksum(body)])
        task = await self.begin(request(43, off))
        self.confirm()
        self.assertFalse(task.done())
        self.confirm(CONFIRM[:-1] + b"\x80")
        self.assertEqual(parse_host_frame(await task).sequence, 43)

    async def test_rx_continues_while_tx_waits(self):
        task = await self.begin()
        self.confirm(RX)
        await asyncio.wait_for(self.bridge._queue.join(), 1)
        self.assertEqual(parse_host_frame(self.output[0]).message_type, 1)
        self.confirm()
        await task
        self.assertEqual([parse_host_frame(raw).message_type for raw in self.output], [1, 3])

    async def test_rx_overflow_does_not_drop_tx_confirmation(self):
        self.bridge._queue._maxsize = 1
        task = await self.begin()
        with self.assertLogs("knx_transceiver", level="WARNING"):
            self.confirm(RX)
            self.confirm(RX)
        self.confirm()
        self.assertEqual(parse_host_frame(await task).payload, b"\x00")
        self.assertEqual(self.bridge.rx.dropped, 1)

    async def test_kvt_and_tp_validation_before_send(self):
        corrupted = bytearray(request())
        corrupted[-1] ^= 1
        invalid_frames = (
            b"", bytes(corrupted), build_host_frame(1, 42, TP),
            build_host_frame(0x99, 42, TP), request(tp=b""),
            request(tp=TP[:-1] + b"\x00"),
        )
        for raw in invalid_frames:
            with self.subTest(raw=raw.hex()):
                with self.assertRaises(ValueError):
                    await self.bridge.handle_host_frame(raw)
        self.assertEqual(self.client.sent, [])
        self.assertEqual(self.output, [])
        self.assertEqual(self.bridge.tx.accepted, 0)

    async def test_send_failure_blocks_tx_without_invented_status(self):
        async def fail():
            raise OSError("connection lost")

        self.client.action = fail
        with self.assertRaises(TxTransportError):
            await self.bridge.handle_host_frame(request())
        self.confirm()
        self.assertEqual(self.output, [])
        with self.assertRaises(TxUnavailableError):
            await self.bridge.handle_host_frame(request(43))

    async def test_send_timeout_is_not_confirmation_timeout(self):
        self.bridge._send_timeout = 0.01
        async def hang():
            await asyncio.Event().wait()

        self.client.action = hang
        with self.assertRaises(TxTransportError):
            await self.bridge.handle_host_frame(request())
        self.assertEqual(self.output, [])
        self.assertEqual(self.bridge.tx.timeouts, 0)
        self.assertEqual(self.bridge.tx.local_errors, 1)

    async def test_send_failure_after_confirmation_is_still_local_failure(self):
        async def fail_after_confirm():
            self.confirm()
            raise OSError("no tunneling ack")

        self.client.action = fail_after_confirm
        with self.assertRaises(TxTransportError):
            await self.bridge.handle_host_frame(request())
        self.assertEqual(self.output, [])

    async def test_disconnect_during_wait_interrupts_tx_and_requires_restart(self):
        task = await self.begin()
        self.client.connection_manager.connection_state_changed(XknxConnectionState.DISCONNECTED)
        with self.assertRaises(TxTransportError):
            await task
        self.client.connection_manager.connection_state_changed(XknxConnectionState.CONNECTED)
        with self.assertRaises(TxUnavailableError):
            await self.bridge.handle_host_frame(request(43))
        self.assertEqual(self.output, [])

    async def test_disconnect_during_send_cancels_transport(self):
        stopped = asyncio.Event()

        async def hang():
            try:
                await asyncio.Event().wait()
            finally:
                stopped.set()

        self.client.action = hang
        task = await self.begin()
        self.client.connection_manager.connection_state_changed(XknxConnectionState.DISCONNECTED)
        with self.assertRaises(TxTransportError):
            await task
        self.assertTrue(stopped.is_set())

    async def test_stop_cancels_pending_tx_without_tx_ok(self):
        task = await self.begin()
        await self.bridge.stop()
        with self.assertRaises(TxStoppedError):
            await task
        self.assertEqual(self.output, [])
        self.assertIsNone(self.bridge._pending_tx)
        self.assertEqual(len(self.client.connection_manager._connection_state_changed_cbs), 0)

    async def test_caller_cancellation_blocks_until_restart(self):
        task = await self.begin()
        task.cancel()
        with self.assertRaises(asyncio.CancelledError):
            await task
        self.confirm()
        with self.assertRaises(TxUnavailableError):
            await self.bridge.handle_host_frame(request(43))
        self.assertIsNone(self.bridge._pending_tx)
        self.assertEqual(self.output, [])

    async def test_output_failure_is_local_and_does_not_retry_knx(self):
        async def fail(raw):
            raise OSError("host disconnected")

        self.bridge._host_sink = fail
        self.client.action = self.immediate_confirmation
        with self.assertRaises(TxOutputError):
            await self.bridge.handle_host_frame(request())
        self.assertEqual(len(self.client.sent), 1)
        self.assertEqual(self.bridge.tx.ok, 1)
        self.assertEqual(self.bridge.tx.output_errors, 1)

    async def test_rx_and_tx_output_callbacks_are_serialized(self):
        entered = asyncio.Event()
        release = asyncio.Event()
        active = 0
        maximum = 0

        async def sink(raw):
            nonlocal active, maximum
            active += 1
            maximum = max(maximum, active)
            if parse_host_frame(raw).message_type == 1:
                entered.set()
                await release.wait()
            self.output.append(raw)
            active -= 1

        self.bridge._host_sink = sink
        self.confirm(RX)
        await asyncio.wait_for(entered.wait(), 1)
        self.client.action = self.immediate_confirmation
        task = await self.begin()
        # Sink lock, rather than an arbitrary sleep, decides delivery order.
        release.set()
        await task
        self.assertEqual(maximum, 1)
        self.assertEqual([parse_host_frame(raw).message_type for raw in self.output], [1, 3])

    async def test_tx_unavailable_when_stopped(self):
        await self.bridge.stop()
        with self.assertRaises(TxUnavailableError):
            await self.bridge.handle_host_frame(request())

    async def test_connection_callback_not_duplicated_after_restart(self):
        for _ in range(2):
            self.assertEqual(len(self.client.connection_manager._connection_state_changed_cbs), 1)
            await self.bridge.stop()
            self.assertEqual(len(self.client.connection_manager._connection_state_changed_cbs), 0)
            await self.bridge.start()

    async def test_stop_before_tx_task_runs_does_not_send(self):
        task = asyncio.create_task(self.bridge.handle_host_frame(request()))
        await asyncio.sleep(0)
        await self.bridge.stop()
        with self.assertRaises(TxStoppedError):
            await task
        self.assertEqual(self.client.sent, [])
        self.assertEqual(self.output, [])

    async def test_disconnect_before_tx_task_runs_does_not_send(self):
        task = asyncio.create_task(self.bridge.handle_host_frame(request()))
        await asyncio.sleep(0)
        self.client.connection_manager.connection_state_changed(XknxConnectionState.DISCONNECTED)
        with self.assertRaises(TxTransportError):
            await task
        self.assertEqual(self.client.sent, [])
        self.assertEqual(self.output, [])

    async def test_stop_failure_does_not_allow_recovery_on_uncertain_session(self):
        async def fail_stop():
            raise OSError("close failed")

        self.client.stop = fail_stop
        with self.assertRaises(OSError):
            await self.bridge.stop()
        with self.assertRaises(TxUnavailableError):
            await self.bridge.start()

    async def test_real_xknx_handler_positive_and_negative_confirmation(self):
        from xknx import XKNX
        from xknx.io.knxip_interface import KNXIPInterface

        client = XKNX()
        original = client.cemi_handler
        output = []

        async def sink(raw):
            output.append(raw)

        bridge = KnxTransceiver(sink, client=client)

        async def fake_send(interface, cemi):
            self.assertEqual(cemi.to_knx(), REQUEST)
            control = b"\xBC" if not output else b"\xBD"
            interface.cemi_received(CONFIRM[:2] + control + CONFIRM[3:])

        with patch.object(XKNX, "start", new_callable=AsyncMock), \
                patch.object(XKNX, "stop", new_callable=AsyncMock), \
                patch.object(KNXIPInterface, "send_cemi", new=fake_send):
            try:
                await bridge.start()
                for sequence, status in ((42, 0), (43, 1)):
                    result = await bridge.handle_host_frame(request(sequence))
                    parsed = parse_host_frame(result)
                    self.assertEqual((parsed.sequence, parsed.payload), (sequence, bytes([status])))
            finally:
                await bridge.stop()
        self.assertIs(client.cemi_handler, original)
        self.assertEqual(len(output), 2)


if __name__ == "__main__":
    unittest.main()
