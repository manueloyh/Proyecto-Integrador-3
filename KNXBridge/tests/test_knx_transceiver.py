"""Pruebas RX con dobles: no abren una conexión KNX/IP.

IsolatedAsyncioTestCase usa el event loop de Windows y sus sockets internos.
No importar los scripts históricos que instalan parches de clase.
"""

import asyncio
import importlib
from types import SimpleNamespace
import unittest
from unittest.mock import AsyncMock, patch

from host_protocol import parse_host_frame
from knx_transceiver import KnxTransceiver, _RawCemiObserver

ON = bytes.fromhex("2900BCE010010002010081")
OFF = bytes.fromhex("2900BCE010010002010080")
CONFIRM = bytes.fromhex("2E00BCE010FF0003010081")


class FakeHandler:
    def __init__(self):
        self.received = []
        self.data_secure = object()

    def handle_raw_cemi(self, raw):
        self.received.append(raw)

    def data_secure_init(self, keyring):
        self.data_secure = keyring


class FakeClient:
    def __init__(self):
        from xknx.core.connection_manager import ConnectionManager

        self.cemi_handler = FakeHandler()
        self.connection_manager = ConnectionManager()
        self.daemon_mode = False
        self.knxip_interface = SimpleNamespace(
            connection_config=SimpleNamespace(threaded=False),
        )
        self.starts = 0
        self.stops = 0
        self.start_action = None
        self.stop_error = None
        self.stop_wait = None

    async def start(self):
        self.starts += 1
        if self.start_action:
            await self.start_action()

    async def stop(self):
        self.stops += 1
        if self.stop_wait:
            await self.stop_wait.wait()
        if self.stop_error:
            raise self.stop_error


class ObserverTests(unittest.TestCase):
    def test_observer_failure_still_calls_original(self):
        handler = FakeHandler()

        def broken_capture(raw):
            raise RuntimeError("observer failed")

        observer = _RawCemiObserver(handler, broken_capture)
        with self.assertLogs("knx_transceiver", level="ERROR"):
            observer.handle_raw_cemi(ON)
        self.assertEqual(handler.received, [ON])

    def test_original_handler_state_and_methods_are_delegated(self):
        handler = FakeHandler()
        observer = _RawCemiObserver(handler, lambda raw: None)
        self.assertIs(observer.data_secure, handler.data_secure)
        keyring = object()
        observer.data_secure_init(keyring)
        self.assertIs(handler.data_secure, keyring)

    def test_imports_do_not_patch_xknx_class(self):
        from xknx.cemi.cemi_handler import CEMIHandler

        original = CEMIHandler.handle_raw_cemi
        importlib.import_module("knx_transceiver_rx_test")
        self.assertIs(CEMIHandler.handle_raw_cemi, original)

    def test_invalid_configuration_is_rejected(self):
        for kwargs in ({"queue_capacity": 0}, {"shutdown_timeout": 0}):
            with self.subTest(kwargs=kwargs):
                with self.assertRaises(ValueError):
                    KnxTransceiver(None, client=FakeClient(), **kwargs)
        for field in ("daemon_mode", "threaded"):
            client = FakeClient()
            if field == "daemon_mode":
                client.daemon_mode = True
            else:
                client.knxip_interface.connection_config.threaded = True
            with self.subTest(field=field):
                with self.assertRaises(ValueError):
                    KnxTransceiver(None, client=client)


class TransceiverTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.output = []
        self.client = FakeClient()
        self.original = self.client.cemi_handler

        async def sink(raw):
            self.output.append(raw)

        self.bridge = KnxTransceiver(sink, client=self.client, queue_capacity=512)
        self.addAsyncCleanup(self.bridge.stop)

    async def drain(self, bridge=None):
        await asyncio.wait_for((bridge or self.bridge)._queue.join(), timeout=1)

    async def test_rx_historical_on_off_and_handler_passthrough(self):
        await self.bridge.start()
        for raw in (ON, OFF):
            self.client.cemi_handler.handle_raw_cemi(raw)
        self.assertEqual(self.original.received, [ON, OFF])
        await self.drain()
        self.assertEqual(self.output, [
            bytes.fromhex("A55A0101000900BC10010002E1008130FD3E"),
            bytes.fromhex("A55A0101010900BC10010002E1008031981E"),
        ])
        self.assertEqual(self.bridge.rx.delivered, 2)

    async def test_non_indications_are_only_passed_to_xknx(self):
        await self.bridge.start()
        for raw in (b"", CONFIRM, b"\x11"):
            self.client.cemi_handler.handle_raw_cemi(raw)
        await self.drain()
        self.assertEqual(self.original.received, [b"", CONFIRM, b"\x11"])
        self.assertEqual(self.output, [])
        self.assertEqual(self.bridge.rx.rejected, 0)

    async def test_invalid_and_unsupported_indications_are_rejected(self):
        await self.bridge.start()
        for raw in (ON[:-1], ON[:1] + b"\x01" + ON[2:]):
            self.client.cemi_handler.handle_raw_cemi(raw)
        with self.assertLogs("knx_transceiver", level="WARNING"):
            await self.drain()
        self.assertEqual(self.bridge.rx.rejected, 2)
        self.assertEqual(self.output, [])
        self.client.cemi_handler.handle_raw_cemi(ON)
        await self.drain()
        self.assertEqual(parse_host_frame(self.output[0]).sequence, 0)

    async def test_burst_preserves_order_and_sequence_wraparound(self):
        await self.bridge.start()
        for index in range(257):
            self.client.cemi_handler.handle_raw_cemi(ON if index % 2 == 0 else OFF)
        await self.drain()
        frames = [parse_host_frame(raw) for raw in self.output]
        self.assertEqual([f.sequence for f in frames], [i % 256 for i in range(257)])
        self.assertEqual([f.payload[-2] for f in frames],
                         [0x81 if i % 2 == 0 else 0x80 for i in range(257)])
        self.assertEqual(self.bridge.rx.delivered, 257)
        self.assertEqual(self.bridge.rx.dropped, 0)

    async def test_overflow_drops_newest_and_keeps_xknx_processing(self):
        bridge = KnxTransceiver(self.bridge._host_sink, client=self.client, queue_capacity=1)
        self.addAsyncCleanup(bridge.stop)
        await bridge.start()
        with self.assertLogs("knx_transceiver", level="WARNING"):
            self.client.cemi_handler.handle_raw_cemi(ON)
            self.client.cemi_handler.handle_raw_cemi(OFF)
        await self.drain(bridge)
        self.assertEqual(bridge.rx.dropped, 1)
        self.assertEqual(bridge.rx.delivered, 1)
        self.assertEqual(self.original.received, [ON, OFF])
        self.assertEqual(parse_host_frame(self.output[0]).payload[-2], 0x81)

    async def test_output_failure_does_not_kill_worker(self):
        calls = 0

        async def sink(raw):
            nonlocal calls
            calls += 1
            if calls == 1:
                raise OSError("host unavailable")
            self.output.append(raw)

        self.bridge._host_sink = sink
        await self.bridge.start()
        self.client.cemi_handler.handle_raw_cemi(ON)
        self.client.cemi_handler.handle_raw_cemi(OFF)
        with self.assertLogs("knx_transceiver", level="ERROR"):
            await self.drain()
        self.assertEqual(self.bridge.rx.output_errors, 1)
        self.assertEqual(self.bridge.rx.delivered, 1)
        self.assertEqual(parse_host_frame(self.output[0]).sequence, 1)

    async def test_start_stop_are_idempotent_and_restore_handler(self):
        await self.bridge.stop()
        await self.bridge.start()
        observer = self.client.cemi_handler
        await self.bridge.start()
        self.assertIs(self.client.cemi_handler, observer)
        await self.bridge.stop()
        await self.bridge.stop()
        self.assertIs(self.client.cemi_handler, self.original)
        self.assertEqual((self.client.starts, self.client.stops), (1, 1))
        self.assertIsNone(self.bridge._worker)

    async def test_restart_keeps_sequence_and_does_not_replay_old_frames(self):
        for _ in range(2):
            await self.bridge.start()
            self.client.cemi_handler.handle_raw_cemi(ON)
            await self.drain()
            await self.bridge.stop()
        self.assertEqual([parse_host_frame(raw).sequence for raw in self.output], [0, 1])
        self.assertEqual(self.client.starts, 2)

    async def test_start_failure_releases_resources_and_allows_retry(self):
        async def fail():
            raise OSError("connection refused")

        self.client.start_action = fail
        with self.assertRaisesRegex(OSError, "connection refused"):
            await self.bridge.start()
        self.assertIs(self.client.cemi_handler, self.original)
        self.assertIsNone(self.bridge._worker)
        self.assertEqual(self.client.stops, 1)
        self.client.start_action = None
        await self.bridge.start()

    async def test_start_cancellation_releases_resources(self):
        entered = asyncio.Event()

        async def wait():
            entered.set()
            await asyncio.Event().wait()

        self.client.start_action = wait
        task = asyncio.create_task(self.bridge.start())
        await asyncio.wait_for(entered.wait(), 1)
        task.cancel()
        with self.assertRaises(asyncio.CancelledError):
            await task
        self.assertIs(self.client.cemi_handler, self.original)
        self.assertIsNone(self.bridge._worker)

    async def test_stop_cancels_slow_sink_and_counts_discarded_frames(self):
        entered = asyncio.Event()
        canceled = asyncio.Event()

        async def sink(raw):
            entered.set()
            try:
                await asyncio.Event().wait()
            finally:
                canceled.set()

        self.bridge._host_sink = sink
        await self.bridge.start()
        self.client.cemi_handler.handle_raw_cemi(ON)
        self.client.cemi_handler.handle_raw_cemi(OFF)
        await asyncio.wait_for(entered.wait(), 1)
        await asyncio.wait_for(self.bridge.stop(), 1)
        self.assertTrue(canceled.is_set())
        self.assertEqual(self.bridge.rx.dropped, 2)
        self.assertIs(self.client.cemi_handler, self.original)

    async def test_stop_error_still_restores_handler(self):
        await self.bridge.start()
        self.client.stop_error = OSError("stop failed")
        with self.assertRaisesRegex(OSError, "stop failed"):
            await self.bridge.stop()
        self.assertIs(self.client.cemi_handler, self.original)
        self.assertIsNone(self.bridge._worker)

    async def test_stop_timeout_still_restores_handler(self):
        self.bridge._shutdown_timeout = 0.01
        self.client.stop_wait = asyncio.Event()
        await self.bridge.start()
        with self.assertRaises(TimeoutError):
            await self.bridge.stop()
        self.assertIs(self.client.cemi_handler, self.original)

    async def test_other_client_is_not_observed(self):
        other = FakeClient()
        await self.bridge.start()
        other.cemi_handler.handle_raw_cemi(ON)
        await self.drain()
        self.assertEqual(self.output, [])
        self.assertEqual(other.cemi_handler.received, [ON])

    async def test_replacement_by_another_component_is_not_overwritten(self):
        await self.bridge.start()
        replacement = FakeHandler()
        self.client.cemi_handler = replacement
        await self.bridge.stop()
        self.assertIs(self.client.cemi_handler, replacement)

    async def test_indication_during_start_is_captured(self):
        async def receive():
            self.client.cemi_handler.handle_raw_cemi(ON)

        self.client.start_action = receive
        await self.bridge.start()
        await self.drain()
        self.assertEqual(self.bridge.rx.delivered, 1)

    async def test_real_xknx_handler_receives_same_indication_without_network(self):
        from xknx import XKNX
        from xknx.cemi.cemi_handler import CEMIHandler

        client = XKNX()
        original = client.cemi_handler
        original_class_method = CEMIHandler.handle_raw_cemi
        bridge = KnxTransceiver(self.bridge._host_sink, client=client)
        # Only start/stop are replaced. Parsing and dispatch are XKNX 3.20.0.
        with patch.object(XKNX, "start", new_callable=AsyncMock), \
                patch.object(XKNX, "stop", new_callable=AsyncMock):
            try:
                await bridge.start()
                client.knxip_interface.cemi_received(ON)
                await self.drain(bridge)
                telegram = client.telegrams.get_nowait()
                client.telegrams.task_done()
                self.assertEqual(str(telegram.source_address), "1.0.1")
                self.assertEqual(str(telegram.destination_address), "0/0/2")
                self.assertEqual(bridge.rx.delivered, 1)
            finally:
                await bridge.stop()
        self.assertIs(client.cemi_handler, original)
        self.assertIs(CEMIHandler.handle_raw_cemi, original_class_method)


if __name__ == "__main__":
    unittest.main()
