"""Check source-document vectors, not a recovered bridge or production parser."""
from pathlib import Path
import binascii
import functools
import json
import operator
import unittest

ROOT = Path(__file__).resolve().parents[2]
FIXTURE = json.loads((ROOT / 'tests/fixtures/kvt-v1/documented-vectors.json').read_text(encoding='utf-8'))


class DocumentedKvtVectors(unittest.TestCase):
    def test_crc_reference_check_value(self):
        self.assertEqual(binascii.crc_hqx(b'123456789', 0xFFFF), 0x29B1)

    def test_knx_check_bytes(self):
        for vector in FIXTURE['vectors']:
            with self.subTest(vector=vector['name']):
                tp = bytes.fromhex(vector['tp_hex'])
                self.assertEqual(0xFF ^ functools.reduce(operator.xor, tp[:-1], 0), tp[-1])

    def test_standard_cemi_examples_match_documented_tp(self):
        # Only these standard L_Data.ind examples with zero additional information.
        for vector in FIXTURE['vectors']:
            with self.subTest(vector=vector['name']):
                cemi = bytes.fromhex(vector['cemi_hex'])
                tp = bytes.fromhex(vector['tp_hex'])
                self.assertEqual(cemi[:2], b'\x29\x00')
                self.assertEqual(tp[0], cemi[2])
                self.assertEqual(tp[1:5], cemi[4:8])
                self.assertEqual(tp[5], (cemi[3] & 0xF0) | (cemi[8] & 0x0F))
                self.assertEqual(tp[6:-1], cemi[9:])

    def test_host_header_length_and_payload(self):
        for vector in FIXTURE['vectors']:
            with self.subTest(vector=vector['name']):
                frame = bytes.fromhex(vector['host_hex'])
                payload = bytes.fromhex(vector['tp_hex'])
                self.assertEqual(frame[:4], b'\xA5\x5A\x01\x01')
                self.assertEqual(frame[4], vector['sequence'])
                self.assertEqual(int.from_bytes(frame[5:7], 'little'), len(payload))
                self.assertEqual(len(frame), 9 + len(payload))
                self.assertEqual(frame[7:-2], payload)

    def test_host_crc_values_and_byte_order(self):
        for vector in FIXTURE['vectors']:
            with self.subTest(vector=vector['name']):
                frame = bytes.fromhex(vector['host_hex'])
                self.assertEqual(binascii.crc_hqx(frame[2:-2], 0xFFFF), vector['crc'])
                self.assertEqual(int.from_bytes(frame[-2:], 'little'), vector['crc'])

    def test_documented_corruption_changes_crc(self):
        case = FIXTURE['corruption']
        vector = next(v for v in FIXTURE['vectors'] if v['name'] == case['vector'])
        frame = bytearray.fromhex(vector['host_hex'])
        frame[case['index']] ^= case['xor']
        received = int.from_bytes(frame[-2:], 'little')
        calculated = binascii.crc_hqx(frame[2:-2], 0xFFFF)
        self.assertEqual(received, case['received_crc'])
        self.assertEqual(calculated, case['calculated_crc'])
        self.assertNotEqual(calculated, received)


if __name__ == '__main__':
    unittest.main()
