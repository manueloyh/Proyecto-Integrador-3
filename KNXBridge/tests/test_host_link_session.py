"""Sesión READY + bytes + transceiver con KNX/IP simulado, sin wire STATUS."""

import asyncio
import unittest
from unittest.mock import AsyncMock, patch

from xknx.core.connection_state import XknxConnectionState

from host_link import MemoryHostLink, SessionNotReadyError
from host_protocol import HostStreamParser, parse_host_frame
from host_session import HostSession, RecoveryReason, SessionState, StatusSnapshot
from knx_transceiver import TxBusyError
from test_host_link import eventually
from test_knx_tx import TxClient, request, CONFIRM, RX

READY = StatusSnapshot(True, 3, 0, 3)


class GuardedHostLinkTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.client = TxClient()
        self.now = 0.0
        self.guard = HostSession(ready_timeout=1, clock=lambda: self.now)
        self.settings = dict(
            max_payload_length=64, frame_timeout=1, read_size=5,
            stream_capacity=128, tx_queue_capacity=4, poll_interval=0.002,
            clock=lambda: self.now, client=self.client, session_guard=self.guard,
            confirm_timeout=0.5, send_timeout=0.5,
        )
        self.link = MemoryHostLink(**self.settings)
        self.addAsyncCleanup(self.link.stop)
        self.host = None

    def ready(self, snapshot=READY):
        self.guard.begin()
        query = self.guard.next_status_query()
        self.assertTrue(self.guard.accept_status(query, snapshot))
        return query

    async def open(self):
        self.ready()
        self.host = await self.link.start()

    async def confirm(self):
        self.client.cemi_handler.handle_raw_cemi(CONFIRM)

    async def frames(self, count):
        parser = HostStreamParser(max_payload_length=64, frame_timeout=1)
        async def read():
            frames = []
            while len(frames) < count:
                raw = await self.host.read(7)
                if not raw:
                    raise AssertionError("EOF antes de los frames esperados")
                frames.extend(parser.feed(raw))
            return [parse_host_frame(raw) for raw in frames]
        return await asyncio.wait_for(read(), 1)

    async def closed(self):
        await asyncio.wait_for(self.link.wait_closed(), 1)

    async def test_offline_start_rejected_without_knx_or_byte_channel(self):
        with patch.object(self.client, 'start', new=AsyncMock()) as start:
            with self.assertRaises(SessionNotReadyError):
                await self.link.start()
            start.assert_not_awaited()
        self.assertIsNone(self.link.host)
        self.assertEqual(self.client.sent, [])
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])

    async def test_initializing_incomplete_config_and_late_ready_do_not_open_channel(self):
        self.guard.begin()
        query = self.guard.next_status_query()
        self.guard.accept_status(query, StatusSnapshot(False, 1, 0, 3))
        with self.assertRaises(SessionNotReadyError):
            await self.link.start()
        query = self.guard.next_status_query()
        self.guard.accept_status(query, StatusSnapshot(True, 3, 0, 1))
        with self.assertRaises(SessionNotReadyError):
            await self.link.start()
        query = self.guard.next_status_query()
        self.now = 1.0
        self.assertFalse(self.guard.accept_status(query, READY))
        with self.assertRaises(SessionNotReadyError):
            await self.link.start()
        self.assertIsNone(self.link.host)
        self.assertEqual(self.client.sent, [])

    async def test_ready_allows_fragmented_tx_rx_and_confirmation(self):
        await self.open()
        self.client.action = self.confirm
        raw = request()
        await self.host.write(raw[:3])
        await self.host.write(raw[3:])
        result, = await self.frames(1)
        self.assertEqual((result.message_type, result.sequence, result.payload), (3, 42, b'\0'))
        self.client.cemi_handler.handle_raw_cemi(RX)
        indication, = await self.frames(1)
        self.assertEqual(indication.message_type, 1)
        self.assertEqual(indication.payload, bytes.fromhex('BC10010002E1008130'))
        self.assertEqual(self.guard.stats.application_allowed, 2)
        self.assertEqual(self.link.stats.output_discarded, 0)

    async def test_degraded_ready_is_not_confused_with_failed_initialization_gate(self):
        self.ready(StatusSnapshot(True, 3, 3, 3, faults=5))
        self.host = await self.link.start()
        self.client.cemi_handler.handle_raw_cemi(RX)
        self.assertEqual((await self.frames(1))[0].message_type, 1)
        self.assertEqual(self.guard.last_status.faults, 5)

    async def test_normal_stop_closes_guard_and_requires_new_ready(self):
        await self.open()
        old = self.host
        await self.link.stop()
        self.assertIs(self.guard.state, SessionState.OFFLINE)
        self.assertTrue(old.closed)
        with self.assertRaises(SessionNotReadyError):
            await self.link.start()
        self.ready()
        self.host = await self.link.start()
        self.assertIsNot(self.host, old)
        self.assertEqual(self.host.buffered_bytes, 0)

    async def test_mcu_reset_closes_idle_channel_without_new_traffic(self):
        await self.open()
        self.guard.invalidate(RecoveryReason.MCU_RESET)
        await self.closed()
        self.assertTrue(self.host.closed)
        self.assertIs(self.guard.state, SessionState.RECOVERING)
        self.assertIs(self.guard.recovery_reason, RecoveryReason.MCU_RESET)
        self.assertEqual(self.link.stats.guard_stops, 1)
        with self.assertRaises(ConnectionError):
            await self.host.write(request())
        with self.assertRaises(SessionNotReadyError):
            await self.link.start()

    async def test_new_active_context_cannot_reuse_previous_channel_or_buffered_bytes(self):
        await self.open()
        old = self.host
        # write no cede CPU con espacio libre; bytes todavía sin despachar.
        await old.write(request(41))
        self.ready()
        with self.assertRaises(SessionNotReadyError):
            await self.link.start()
        await self.closed()
        self.assertTrue(old.closed)
        self.assertEqual(self.client.sent, [])
        self.assertIs(self.guard.state, SessionState.ACTIVE)
        self.host = await self.link.start()
        self.client.action = self.confirm
        await self.host.write(request(43))
        self.assertEqual((await self.frames(1))[0].sequence, 43)
        self.assertEqual(len(self.client.sent), 1)

    async def test_reset_discards_partial_candidate_before_new_ready(self):
        await self.open()
        await self.host.write(request()[:8])
        await eventually(lambda: self.link.parser.buffered_bytes == 8)
        self.guard.invalidate(RecoveryReason.MCU_RESET)
        await self.closed()
        self.assertEqual(self.link.parser.buffered_bytes, 0)
        self.ready()
        self.host = await self.link.start()
        self.client.action = self.confirm
        await self.host.write(request()[8:] + request(43))
        self.assertEqual((await self.frames(1))[0].sequence, 43)
        self.assertEqual(len(self.client.sent), 1)

    async def test_reset_discards_queued_tx_and_old_confirmation_after_rearming(self):
        await self.open()
        release = asyncio.Event()

        async def slow_send():
            await release.wait()
            await self.confirm()

        self.client.action = slow_send
        await self.host.write(request(42) + request(43))
        await eventually(lambda: self.link.stats.queued == 2 and len(self.client.sent) == 1)
        old = self.host
        # Incluso rearmado antes del próximo poll, el contexto antiguo no vale.
        self.ready()
        release.set()
        await self.closed()
        self.assertEqual(len(self.client.sent), 1)
        self.assertEqual(await old.read(64), b'')
        self.assertGreaterEqual(self.link.stats.discarded, 2)
        self.assertIs(self.guard.state, SessionState.ACTIVE)
        self.host = await self.link.start()
        self.client.action = self.confirm
        await self.host.write(request(44))
        self.assertEqual((await self.frames(1))[0].sequence, 44)
        self.assertEqual(len(self.client.sent), 2)

    async def test_unread_rx_output_is_discarded_across_contexts(self):
        await self.open()
        old = self.host
        self.client.cemi_handler.handle_raw_cemi(RX)
        await eventually(lambda: old.buffered_bytes > 0)
        self.guard.invalidate(RecoveryReason.MCU_RESET)
        await self.closed()
        self.assertEqual(old.buffered_bytes, 0)
        self.ready()
        self.host = await self.link.start()
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertGreater(old.stats.discarded, 0)

    async def test_rx_waiting_in_transceiver_queue_cannot_escape_to_new_context(self):
        await self.open()
        self.client.cemi_handler.handle_raw_cemi(RX)
        self.ready()
        await self.closed()
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertIs(self.guard.state, SessionState.ACTIVE)
        self.host = await self.link.start()
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertEqual(self.link.stats.output_discarded, 1)

    async def test_peer_close_invalidates_guard_as_disconnected(self):
        await self.open()
        self.host.close()
        await self.closed()
        self.assertIs(self.guard.state, SessionState.RECOVERING)
        self.assertIs(self.guard.recovery_reason, RecoveryReason.DISCONNECTED)

    async def test_knx_disconnect_closes_idle_host_immediately(self):
        await self.open()
        self.client.connection_manager.connection_state_changed(XknxConnectionState.DISCONNECTED)
        self.assertTrue(self.host.closed)
        await self.closed()
        self.assertIs(self.guard.recovery_reason, RecoveryReason.DISCONNECTED)
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])

    async def test_timeout_invalidates_guard_and_does_not_send_queued_request(self):
        self.link = MemoryHostLink(**(self.settings | {'confirm_timeout': 0.01}))
        self.addAsyncCleanup(self.link.stop)
        await self.open()
        # El timeout empieza despues de send_cemi. Retener ese envio permite
        # asegurar que el segundo frame llego a la cola, incluso con lecturas
        # fragmentadas y un event loop lento. No se fabrica una confirmacion.
        release_send = asyncio.Event()

        async def hold_send():
            await release_send.wait()

        self.client.action = hold_send
        await self.host.write(request(42) + request(43))
        await eventually(lambda: self.link.stats.queued == 2 and len(self.client.sent) == 1)
        release_send.set()
        await self.closed()
        self.assertIs(self.guard.recovery_reason, RecoveryReason.TX_UNCERTAIN)
        self.assertEqual(self.link.transceiver.tx.timeouts, 1)
        self.assertEqual(len(self.client.sent), 1)
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertEqual(self.link.stats.discarded, 1)
        self.assertIsNone(self.link.transceiver._pending_tx)

    async def test_send_error_requires_new_ready_without_forged_confirmation(self):
        await self.open()

        async def fail():
            raise OSError('deliberate send failure')

        self.client.action = fail
        await self.host.write(request())
        await self.closed()
        self.assertIs(self.guard.recovery_reason, RecoveryReason.TX_UNCERTAIN)
        self.assertEqual(self.link.stats.tx_errors, 1)
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertEqual(self.link.transceiver.tx.ok, 0)

    async def test_negative_confirmation_does_not_mean_uncertain_session(self):
        await self.open()

        async def negative():
            frame = bytearray(CONFIRM)
            frame[2] |= 1
            self.client.cemi_handler.handle_raw_cemi(bytes(frame))

        self.client.action = negative
        await self.host.write(request())
        self.assertEqual((await self.frames(1))[0].payload, b'\x01')
        self.assertIs(self.guard.state, SessionState.ACTIVE)
        self.assertFalse(self.host.closed)

    async def test_unexpected_busy_stays_local_and_does_not_force_recovery(self):
        await self.open()
        with patch.object(self.link.transceiver, 'handle_host_frame',
                          new=AsyncMock(side_effect=TxBusyError('external owner'))):
            await self.host.write(request())
            await eventually(lambda: self.link.stats.tx_errors == 1)
        self.assertIs(self.guard.state, SessionState.ACTIVE)
        self.assertFalse(self.host.closed)
        self.client.action = self.confirm
        await self.host.write(request(43))
        self.assertEqual((await self.frames(1))[0].sequence, 43)

    async def test_guard_changes_during_start_do_not_expose_channel(self):
        entered = asyncio.Event()
        release = asyncio.Event()
        original = self.client.start

        async def slow_start():
            entered.set()
            await release.wait()
            await original()

        self.client.start = slow_start
        self.ready()
        task = asyncio.create_task(self.link.start())
        await asyncio.wait_for(entered.wait(), 1)
        self.guard.invalidate(RecoveryReason.MCU_RESET)
        release.set()
        with self.assertRaises(SessionNotReadyError):
            await task
        with self.assertRaises(SessionNotReadyError):
            await self.closed()
        self.assertTrue(self.link.host.closed)
        self.assertIs(self.guard.recovery_reason, RecoveryReason.MCU_RESET)
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])

    async def test_start_failure_invalidates_guard_and_cleans_client(self):
        self.ready()
        self.client.start = AsyncMock(side_effect=OSError('deliberate start failure'))
        with self.assertRaises(OSError):
            await self.link.start()
        self.assertTrue(self.link.host.closed)
        self.assertIs(self.guard.recovery_reason, RecoveryReason.LINK_ERROR)
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])

    async def test_callbacks_are_not_duplicated_or_leaked(self):
        await self.open()
        self.assertIs(await self.link.start(), self.host)
        self.assertEqual(len(self.client.connection_manager._connection_state_changed_cbs), 2)
        await self.link.stop()
        await self.closed()
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])
        self.ready()
        self.host = await self.link.start()
        self.assertEqual(len(self.client.connection_manager._connection_state_changed_cbs), 2)
        await self.link.stop()
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])

    async def test_peer_close_after_first_result_cannot_send_next_queued_tx(self):
        await self.open()
        self.client.action = self.confirm
        original = self.link.transceiver.handle_host_frame

        async def close_after_first(raw):
            result = await original(raw)
            self.host.close()
            return result

        with patch.object(self.link.transceiver, 'handle_host_frame',
                          new=AsyncMock(side_effect=close_after_first)):
            await self.host.write(request(42) + request(43))
            await self.closed()
        self.assertEqual(len(self.client.sent), 1)
        self.assertIs(self.guard.recovery_reason, RecoveryReason.DISCONNECTED)
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertGreaterEqual(self.link.stats.discarded, 1)

    async def test_reset_releases_rx_backpressure_and_discards_partial_output(self):
        self.link = MemoryHostLink(**(self.settings | {'stream_capacity': 5}))
        self.addAsyncCleanup(self.link.stop)
        await self.open()
        # El cierre puede cancelar el writer o despertarlo con ConnectionError.
        # Ambos deben descartar el prefijo y terminar sin tareas retenidas.
        with patch('knx_transceiver.logger'):
            self.client.cemi_handler.handle_raw_cemi(RX)
            await eventually(lambda: self.host.buffered_bytes == 5)
            self.guard.invalidate(RecoveryReason.MCU_RESET)
            await self.closed()
        self.assertEqual(self.host.buffered_bytes, 0)
        self.assertEqual(self.link._tasks, [])
        self.assertIs(self.guard.recovery_reason, RecoveryReason.MCU_RESET)
        self.assertGreater(self.host.stats.discarded, 0)

    async def test_read_failure_invalidates_guard_and_remains_observable(self):
        await self.open()
        self.link._device.read = AsyncMock(side_effect=OSError('deliberate read failure'))
        with self.assertRaisesRegex(OSError, 'deliberate read failure'):
            await self.closed()
        self.assertIs(self.guard.recovery_reason, RecoveryReason.LINK_ERROR)
        self.assertTrue(self.host.closed)
        self.assertEqual(self.client.connection_manager._connection_state_changed_cbs, [])

    async def test_explicit_guard_close_remains_offline_after_channel_cleanup(self):
        await self.open()
        self.guard.close()
        await self.closed()
        self.assertIs(self.guard.state, SessionState.OFFLINE)
        self.assertTrue(self.host.closed)

    def test_invalid_guard_rejected(self):
        with self.assertRaises(TypeError):
            MemoryHostLink(**(self.settings | {'session_guard': object()}))
