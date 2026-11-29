"""Regresión histórica y validación estructural; no requiere KNX Virtual."""

import unittest

from knx_tp import (
    cemi_to_tp,
    knx_tp_checksum,
    tp_to_cemi,
    validate_tp_frame,
)
from host_protocol import build_host_frame, parse_host_frame


RX_VECTORS = (
    ("2900BCE010010001010081", "BC10010001E1008133"),
    ("2900BCE010010001010080", "BC10010001E1008032"),
    ("2900BCE010010002010081", "BC10010002E1008130"),
    ("2900BCE010010002010080", "BC10010002E1008031"),
)
TX_VECTORS = (
    ("BC10FF0003E10081CF", "1100BCE010FF0003010081"),
    ("BC10FF0003E10080CE", "1100BCE010FF0003010080"),
)


def with_check(body):
    # Independent XOR oracle for synthetic frames.
    check = 0
    for byte in body:
        check ^= byte
    return body + bytes([check ^ 0xFF])


class KnxTpTests(unittest.TestCase):
    def test_rx_historical_vectors(self):
        for cemi, tp in RX_VECTORS:
            with self.subTest(cemi=cemi):
                self.assertEqual(cemi_to_tp(bytes.fromhex(cemi)), bytes.fromhex(tp))

    def test_tx_historical_vectors(self):
        for tp, cemi in TX_VECTORS:
            with self.subTest(tp=tp):
                raw_tp = bytes.fromhex(tp)
                self.assertIsNone(validate_tp_frame(raw_tp))
                self.assertEqual(tp_to_cemi(raw_tp), bytes.fromhex(cemi))

    def test_checksum_historical_vectors(self):
        for _, tp in RX_VECTORS:
            raw = bytes.fromhex(tp)
            self.assertEqual(knx_tp_checksum(raw[:-1]), raw[-1])
        for tp, _ in TX_VECTORS:
            raw = bytes.fromhex(tp)
            self.assertEqual(knx_tp_checksum(raw[:-1]), raw[-1])

    def test_every_truncated_rx_prefix_is_rejected(self):
        raw = bytes.fromhex(RX_VECTORS[2][0])
        for size in range(len(raw)):
            with self.subTest(size=size):
                with self.assertRaises(ValueError):
                    cemi_to_tp(raw[:size])

    def test_every_truncated_tp_prefix_is_rejected(self):
        raw = bytes.fromhex(TX_VECTORS[0][0])
        for size in range(len(raw)):
            for function in (validate_tp_frame, tp_to_cemi):
                with self.subTest(size=size, function=function.__name__):
                    with self.assertRaises(ValueError):
                        function(raw[:size])

    def test_cemi_extra_bytes_are_rejected(self):
        raw = bytes.fromhex(RX_VECTORS[2][0])
        with self.assertRaisesRegex(ValueError, "Longitud"):
            cemi_to_tp(raw + b"\x00")

    def test_cemi_inconsistent_lengths_are_rejected(self):
        raw = bytearray(bytes.fromhex(RX_VECTORS[2][0]))
        for length in (0, 2, 15):
            with self.subTest(length=length):
                raw[8] = length
                with self.assertRaisesRegex(ValueError, "Longitud"):
                    cemi_to_tp(bytes(raw))

    def test_cemi_lengths_do_not_wrap_at_four_bits(self):
        for length in (16, 17, 255):
            with self.subTest(length=length):
                # Supply the declared APDU: rejection must be about the range.
                raw = bytes.fromhex("2900BCE010010002")
                raw += bytes([length]) + bytes(length + 1)
                with self.assertRaisesRegex(ValueError, "rango"):
                    cemi_to_tp(raw)

    def test_non_indication_services_are_rejected(self):
        for code in (0x11, 0x2E, 0x2B, 0x00):
            with self.subTest(code=code):
                raw = bytes([code]) + bytes.fromhex(RX_VECTORS[2][0])[1:]
                with self.assertRaisesRegex(NotImplementedError, "Message Code"):
                    cemi_to_tp(raw)

    def test_additional_information_is_explicitly_rejected(self):
        raw = bytes.fromhex(RX_VECTORS[2][0])
        raw = raw[:1] + b"\x03\x01\x01\x00" + raw[2:]
        with self.assertRaisesRegex(NotImplementedError, "Additional"):
            cemi_to_tp(raw)

    def test_extended_frames_are_explicitly_rejected(self):
        raw = bytearray(bytes.fromhex(RX_VECTORS[2][0]))
        raw[2] &= 0x7F
        with self.assertRaisesRegex(NotImplementedError, "extendido"):
            cemi_to_tp(bytes(raw))
        tp = bytearray(bytes.fromhex(TX_VECTORS[0][0]))
        tp[0] &= 0x7F
        tp = with_check(bytes(tp[:-1]))
        for function in (validate_tp_frame, tp_to_cemi):
            with self.subTest(function=function.__name__):
                with self.assertRaisesRegex(NotImplementedError, "extendido"):
                    function(tp)

    def test_ctrl2_information_cannot_be_silently_lost(self):
        for low_bits in range(1, 16):
            with self.subTest(low_bits=low_bits):
                raw = bytearray(bytes.fromhex(RX_VECTORS[2][0]))
                raw[3] |= low_bits
                with self.assertRaisesRegex(NotImplementedError, "ctrl2"):
                    cemi_to_tp(bytes(raw))

    def test_tp_corruption_is_rejected(self):
        raw = bytes.fromhex(TX_VECTORS[0][0])
        for offset in range(len(raw)):
            with self.subTest(offset=offset):
                bad = bytearray(raw)
                bad[offset] ^= 1
                for function in (validate_tp_frame, tp_to_cemi):
                    with self.assertRaises(ValueError):
                        function(bytes(bad))

    def test_tp_wrong_length_with_valid_checksum_is_rejected(self):
        body = bytes.fromhex(TX_VECTORS[0][0])[:-1]
        malformed = (
            with_check(body[:5] + b"\xE2" + body[6:]),
            with_check(body + b"\x00"),
            with_check(body[:-1]),
        )
        for raw in malformed:
            for function in (validate_tp_frame, tp_to_cemi):
                with self.subTest(raw=raw.hex(), function=function.__name__):
                    with self.assertRaisesRegex(ValueError, "Longitud"):
                        function(raw)

    def test_all_standard_lengths_and_opaque_payload(self):
        for length in range(16):
            with self.subTest(length=length):
                apdu = (b"\x00\xA5\x5A\xFF" * 4)[:length + 1]
                tp = with_check(bytes.fromhex("BC1234ABCD") + bytes([0xE0 | length]) + apdu)
                request = bytes.fromhex("1100BCE01234ABCD") + bytes([length]) + apdu
                self.assertEqual(tp_to_cemi(tp), request)
                indication = b"\x29" + request[1:]
                self.assertEqual(cemi_to_tp(indication), tp)

    def test_address_type_hop_count_and_control_are_preserved(self):
        # Synthetic structural coverage, not a new KNX Virtual validation.
        for ctrl1 in (0xBC, 0x9C, 0xB4):
            for high_bits in range(0, 256, 16):
                with self.subTest(ctrl1=ctrl1, routing=high_bits):
                    body = bytes([ctrl1]) + bytes.fromhex("1234ABCD")
                    tp = with_check(body + bytes([high_bits | 1]) + b"\x00\x81")
                    cemi = tp_to_cemi(tp)
                    self.assertEqual(cemi[2:4], bytes([ctrl1, high_bits]))
                    self.assertEqual(cemi[4:8], bytes.fromhex("1234ABCD"))
                    self.assertEqual(cemi_to_tp(b"\x29" + cemi[1:]), tp)

    def test_kvt_pipelines_match_historical_frames(self):
        rx_tp = cemi_to_tp(bytes.fromhex(RX_VECTORS[2][0]))
        self.assertEqual(
            build_host_frame(1, 0, rx_tp),
            bytes.fromhex("A55A0101000900BC10010002E1008130FD3E"),
        )
        tx_req = bytes.fromhex("A55A01022A0900BC10FF0003E10081CF0B2B")
        parsed = parse_host_frame(tx_req)
        self.assertEqual(parsed.sequence, 0x2A)
        self.assertEqual(tp_to_cemi(parsed.payload), bytes.fromhex(TX_VECTORS[0][1]))

    def test_valid_kvt_crc_does_not_replace_tp_validation(self):
        tp = bytearray(bytes.fromhex(TX_VECTORS[0][0]))
        tp[-1] ^= 1
        parsed = parse_host_frame(build_host_frame(2, 42, bytes(tp)))
        with self.assertRaisesRegex(ValueError, "checksum"):
            tp_to_cemi(parsed.payload)


if __name__ == "__main__":
    unittest.main()
