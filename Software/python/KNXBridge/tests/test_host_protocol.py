"""KVT v1 regression tests; no KNX connection or simulator is required.

Run from KNXBridge with:
    .venv/Scripts/python.exe -B -m unittest discover -s tests -v

The hexadecimal fixtures come from SmartHomeBridge_Contexto_Completo.md,
sections 8.5 and 9.5. They describe historical experiments, not new bus tests.
"""

import binascii
import unittest

from host_protocol import build_host_frame, crc16_ccitt_false, parse_host_frame


# name, message type, sequence, TP/status payload, exact wire frame
VECTORS = (
    (
        "historical_rx_on", 0x01, 0x2A,
        "BC 10 01 00 01 E1 00 81 33",
        "A5 5A 01 01 2A 09 00 BC 10 01 00 01 E1 00 81 33 AE 93",
    ),
    (
        "rx_on", 0x01, 0x00,
        "BC 10 01 00 02 E1 00 81 30",
        "A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E",
    ),
    (
        "rx_off", 0x01, 0x00,
        "BC 10 01 00 02 E1 00 80 31",
        "A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 80 31 ED 1D",
    ),
    (
        "tx_request", 0x02, 0x2A,
        "BC 10 FF 00 03 E1 00 81 CF",
        "A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B",
    ),
    (
        "tx_confirmation", 0x03, 0x2A, "00",
        "A5 5A 01 03 2A 01 00 00 B7 CD",
    ),
)


class HostProtocolTests(unittest.TestCase):
    def test_build_matches_historical_wire_vectors(self):
        for name, kind, sequence, payload, wire in VECTORS:
            with self.subTest(vector=name):
                self.assertEqual(
                    build_host_frame(kind, sequence, bytes.fromhex(payload)),
                    bytes.fromhex(wire),
                )

    def test_parse_historical_wire_vectors(self):
        # Parse literals independently of the builder so shared defects cannot
        # hide behind a successful round trip.
        for name, kind, sequence, payload, wire in VECTORS:
            with self.subTest(vector=name):
                parsed = parse_host_frame(bytes.fromhex(wire))
                self.assertEqual(parsed.version, 0x01)
                self.assertEqual(parsed.message_type, kind)
                self.assertEqual(parsed.sequence, sequence)
                self.assertEqual(parsed.payload, bytes.fromhex(payload))

    def test_crc_known_check_value(self):
        self.assertEqual(crc16_ccitt_false(b"123456789"), 0x29B1)
        self.assertEqual(crc16_ccitt_false(b""), 0xFFFF)

    def test_crc_scope_and_little_endian_order(self):
        for name, _, _, _, wire in VECTORS:
            with self.subTest(vector=name):
                raw = bytes.fromhex(wire)
                expected = binascii.crc_hqx(raw[2:-2], 0xFFFF)
                self.assertEqual(crc16_ccitt_false(raw[2:-2]), expected)
                self.assertEqual(raw[-2:], expected.to_bytes(2, "little"))

    def test_corruption_of_header_payload_and_crc_is_rejected(self):
        raw = bytes.fromhex(VECTORS[0][4])
        for offset in (3, 4, *range(7, len(raw))):
            with self.subTest(offset=offset):
                corrupted = bytearray(raw)
                corrupted[offset] ^= 1
                with self.assertRaisesRegex(ValueError, "CRC"):
                    parse_host_frame(bytes(corrupted))

    def test_historical_corruption_crc(self):
        corrupted = bytearray(bytes.fromhex(VECTORS[0][4]))
        corrupted[12] ^= 1
        self.assertEqual(crc16_ccitt_false(corrupted[2:-2]), 0xE51A)
        with self.assertRaisesRegex(ValueError, "CRC"):
            parse_host_frame(bytes(corrupted))

    def test_wrong_sync_is_rejected(self):
        for offset in (0, 1):
            with self.subTest(offset=offset):
                raw = bytearray(bytes.fromhex(VECTORS[0][4]))
                raw[offset] ^= 1
                with self.assertRaisesRegex(ValueError, "SYNC"):
                    parse_host_frame(bytes(raw))

    def test_unsupported_version_with_valid_crc_is_rejected(self):
        raw = bytearray(bytes.fromhex(VECTORS[0][4]))
        raw[2] = 0x02
        raw[-2:] = binascii.crc_hqx(raw[2:-2], 0xFFFF).to_bytes(2, "little")
        with self.assertRaisesRegex(ValueError, "Version"):
            parse_host_frame(bytes(raw))

    def test_every_truncated_prefix_is_rejected(self):
        raw = bytes.fromhex(VECTORS[0][4])
        for size in range(len(raw)):
            with self.subTest(size=size):
                with self.assertRaises(ValueError):
                    parse_host_frame(raw[:size])

    def test_inconsistent_lengths_are_rejected(self):
        raw = bytes.fromhex(VECTORS[0][4])
        for length in (0, 8, 10, 0xFFFF):
            with self.subTest(length=length):
                malformed = bytearray(raw)
                malformed[5:7] = length.to_bytes(2, "little")
                with self.assertRaisesRegex(ValueError, "Longitud"):
                    parse_host_frame(bytes(malformed))

    def test_trailing_bytes_and_concatenated_frames_are_rejected(self):
        # This API accepts one complete frame; streaming is a later stage.
        raw = bytes.fromhex(VECTORS[0][4])
        for suffix in (b"\x00", raw):
            with self.subTest(suffix_length=len(suffix)):
                with self.assertRaisesRegex(ValueError, "Longitud"):
                    parse_host_frame(raw + suffix)

    def test_payload_is_opaque_and_length_is_little_endian(self):
        payload = bytes(range(256)) + b"\xA5\x5A\x00"
        raw = build_host_frame(0x01, 0, payload)
        self.assertEqual(raw[5:7], b"\x03\x01")
        self.assertEqual(len(raw), 9 + len(payload))
        self.assertEqual(parse_host_frame(raw).payload, payload)

    def test_empty_and_maximum_wire_payload(self):
        # 65535 is the wire field limit, not an agreed UART buffer size.
        for payload in (b"", b"\xA5" * 0xFFFF):
            with self.subTest(size=len(payload)):
                raw = build_host_frame(0x01, 0, payload)
                self.assertEqual(len(raw), 9 + len(payload))
                self.assertEqual(parse_host_frame(raw).payload, payload)

    def test_oversized_payload_is_rejected(self):
        with self.assertRaises(ValueError):
            build_host_frame(0x01, 0, b"\x00" * 0x10000)

    def test_sequence_boundaries_are_preserved(self):
        # Sequence allocation/wraparound is the caller's responsibility.
        for sequence in (0xFF, 0x00):
            with self.subTest(sequence=sequence):
                raw = build_host_frame(0x01, sequence, b"\x00")
                self.assertEqual(raw[4], sequence)
                self.assertEqual(parse_host_frame(raw).sequence, sequence)

    def test_out_of_range_byte_fields_are_rejected(self):
        for value in (-1, 0x100):
            with self.subTest(field="message_type", value=value):
                with self.assertRaises(ValueError):
                    build_host_frame(value, 0, b"")
            with self.subTest(field="sequence", value=value):
                with self.assertRaises(ValueError):
                    build_host_frame(0x01, value, b"")


if __name__ == "__main__":
    unittest.main()
