"""Framing KVT incremental: datos sintéticos y vectores históricos, sin IO."""

import random
import unittest

from host_protocol import HostStreamParser, build_host_frame, parse_host_frame


RX = bytes.fromhex("A55A0101000900BC10010002E1008130FD3E")
TX = bytes.fromhex("A55A01022A0900BC10FF0003E10081CF0B2B")
CON = bytes.fromhex("A55A01032A010000B7CD")


class Clock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class HostStreamTests(unittest.TestCase):
    def setUp(self):
        self.clock = Clock()
        self.parser = HostStreamParser(max_payload_length=64, frame_timeout=1.0, clock=self.clock)

    def test_historical_frames_preserve_exact_bytes(self):
        self.assertEqual(self.parser.feed(RX + TX + CON), [RX, TX, CON])
        self.assertEqual(self.parser.stats.frames, 3)
        self.assertEqual(self.parser.buffered_bytes, 0)
        self.assertEqual(self.parser.stats.discarded_bytes, 0)

    def test_every_single_split_of_each_historical_frame(self):
        for raw in (RX, TX, CON):
            for split in range(1, len(raw)):
                with self.subTest(frame=raw.hex(), split=split):
                    parser = HostStreamParser(max_payload_length=9, frame_timeout=1)
                    self.assertEqual(parser.feed(raw[:split]), [])
                    self.assertEqual(parser.feed(raw[split:]), [raw])
                    self.assertEqual(parser.buffered_bytes, 0)

    def test_every_two_splits_of_frame(self):
        for left in range(1, len(TX) - 1):
            for right in range(left + 1, len(TX)):
                parser = HostStreamParser(max_payload_length=9, frame_timeout=1)
                self.assertEqual(parser.feed(TX[:left]), [])
                self.assertEqual(parser.feed(TX[left:right]), [])
                self.assertEqual(parser.feed(TX[right:]), [TX])

    def test_byte_at_a_time_and_seq_ff_zero(self):
        frames = [build_host_frame(2, seq, b"\x00\xA5\x5A") for seq in (0xFE, 0xFF, 0)]
        output = []
        for byte in b"".join(frames):
            output.extend(self.parser.feed(bytes([byte])))
        self.assertEqual(output, frames)
        self.assertEqual([parse_host_frame(raw).sequence for raw in output], [0xFE, 0xFF, 0])

    def test_concatenation_at_every_chunk_size(self):
        stream = RX + TX + CON + RX
        for chunk_size in range(1, len(stream) + 1):
            with self.subTest(chunk_size=chunk_size):
                parser = HostStreamParser(max_payload_length=9, frame_timeout=1)
                output = []
                for offset in range(0, len(stream), chunk_size):
                    output.extend(parser.feed(stream[offset:offset + chunk_size]))
                self.assertEqual(output, [RX, TX, CON, RX])

    def test_complete_frames_and_incomplete_tail(self):
        self.assertEqual(self.parser.feed(RX + TX + CON[:4]), [RX, TX])
        self.assertEqual(self.parser.buffered_bytes, 4)
        self.assertEqual(self.parser.feed(CON[4:]), [CON])

    def test_noise_and_split_sync(self):
        self.assertEqual(self.parser.feed(b"\x00\x5A\xFF\xA5"), [])
        self.assertEqual(self.parser.buffered_bytes, 1)
        self.assertEqual(self.parser.feed(RX[1:] + b"\xFF"), [RX])
        self.assertEqual(self.parser.stats.discarded_bytes, 4)
        self.assertEqual(self.parser.buffered_bytes, 0)

    def test_overlapping_sync_prefix(self):
        self.assertEqual(self.parser.feed(b"\xA5\xA5"), [])
        self.assertEqual(self.parser.feed(TX[1:]), [TX])
        self.assertEqual(self.parser.stats.discarded_bytes, 1)

    def test_sync_and_complete_frame_inside_payload_are_opaque(self):
        outer = build_host_frame(2, 0, b"\x00" + CON + b"\xA5\x5A\x00")
        boundary = 7 + 1 + len(CON)
        self.assertEqual(self.parser.feed(outer[:boundary]), [])
        self.assertEqual(self.parser.feed(outer[boundary:]), [outer])
        self.assertEqual(self.parser.stats.frames, 1)

    def test_sync_can_be_split_between_crc_and_next_frame(self):
        # Find a frame whose final CRC byte equals SYNC1.
        raw = next(build_host_frame(1, seq, b"") for seq in range(256)
                   if build_host_frame(1, seq, b"")[-1] == 0xA5)
        self.assertEqual(self.parser.feed(raw + RX[:1]), [raw])
        self.assertEqual(self.parser.feed(RX[1:]), [RX])

    def test_payload_limit_is_inclusive(self):
        for length in (0, 1, 64):
            with self.subTest(length=length):
                raw = build_host_frame(1, 0, bytes(length))
                self.assertEqual(self.parser.feed(raw), [raw])

    def test_empty_payload_only_configuration(self):
        parser = HostStreamParser(max_payload_length=0, frame_timeout=1)
        empty = build_host_frame(1, 0, b"")
        self.assertEqual(parser.feed(empty + RX + empty), [empty, empty])
        self.assertEqual(parser.stats.length_errors, 1)
        self.assertLessEqual(parser.stats.peak_buffer_size, 9)

    def test_oversize_length_is_rejected_at_header_without_waiting(self):
        header = bytes.fromhex("A55A010200FFFF")
        self.assertEqual(self.parser.feed(header), [])
        self.assertEqual(self.parser.stats.length_errors, 1)
        self.assertEqual(self.parser.buffered_bytes, 0)
        self.assertEqual(self.parser.feed(TX), [TX])

    def test_large_input_is_processed_with_bounded_buffer(self):
        parser = HostStreamParser(max_payload_length=9, max_buffer_size=18, frame_timeout=1)
        frames = [RX, TX, CON] * 1000
        self.assertEqual(parser.feed(b"".join(frames)), frames)
        self.assertLessEqual(parser.stats.peak_buffer_size, 18)
        self.assertEqual(parser.buffered_bytes, 0)

    def test_large_noise_is_discarded_with_bounded_buffer(self):
        self.assertEqual(self.parser.feed(b"\x00" * 100000 + RX), [RX])
        self.assertEqual(self.parser.stats.discarded_bytes, 100000)
        self.assertLessEqual(self.parser.stats.peak_buffer_size, 73)

    def test_explicit_larger_buffer_limit(self):
        parser = HostStreamParser(max_payload_length=9, max_buffer_size=37, frame_timeout=1)
        self.assertEqual(parser.feed((RX + CON) * 20), [RX, CON] * 20)
        self.assertLessEqual(parser.stats.peak_buffer_size, 37)

    def test_multibyte_length_and_maximum_wire_payload(self):
        for length in (256, 259, 65535):
            with self.subTest(length=length):
                parser = HostStreamParser(max_payload_length=length, frame_timeout=1,
                                          clock=self.clock)
                payload = (bytes(range(256)) * 256)[:length]
                raw = build_host_frame(2, 42, payload)
                self.assertEqual(parser.feed(raw[:7]), [])
                self.assertEqual(parser.feed(raw[7:]), [raw])
                self.assertEqual(parse_host_frame(raw).payload, payload)
                self.assertLessEqual(parser.stats.peak_buffer_size, length + 9)

    def test_bad_crc_resynchronizes_to_following_frame(self):
        bad = bytearray(TX)
        bad[-1] ^= 1
        self.assertEqual(self.parser.feed(bytes(bad) + CON), [CON])
        self.assertEqual(self.parser.stats.crc_errors, 1)
        self.assertEqual(self.parser.stats.discarded_bytes, len(TX))

    def test_corrupt_candidate_does_not_swallow_nested_valid_frame(self):
        bad = bytearray(build_host_frame(1, 1, CON))
        bad[-1] ^= 1
        self.assertEqual(self.parser.feed(bytes(bad) + RX), [CON, RX])
        self.assertEqual(self.parser.stats.crc_errors, 1)

    def test_wrong_version_is_rejected_before_complete_header(self):
        self.assertEqual(self.parser.feed(b"\xA5\x5A\x02"), [])
        self.assertEqual(self.parser.stats.version_errors, 1)
        self.assertEqual(self.parser.feed(CON), [CON])

    def test_lost_byte_is_detected_and_following_frame_recovered(self):
        damaged = TX[:10] + TX[11:]
        self.assertEqual(self.parser.feed(damaged + RX), [RX])
        self.assertGreaterEqual(self.parser.stats.crc_errors, 1)

    def test_inserted_byte_is_detected_and_following_frame_recovered(self):
        damaged = TX[:10] + b"\xFF" + TX[10:]
        self.assertEqual(self.parser.feed(damaged + RX), [RX])
        self.assertGreaterEqual(self.parser.stats.crc_errors, 1)

    def test_corrupt_length_smaller_than_actual_resynchronizes(self):
        damaged = TX[:5] + b"\x01\x00" + TX[7:]
        self.assertEqual(self.parser.feed(damaged + RX), [RX])
        self.assertGreaterEqual(self.parser.stats.crc_errors, 1)

    def test_error_recovery_is_independent_of_chunk_boundaries(self):
        crc_error = bytearray(TX)
        crc_error[-1] ^= 1
        version_error = RX[:2] + b"\x02" + RX[3:]
        oversize_header = bytes.fromhex("A55A010200FFFF")
        stream = RX + b"\xFF\xA5" + bytes(crc_error) + oversize_header + version_error + CON + TX
        for size in range(1, len(stream) + 1):
            with self.subTest(chunk_size=size):
                parser = HostStreamParser(max_payload_length=64, frame_timeout=1,
                                          clock=self.clock)
                output = []
                for offset in range(0, len(stream), size):
                    output.extend(parser.feed(stream[offset:offset + size]))
                self.assertEqual(output, [RX, CON, TX])
                self.assertEqual(parser.stats.crc_errors, 1)
                self.assertEqual(parser.stats.version_errors, 1)
                self.assertEqual(parser.stats.length_errors, 1)
                self.assertEqual(sum(map(len, output)) + parser.stats.discarded_bytes
                                 + parser.buffered_bytes, len(stream))

    def test_in_range_corrupt_length_waits_until_explicit_poll_timeout(self):
        header = bytes.fromhex("A55A0102004000")
        self.assertEqual(self.parser.feed(header + RX), [])
        self.clock.now = 0.99
        self.assertEqual(self.parser.poll(), [])
        self.clock.now = 1.0
        self.assertEqual(self.parser.poll(), [RX])
        self.assertEqual(self.parser.stats.timeouts, 1)
        self.assertEqual(self.parser.stats.discarded_bytes, len(header))

    def test_timeout_before_new_bytes_does_not_join_old_fragment(self):
        self.assertEqual(self.parser.feed(TX[:8]), [])
        self.clock.now = 1.0
        self.assertEqual(self.parser.feed(TX[8:] + CON), [CON])
        self.assertEqual(self.parser.stats.timeouts, 1)

    def test_slow_fragments_do_not_extend_frame_deadline(self):
        self.parser.feed(TX[:3])
        self.clock.now = 0.75
        self.parser.feed(TX[3:7])
        self.clock.now = 1.0
        self.assertEqual(self.parser.feed(TX[7:] + CON), [CON])
        self.assertEqual(self.parser.stats.timeouts, 1)

    def test_partial_header_and_lone_sync_byte_can_expire(self):
        for fragment in (b"\xA5", TX[:2], TX[:6]):
            with self.subTest(fragment=fragment.hex()):
                self.clock.now = 0
                parser = HostStreamParser(max_payload_length=9, frame_timeout=1, clock=self.clock)
                self.assertEqual(parser.feed(fragment), [])
                self.clock.now = 1
                self.assertEqual(parser.poll(), [])
                self.assertEqual(parser.buffered_bytes, 0)
                self.assertEqual(parser.stats.timeouts, 1)

    def test_poll_is_idempotent_when_empty(self):
        self.assertEqual(self.parser.feed(b""), [])
        self.clock.now = 100
        self.assertEqual(self.parser.poll(), [])
        self.assertEqual(self.parser.stats.timeouts, 0)

    def test_reset_prevents_fragments_crossing_sessions(self):
        self.parser.feed(TX[:8])
        self.parser.reset()
        self.assertEqual(self.parser.buffered_bytes, 0)
        self.assertEqual(self.parser.stats.discarded_bytes, 8)
        self.assertEqual(self.parser.feed(TX[8:] + CON), [CON])
        self.assertEqual(self.parser.stats.timeouts, 0)

    def test_stats_survive_reset(self):
        self.parser.feed(RX)
        self.parser.reset()
        self.parser.reset()
        self.assertEqual(self.parser.stats.frames, 1)
        self.assertEqual(self.parser.stats.discarded_bytes, 0)

    def test_input_buffer_mutations_do_not_change_pending_bytes(self):
        source = bytearray(TX[:8])
        self.assertEqual(self.parser.feed(source), [])
        source[:] = b"\x00" * len(source)
        self.assertEqual(self.parser.feed(memoryview(TX)[8:]), [TX])

    def test_unknown_and_reserved_types_remain_dispatcher_responsibility(self):
        frames = [build_host_frame(kind, 0, b"\x00") for kind in (4, 5, 0x99)]
        self.assertEqual(self.parser.feed(b"".join(frames)), frames)
        self.assertEqual([parse_host_frame(raw).message_type for raw in frames], [4, 5, 0x99])

    def test_random_fragmentation_is_reproducible(self):
        rng = random.Random(20261022)
        frames = [build_host_frame(2, index % 256, rng.randbytes(index % 65))
                  for index in range(300)]
        stream = b"".join(frames)
        output = []
        offset = 0
        while offset < len(stream):
            count = rng.randrange(1, 200)
            output.extend(self.parser.feed(stream[offset:offset + count]))
            offset += count
        self.assertEqual(output, frames)
        self.assertLessEqual(self.parser.stats.peak_buffer_size, 73)

    def test_invalid_configuration_is_rejected(self):
        for length in (-1, 65536, 1.5, True):
            with self.subTest(length=length):
                with self.assertRaises(ValueError):
                    HostStreamParser(max_payload_length=length, frame_timeout=1)
        for timeout in (0, -1, float("inf"), float("nan")):
            with self.subTest(timeout=timeout):
                with self.assertRaises(ValueError):
                    HostStreamParser(max_payload_length=9, frame_timeout=timeout)
        for capacity in (0, 17, 18.5, True):
            with self.subTest(capacity=capacity):
                with self.assertRaises(ValueError):
                    HostStreamParser(max_payload_length=9, frame_timeout=1,
                                     max_buffer_size=capacity)


if __name__ == "__main__":
    unittest.main()
