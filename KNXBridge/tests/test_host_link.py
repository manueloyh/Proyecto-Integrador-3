"""Sesiones host en memoria: sin UART ni conexiones KNX/IP reales."""

import asyncio
import unittest
from unittest.mock import AsyncMock, patch

from host_link import MemoryHostLink, memory_pair
from host_protocol import HostStreamParser, build_host_frame, parse_host_frame
from knx_transceiver import TxBusyError, TxUnavailableError
from test_knx_tx import TxClient, request, CONFIRM, RX, TP


async def eventually(predicate):
    async def wait():
        while not predicate():
            await asyncio.sleep(0)
    await asyncio.wait_for(wait(), 2)


class MemoryByteTests(unittest.IsolatedAsyncioTestCase):
    async def test_duplex_reads_are_bounded(self):
        host, device = memory_pair(8)
        await host.write(b"abcdef")
        await device.write(b"xyz")
        self.assertEqual(await device.read(2), b"ab")
        self.assertEqual(await device.read(8), b"cdef")
        self.assertEqual(await host.read(1), b"x")
        self.assertEqual(await host.read(9), b"yz")
        self.assertEqual(device.stats.peak_buffered, 6)
        host.close()

    async def test_write_backpressure_does_not_overrun_buffer(self):
        host, device = memory_pair(3)
        task = asyncio.create_task(host.write(b"abcdef"))
        await eventually(lambda: device.buffered_bytes == 3)
        self.assertFalse(task.done())
        self.assertEqual(await device.read(2), b"ab")
        await eventually(lambda: device.buffered_bytes == 3)
        self.assertEqual(await device.read(3), b"cde")
        await task
        self.assertEqual(await device.read(3), b"f")
        self.assertEqual(device.stats.peak_buffered, 3)
        host.close()

    async def test_close_wakes_read_and_write_and_discards_bytes(self):
        host, device = memory_pair(2)
        reader = asyncio.create_task(host.read(2))
        writer = asyncio.create_task(host.write(b"abc"))
        await eventually(lambda: device.buffered_bytes == 2)
        device.close()
        self.assertEqual(await asyncio.wait_for(reader, 1), b"")
        with self.assertRaises(ConnectionError):
            await writer
        self.assertEqual(device.stats.discarded, 2)
        self.assertTrue(host.closed)
        self.assertEqual(await device.read(1), b"")

    async def test_cancel_partial_write_aborts_pair(self):
        host, device = memory_pair(1)
        writer = asyncio.create_task(host.write(b"ab"))
        await eventually(lambda: device.buffered_bytes == 1)
        writer.cancel()
        with self.assertRaises(asyncio.CancelledError):
            await writer
        self.assertTrue(device.closed)
        self.assertEqual(device.buffered_bytes, 0)
        with self.assertRaises(ConnectionError):
            await host.write(b"new")

    async def test_cancel_read_does_not_abort_or_consume_data(self):
        host, device = memory_pair(4)
        reader = asyncio.create_task(device.read(2))
        await asyncio.sleep(0)
        reader.cancel()
        with self.assertRaises(asyncio.CancelledError):
            await reader
        await host.write(b"ok")
        self.assertEqual(await device.read(2), b"ok")
        host.close()

    async def test_concurrent_writes_do_not_interleave(self):
        host, device = memory_pair(2)
        first = asyncio.create_task(host.write(b"AAA"))
        await eventually(lambda: device.buffered_bytes == 2)
        second = asyncio.create_task(host.write(b"BBB"))
        output = b""
        while len(output) < 6:
            output += await device.read(1)
        await asyncio.gather(first, second)
        self.assertEqual(output, b"AAABBB")
        host.close()

    async def test_empty_write_and_idempotent_close(self):
        host, device = memory_pair(2)
        await host.write(b"")
        self.assertEqual(device.buffered_bytes, 0)
        host.close()
        host.close()
        with self.assertRaises(ConnectionError):
            await host.write(b"")

    async def test_invalid_sizes_and_mutable_write_are_rejected(self):
        for value in (0, -1, 1.5, True):
            with self.subTest(value=value):
                with self.assertRaises(ValueError):
                    memory_pair(value)
        host, device = memory_pair(2)
        with self.assertRaises(ValueError):
            await host.read(0)
        with self.assertRaises(TypeError):
            await host.write(bytearray(b"a"))
        host.close()


class HostLinkTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.client = TxClient()
        self.link = None
        self.now = 0.0
        self.addAsyncCleanup(self.cleanup)

    async def cleanup(self):
        if self.link is not None:
            await self.link.stop()

    async def open(self, **overrides):
        settings = dict(max_payload_length=64, frame_timeout=1, read_size=5,
                        stream_capacity=128, tx_queue_capacity=4, poll_interval=0.005,
                        event_capacity=8, clock=lambda: self.now, client=self.client,
                        confirm_timeout=1, send_timeout=1)
        settings.update(overrides)
        self.link = MemoryHostLink(**settings)
        self.host = await self.link.start()

    async def confirm(self):
        self.client.cemi_handler.handle_raw_cemi(CONFIRM)

    async def frames(self, count, endpoint=None, timeout=2):
        parser = HostStreamParser(max_payload_length=64, frame_timeout=2)
        endpoint = endpoint or self.host
        async def read():
            output = []
            while len(output) < count:
                raw = await endpoint.read(7)
                if not raw:
                    raise AssertionError("EOF antes del resultado esperado")
                output.extend(parser.feed(raw))
            return [parse_host_frame(raw) for raw in output]
        return await asyncio.wait_for(read(), timeout)

    async def test_fragmented_request_and_bounded_reads(self):
        await self.open(read_size=1)
        self.client.action = self.confirm
        for piece in (request()[:1], request()[1:8], request()[8:]):
            await self.host.write(piece)
        result, = await self.frames(1)
        self.assertEqual((result.message_type, result.sequence, result.payload), (3, 42, b"\x00"))
        self.assertEqual(self.link._device.stats.largest_read, 1)
        self.assertEqual(self.link.stats.reads, len(request()))

    async def test_concatenated_requests_are_serialized(self):
        await self.open()
        self.client.action = self.confirm
        await self.host.write(request(0xFF) + request(0))
        result = await self.frames(2)
        self.assertEqual([frame.sequence for frame in result], [0xFF, 0])
        await eventually(lambda: self.link.stats.completed == 2)
        self.assertEqual(len(self.client.sent), 2)

    async def test_idle_polling_expires_partial_candidate_and_dispatches_retained_frame(self):
        await self.open()
        self.client.action = self.confirm
        await self.host.write(bytes.fromhex("A55A0102004000") + request())
        await eventually(lambda: self.link.parser.buffered_bytes == 7 + len(request()))
        self.assertEqual(self.client.sent, [])
        self.now = 1.0
        result, = await self.frames(1)
        self.assertEqual(result.sequence, 42)
        self.assertEqual(self.link.parser.stats.timeouts, 1)
        self.assertGreater(self.link.stats.polls, 0)

    async def test_polling_continues_while_tx_is_busy(self):
        await self.open()
        release = asyncio.Event()

        async def send():
            await release.wait()
            await self.confirm()

        self.client.action = send
        await self.host.write(request())
        await asyncio.wait_for(self.client.send_entered.wait(), 1)
        await self.host.write(bytes.fromhex("A55A0102004000") + request(43))
        await eventually(lambda: self.link.parser.buffered_bytes == 25)
        self.now = 1.0
        await eventually(lambda: self.link.stats.queued == 2)
        self.assertEqual(len(self.client.sent), 1)
        release.set()
        self.assertEqual([f.sequence for f in await self.frames(2)], [42, 43])

    async def test_full_tx_queue_rejects_newest_with_seq_event(self):
        await self.open(tx_queue_capacity=1, read_size=18)
        release = asyncio.Event()

        async def send():
            await release.wait()
            await self.confirm()

        self.client.action = send
        await self.host.write(request())
        await asyncio.wait_for(self.client.send_entered.wait(), 1)
        await self.host.write(request(43) + request(44))
        event = await asyncio.wait_for(self.link.events.get(), 1)
        self.assertEqual((event.session, event.sequence, event.reason), (1, 44, "queue_full"))
        self.assertEqual(self.link.stats.peak_tx_queued, 1)
        self.assertEqual(self.link.stats.rejected, 1)
        release.set()
        self.assertEqual([f.sequence for f in await self.frames(2)], [42, 43])
        self.assertEqual(len(self.client.sent), 2)

    async def test_invalid_requests_and_reserved_types_are_local_events(self):
        await self.open()
        invalid = [build_host_frame(kind, index, TP) for index, kind in enumerate((1, 3, 4, 5, 0x99))]
        invalid.append(build_host_frame(2, 5, b"bad"))
        await self.host.write(b"".join(invalid))
        await eventually(lambda: self.link.stats.rejected == 6)
        events = [self.link.events.get_nowait() for _ in range(6)]
        self.assertEqual([event.sequence for event in events], list(range(6)))
        self.assertTrue(all(event.reason == "invalid_request" for event in events))
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertEqual(self.client.sent, [])

    async def test_crc_corruption_is_not_dispatched(self):
        await self.open()
        self.client.action = self.confirm
        bad = bytearray(request())
        bad[-1] ^= 1
        await self.host.write(bytes(bad) + request(43))
        result, = await self.frames(1)
        self.assertEqual(result.sequence, 43)
        self.assertEqual(self.link.parser.stats.crc_errors, 1)
        self.assertEqual(len(self.client.sent), 1)

    async def test_unexpected_tx_busy_is_reported_without_retry(self):
        await self.open()
        with patch.object(self.link.transceiver, "handle_host_frame",
                          new=AsyncMock(side_effect=TxBusyError("external owner"))) as handler:
            await self.host.write(request())
            event = await asyncio.wait_for(self.link.events.get(), 1)
            self.assertEqual((event.sequence, event.reason), (42, "TxBusyError"))
            self.assertEqual(handler.await_count, 1)
        self.client.action = self.confirm
        await self.host.write(request(43))
        self.assertEqual((await self.frames(1))[0].sequence, 43)

    async def test_timeout_blocks_queued_tx_without_forging_second_confirmation(self):
        await self.open(confirm_timeout=0.01)
        await self.host.write(request() + request(43))
        result, = await self.frames(1)
        self.assertEqual((result.sequence, result.payload), (42, b"\x02"))
        event = await asyncio.wait_for(self.link.events.get(), 1)
        self.assertEqual((event.sequence, event.reason), (43, "TxUnavailableError"))
        self.assertEqual(len(self.client.sent), 1)

    async def test_rx_outputs_flow_while_tx_waits(self):
        await self.open()
        await self.host.write(request())
        await asyncio.wait_for(self.client.send_entered.wait(), 1)
        self.client.cemi_handler.handle_raw_cemi(RX)
        indication, = await self.frames(1)
        self.assertEqual(indication.message_type, 1)
        await self.confirm()
        confirmation, = await self.frames(1)
        self.assertEqual(confirmation.message_type, 3)

    async def test_peer_close_resets_partial_and_uses_fresh_endpoints(self):
        await self.open()
        old = self.host
        await old.write(request()[:8])
        await eventually(lambda: self.link.parser.buffered_bytes == 8)
        old.close()
        await asyncio.wait_for(self.link.wait_closed(), 1)
        self.assertEqual(self.link.parser.buffered_bytes, 0)
        self.host = await self.link.start()
        self.assertIsNot(self.host, old)
        self.assertEqual(await old.read(1), b"")
        with self.assertRaises(ConnectionError):
            await old.write(b"stale")
        self.client.action = self.confirm
        await self.host.write(request()[8:] + request(43))
        self.assertEqual((await self.frames(1))[0].sequence, 43)
        self.assertEqual(len(self.client.sent), 1)
        self.assertEqual(self.link.session, 2)

    async def test_close_discards_pending_and_queued_tx_without_replay(self):
        await self.open()
        await self.host.write(request() + request(43))
        await eventually(lambda: self.link.stats.queued == 2 and len(self.client.sent) == 1)
        self.host.close()
        await asyncio.wait_for(self.link.wait_closed(), 1)
        self.assertEqual(self.link.stats.discarded, 2)
        self.assertIsNone(self.link.transceiver._pending_tx)
        self.host = await self.link.start()
        self.client.action = self.confirm
        await self.confirm()  # Late confirmation while idle cannot complete a new request.
        await self.host.write(request(44))
        self.assertEqual((await self.frames(1))[0].sequence, 44)
        self.assertEqual(len(self.client.sent), 2)

    async def test_unread_output_cannot_cross_sessions(self):
        await self.open()
        self.client.action = self.confirm
        await self.host.write(request())
        await eventually(lambda: self.link.stats.completed == 1)
        old = self.host
        self.assertGreater(old.buffered_bytes, 0)
        await self.link.stop()
        self.assertEqual(old.buffered_bytes, 0)
        self.host = await self.link.start()
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertGreater(old.stats.discarded, 0)

    async def test_peer_close_releases_blocked_output(self):
        await self.open(stream_capacity=5)
        self.client.action = self.confirm
        await self.host.write(request())
        await eventually(lambda: self.host.buffered_bytes == 5)
        self.host.close()
        await asyncio.wait_for(self.link.wait_closed(), 1)
        self.assertTrue(self.link._closed.is_set())
        self.assertEqual(self.host.buffered_bytes, 0)

    async def test_event_queue_is_bounded(self):
        await self.open(event_capacity=2)
        await self.host.write(b"".join(build_host_frame(0x99, i, b"") for i in range(20)))
        await eventually(lambda: self.link.stats.rejected == 20)
        self.assertEqual(self.link.events.qsize(), 2)
        self.assertEqual(self.link.stats.events_dropped, 18)
        self.assertEqual(self.client.sent, [])

    async def test_idempotent_start_stop_and_no_owned_tasks_after_close(self):
        await self.open()
        self.assertIs(await self.link.start(), self.host)
        await self.link.stop()
        await self.link.stop()
        await self.link.wait_closed()
        self.assertEqual(self.link._tasks, [])
        names = {task.get_name() for task in asyncio.all_tasks() if not task.done()}
        self.assertFalse(names & {"host-read", "host-tx", "host-cleanup", "knx-kvt-rx", "knx-kvt-tx"})

    async def test_polling_keeps_a_single_pending_read_without_cancelling_it(self):
        await self.open()
        original = self.link._device.read
        cancelled = 0
        eof_reads = 0
        pending = asyncio.Event()

        async def tracked_read(size):
            nonlocal cancelled, eof_reads
            try:
                if self.link._device.buffered_bytes == 0:
                    pending.set()
                raw = await original(size)
                if not raw:
                    eof_reads += 1
                return raw
            except asyncio.CancelledError:
                cancelled += 1
                raise

        self.link._device.read = AsyncMock(side_effect=tracked_read)
        await eventually(lambda: self.link.stats.polls >= 3)
        self.assertEqual(self.link._device.read.await_count, 1)
        self.assertEqual(cancelled, 0)
        pending.clear()
        self.client.action = self.confirm
        await self.host.write(request())
        self.assertEqual((await self.frames(1))[0].sequence, 42)
        await asyncio.wait_for(pending.wait(), 1)
        await self.link.stop()
        # close() despierta el read; puede observar EOF antes de la cancelación.
        self.assertEqual(cancelled + eof_reads, 1)

    async def test_both_directions_apply_backpressure_with_small_buffers(self):
        await self.open(stream_capacity=8, read_size=3, tx_queue_capacity=16)
        self.client.action = self.confirm
        # Diez transacciones con múltiples lecturas de 3/7 bytes no son un
        # benchmark de latencia: dejar margen para Windows y modo debug.
        reader = asyncio.create_task(self.frames(10, timeout=10))
        try:
            await self.host.write(b"".join(request(seq) for seq in range(10)))
            result = await reader
        finally:
            if not reader.done():
                reader.cancel()
                await asyncio.gather(reader, return_exceptions=True)
        self.assertEqual([frame.sequence for frame in result], list(range(10)))
        self.assertEqual(self.link.stats.rejected, 0)
        self.assertEqual(self.link.stats.tx_errors, 0)
        self.assertLessEqual(self.host.stats.peak_buffered, 8)
        self.assertLessEqual(self.link._device.stats.peak_buffered, 8)
        self.assertLessEqual(self.link._device.stats.largest_read, 3)

    async def test_cancel_stop_waits_for_cleanup_before_propagating(self):
        await self.open()
        entered = asyncio.Event()
        release = asyncio.Event()

        async def slow_stop():
            entered.set()
            await release.wait()

        self.client.stop = slow_stop
        task = asyncio.create_task(self.link.stop())
        await asyncio.wait_for(entered.wait(), 1)
        task.cancel()
        await asyncio.sleep(0)
        self.assertFalse(task.done())
        release.set()
        with self.assertRaises(asyncio.CancelledError):
            await task
        await self.link.wait_closed()
        self.assertTrue(self.host.closed)
        self.assertEqual(self.link._tasks, [])

    async def test_cancel_start_releases_endpoint_and_client(self):
        entered = asyncio.Event()

        async def slow_start():
            entered.set()
            await asyncio.Event().wait()

        self.client.start = slow_start
        task = asyncio.create_task(self.open())
        await asyncio.wait_for(entered.wait(), 1)
        task.cancel()
        with self.assertRaises(asyncio.CancelledError):
            await task
        self.assertTrue(self.link.host.closed)
        self.assertTrue(self.link._closed.is_set())
        self.assertEqual(self.link._tasks, [])
        self.assertEqual(len(self.client.connection_manager._connection_state_changed_cbs), 0)

    def test_invalid_configuration_is_rejected(self):
        settings = dict(max_payload_length=64, frame_timeout=1, read_size=5,
                        stream_capacity=128, tx_queue_capacity=4, poll_interval=0.01,
                        event_capacity=8, client=self.client)
        for key, value in (("read_size", 0), ("stream_capacity", 0),
                           ("tx_queue_capacity", 0), ("event_capacity", 0),
                           ("poll_interval", 0), ("poll_interval", float("inf"))):
            with self.subTest(key=key, value=value):
                with self.assertRaises(ValueError):
                    MemoryHostLink(**(settings | {key: value}))

    async def test_read_failure_closes_session_and_is_observable(self):
        await self.open()
        self.link._device.read = AsyncMock(side_effect=OSError("read failed"))
        with self.assertRaisesRegex(OSError, "read failed"):
            await asyncio.wait_for(self.link.wait_closed(), 1)
        self.assertTrue(self.host.closed)
        self.assertEqual(self.link.events.get_nowait().reason, "read_error")

    async def test_unexpected_dispatch_failure_closes_session(self):
        await self.open()
        self.link.transceiver.handle_host_frame = AsyncMock(side_effect=RuntimeError("bug"))
        await self.host.write(request())
        with self.assertRaisesRegex(RuntimeError, "bug"):
            await asyncio.wait_for(self.link.wait_closed(), 1)
        self.assertTrue(self.host.closed)
        self.assertEqual(self.link.events.get_nowait().reason, "dispatch_error")

    async def test_start_failure_releases_session(self):
        async def fail():
            raise OSError("start failed")
        self.client.start = fail
        with self.assertRaisesRegex(OSError, "start failed"):
            await self.open()
        self.assertTrue(self.link.host.closed)
        self.assertEqual(self.link.parser.buffered_bytes, 0)
        self.assertEqual(self.link._tasks, [])

    async def test_stop_failure_remains_observable_and_blocks_reuse(self):
        await self.open()
        self.client.stop = AsyncMock(side_effect=OSError("stop failed"))
        with self.assertRaisesRegex(OSError, "stop failed"):
            await self.link.stop()
        with self.assertRaisesRegex(OSError, "stop failed"):
            await self.link.wait_closed()
        self.assertTrue(self.host.closed)
        with self.assertRaises(TxUnavailableError):
            await self.link.start()


if __name__ == "__main__":
    unittest.main()
