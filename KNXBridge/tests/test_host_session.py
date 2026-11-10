"""Compuerta READY con reloj y control simulados; sin bytes STATUS/ERROR."""

from dataclasses import FrozenInstanceError
import unittest

from host_protocol import build_host_frame
from host_session import (
    HostSession, RecoveryReason, SessionState, StatusQuery, StatusSnapshot,
)

RX = bytes.fromhex("A55A0101000900BC10010002E1008130FD3E")
TX = bytes.fromhex("A55A01022A0900BC10FF0003E10081CF0B2B")
CON = bytes.fromhex("A55A01032A010000B7CD")
READY = StatusSnapshot(True, 3, 0, 3)
INITIALIZING = StatusSnapshot(False, 1, 0, 3)


class HostSessionTests(unittest.TestCase):
    def setUp(self):
        self.now = 100.0
        self.session = HostSession(ready_timeout=5.0, clock=lambda: self.now)

    def activate(self):
        self.session.begin()
        query = self.session.next_status_query()
        self.assertTrue(self.session.accept_status(query, READY))
        self.assertIs(self.session.state, SessionState.ACTIVE)
        return query

    def test_offline_rejects_both_application_directions(self):
        for raw in (RX, TX):
            self.assertFalse(self.session.admit_application_frame(raw))
        self.assertEqual(self.session.stats.application_blocked, 2)
        self.assertEqual(self.session.stats.application_allowed, 0)

    def test_synchronizing_and_wait_ready_do_not_admit_application(self):
        self.session.begin()
        self.assertIs(self.session.state, SessionState.SYNCHRONIZING)
        self.assertFalse(self.session.admit_application_frame(RX))
        self.session.next_status_query()
        self.assertIs(self.session.state, SessionState.WAIT_READY)
        self.assertFalse(self.session.admit_application_frame(TX))

    def test_ready_opens_gate_for_both_directions_without_mutating_bytes(self):
        self.activate()
        for raw in (RX, TX):
            original = bytearray(raw)
            self.assertTrue(self.session.admit_application_frame(original))
            self.assertEqual(original, raw)
        self.assertEqual(self.session.stats.application_allowed, 2)

    def test_initializing_then_new_ready_query(self):
        self.session.begin()
        first = self.session.next_status_query()
        self.assertFalse(self.session.accept_status(first, INITIALIZING))
        self.assertFalse(self.session.admit_application_frame(RX))
        self.assertEqual(self.session.stats.status_accepted, 1)
        second = self.session.next_status_query()
        self.assertNotEqual(first, second)
        self.assertTrue(self.session.accept_status(second, READY))

    def test_failed_init_attempts_do_not_mean_not_ready(self):
        self.session.begin()
        query = self.session.next_status_query()
        degraded = StatusSnapshot(True, 3, 3, 3, faults=7)
        self.assertTrue(self.session.accept_status(query, degraded))
        self.assertEqual(self.session.last_status, degraded)
        self.assertTrue(self.session.admit_application_frame(RX))

    def test_ready_with_missing_configuration_does_not_open_gate(self):
        self.session.begin()
        query = self.session.next_status_query()
        self.assertFalse(self.session.accept_status(query, StatusSnapshot(True, 3, 0, 1)))
        self.assertIs(self.session.state, SessionState.WAIT_READY)
        self.assertFalse(self.session.admit_application_frame(RX))

    def test_older_query_in_same_session_is_ignored(self):
        self.session.begin()
        old = self.session.next_status_query()
        current = self.session.next_status_query()
        self.assertFalse(self.session.accept_status(old, READY))
        self.assertIsNone(self.session.last_status)
        self.assertTrue(self.session.accept_status(current, READY))
        self.assertEqual(self.session.stats.status_ignored, 1)

    def test_old_session_status_cannot_open_new_session(self):
        self.session.begin()
        old = self.session.next_status_query()
        self.session.invalidate(RecoveryReason.MCU_RESET)
        self.session.begin()
        current = self.session.next_status_query()
        self.assertNotEqual(old.session_context, current.session_context)
        self.assertFalse(self.session.accept_status(old, READY))
        self.assertFalse(self.session.admit_application_frame(TX))
        self.assertTrue(self.session.accept_status(current, READY))

    def test_duplicate_status_is_ignored_after_gate_opens(self):
        query = self.activate()
        self.assertFalse(self.session.accept_status(query, INITIALIZING))
        self.assertIs(self.session.state, SessionState.ACTIVE)
        self.assertEqual(self.session.last_status, READY)
        self.assertEqual(self.session.stats.status_accepted, 1)

    def test_wrong_correlation_does_not_consume_pending_query(self):
        self.session.begin()
        query = self.session.next_status_query()
        wrong = StatusQuery(query.session_context, query.correlation_id + 1)
        self.assertFalse(self.session.accept_status(wrong, READY))
        self.assertTrue(self.session.accept_status(query, READY))

    def test_initializing_and_queries_do_not_extend_absolute_deadline(self):
        self.session.begin()
        query = self.session.next_status_query()
        self.now = 104.0
        self.session.accept_status(query, INITIALIZING)
        self.session.next_status_query()
        self.now = 105.0
        self.session.poll()
        self.assertIs(self.session.state, SessionState.RECOVERING)
        self.assertIs(self.session.recovery_reason, RecoveryReason.READINESS_TIMEOUT)
        self.assertIsNone(self.session.last_status)

    def test_ready_at_expired_deadline_is_not_accepted(self):
        self.session.begin()
        query = self.session.next_status_query()
        self.now = 105.0
        self.assertFalse(self.session.accept_status(query, READY))
        self.assertFalse(self.session.admit_application_frame(RX))
        self.assertEqual(self.session.stats.readiness_timeouts, 1)
        self.session.poll()
        self.assertEqual(self.session.stats.readiness_timeouts, 1)

    def test_poll_times_out_even_without_status_queries_or_traffic(self):
        self.session.begin()
        self.now = 106.0
        self.session.poll()
        self.assertIs(self.session.state, SessionState.RECOVERING)
        with self.assertRaises(RuntimeError):
            self.session.next_status_query()

    def test_all_recovery_causes_close_gate_until_new_sync(self):
        for reason in RecoveryReason:
            with self.subTest(reason=reason):
                self.activate()
                self.session.invalidate(reason)
                self.assertIs(self.session.state, SessionState.RECOVERING)
                self.assertIsNone(self.session.last_status)
                self.assertFalse(self.session.admit_application_frame(RX))
                self.assertFalse(self.session.admit_application_frame(TX))
                with self.assertRaises(RuntimeError):
                    self.session.next_status_query()

    def test_close_invalidates_query_and_preserves_counters(self):
        query = self.activate()
        self.session.close()
        self.session.close()
        self.assertIs(self.session.state, SessionState.OFFLINE)
        self.assertIsNone(self.session.last_status)
        self.assertFalse(self.session.accept_status(query, READY))
        self.assertFalse(self.session.admit_application_frame(RX))
        self.assertEqual(self.session.stats.opened, 1)

    def test_begin_again_invalidates_previously_active_context(self):
        old = self.activate()
        self.session.begin()
        new = self.session.next_status_query()
        self.assertFalse(self.session.admit_application_frame(RX))
        self.assertFalse(self.session.accept_status(old, READY))
        self.assertTrue(self.session.accept_status(new, READY))

    def test_blocked_frames_are_not_replayed_on_activation(self):
        self.session.admit_application_frame(RX)
        self.session.admit_application_frame(TX)
        self.activate()
        self.assertEqual(self.session.stats.application_allowed, 0)
        self.assertEqual(self.session.stats.application_blocked, 2)
        self.assertTrue(self.session.admit_application_frame(RX))
        self.assertEqual(self.session.stats.application_allowed, 1)

    def test_active_session_does_not_use_startup_deadline_as_heartbeat(self):
        self.activate()
        self.now = 500.0
        self.session.poll()
        self.assertTrue(self.session.admit_application_frame(RX))
        with self.assertRaises(RuntimeError):
            self.session.next_status_query()

    def test_bad_crc_or_tp_cannot_be_authorized_even_when_active(self):
        self.activate()
        bad_crc = bytearray(RX)
        bad_crc[-1] ^= 1
        bad_tp = build_host_frame(1, 0, bytes.fromhex("BC10010002E1008131"))
        for raw in (bad_crc, bad_tp):
            with self.subTest(raw=raw):
                with self.assertRaises(ValueError):
                    self.session.admit_application_frame(raw)
        self.assertEqual(self.session.stats.application_allowed, 0)

    def test_control_and_confirmation_frames_have_separate_route(self):
        self.activate()
        for raw in (CON, build_host_frame(4, 0, b""), build_host_frame(5, 0, b"")):
            with self.assertRaises(ValueError):
                self.session.admit_application_frame(raw)
        self.assertEqual(self.session.stats.application_allowed, 0)

    def test_invalid_and_inconsistent_snapshots_are_rejected(self):
        cases = [
            (1, 3, 0, 3), (True, 1, 0, 3), (False, 0, 1, 3),
            (False, 4, 0, 3), (False, 3, 0, -1), (False, 3, 0, True),
        ]
        for args in cases:
            with self.subTest(args=args):
                with self.assertRaises(ValueError):
                    StatusSnapshot(*args)
        for faults in (-1, True, 0x100000000):
            with self.assertRaises(ValueError):
                StatusSnapshot(True, 3, 0, 3, faults=faults)

    def test_query_tokens_are_opaque_positive_integers_and_immutable(self):
        for args in ((0, 1), (1, -1), (True, 1), (1, 1.0)):
            with self.assertRaises(ValueError):
                StatusQuery(*args)
        query = StatusQuery(1, 2)
        with self.assertRaises(FrozenInstanceError):
            query.correlation_id = 3
        with self.assertRaises(FrozenInstanceError):
            READY.ready = False

    def test_timeout_must_be_explicit_positive_and_finite(self):
        for value in (0, -1, True, float("inf"), float("nan"), "5"):
            with self.subTest(value=value):
                with self.assertRaises(ValueError):
                    HostSession(ready_timeout=value)

    def test_invalid_api_arguments_do_not_alter_state(self):
        self.activate()
        with self.assertRaises(TypeError):
            self.session.accept_status(object(), READY)
        with self.assertRaises(TypeError):
            self.session.invalidate("MCU_RESET")
        self.assertIs(self.session.state, SessionState.ACTIVE)
