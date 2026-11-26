import sys
from pathlib import Path
import unittest
import binascii
import importlib.util
import types
import io
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "software"))
from esp32_bridge_probe import Parser, encode, peer_status
import struct
from esp32_bridge_wire import crc16
import esp32_bridge_wire as wire

spec = importlib.util.spec_from_file_location(
    "esp32_app", Path(__file__).resolve().parents[2] / "firmware/esp32_bridge/main.py")
app = importlib.util.module_from_spec(spec)
spec.loader.exec_module(app)


class BridgeFrames(unittest.TestCase):
    def test_peer_status_and_malformed_fields(self):
        payload = struct.pack("<4s7I", b"STM1", 8000000, 0, 0, 0, 0, 1, 0)
        self.assertEqual(peer_status(payload)["host_online"], 0)
        for bad in (payload[:-1], b"FAIL" + payload[4:], struct.pack("<4s7I", b"STM1", 1, 0, 0, 0, 0, 1, 0)):
            with self.assertRaises(ValueError):
                peer_status(bad)
    def test_parser_with_micropython_bytearray_restrictions(self):
        class RestrictedBytearray(bytearray):
            def __delitem__(self, key):
                raise TypeError("MicroPython bytearray deletion unsupported")
        frame = encode(1, 5, 7)
        with patch.object(wire, "bytearray", RestrictedBytearray, create=True):
            self.assertEqual(Parser().feed(b"boot\n" + frame), [(1, 5, 7, b"")])

    def test_real_usb_loop_with_micropython_bytearray_restrictions(self):
        class RestrictedBytearray(bytearray):
            def startswith(self, *args):
                raise AttributeError("MicroPython bytearray has no startswith")
        frame = encode(1, 123, 456)
        stdin = io.StringIO("bad\nSB1 NOTHEX\nSB1 " + frame.hex() + "\n")
        stdout = io.StringIO()
        class Poll:
            def register(self, *args): pass
            def poll(self, *args):
                if stdin.tell() == len(stdin.getvalue()):
                    raise StopIteration("end of USB input")
                return [(stdin, 1)]
        timer = types.SimpleNamespace(ticks_ms=lambda: 1, ticks_diff=lambda a, b: a-b)
        with patch.dict(sys.modules, {"sys": types.SimpleNamespace(stdin=stdin, stdout=stdout),
                                      "select": types.SimpleNamespace(poll=Poll, POLLIN=1), "time": timer}), \
                patch.object(app, "bytearray", RestrictedBytearray, create=True), \
                patch.object(wire, "bytearray", RestrictedBytearray, create=True):
            with self.assertRaises(StopIteration):
                app.main()
        line = stdout.getvalue().strip()
        self.assertTrue(line.startswith("SB1 "))
        self.assertEqual(Parser().feed(bytes.fromhex(line[4:])), [(0x81, 123, 456, app.IDENTITY)])

    def test_all_lengths_and_fragmentation_with_binary_payload(self):
        for length in range(65):
            payload = bytes(range(length))
            frame = encode(2, 0xffffffff, 0x12345678, payload)
            self.assertEqual(crc16(frame[2:-2]), binascii.crc_hqx(frame[2:-2], 0xffff))
            parser = Parser()
            result = []
            for byte in frame:
                result.extend(parser.feed(bytes([byte])))
                self.assertLessEqual(len(parser.buffer), 79)
            self.assertEqual(result, [(2, 0xffffffff, 0x12345678, payload)])

    def test_noise_and_two_frames(self):
        frame = encode(1, 1, 3)
        self.assertEqual(Parser().feed(b"boot log\r\nSS" + frame + frame),
                         [(1, 1, 3, b""), (1, 1, 3, b"")])

    def test_recovery_from_corrupt_frame(self):
        frame = encode(1, 23, 42)
        for index in range(len(frame)):
            corrupt = bytearray(frame)
            corrupt[index] ^= 0x80
            parser = Parser()
            self.assertEqual(parser.feed(corrupt + frame), [(1, 23, 42, b"")])

    def test_known_reference_vector(self):
        self.assertEqual(encode(1, 1, 0x12345678).hex(),
                         "534201010100000078563412005db9")

    def test_oversize_rejected(self):
        with self.assertRaises(ValueError):
            encode(2, 1, 1, b"x" * 65)

    def test_real_application_info_preserves_correlation(self):
        response = app.info_reply((1, 123, 456, b""))
        self.assertEqual(Parser().feed(response), [(0x81, 123, 456, app.IDENTITY)])
        self.assertIsNone(app.info_reply((1, 123, 456, b"unexpected")))

    def test_real_exchange_echo_reply_and_stale_nonce(self):
        for stale in (False, True):
            class FakeClock:
                now = 0
                def ticks_ms(self): return self.now
                def ticks_diff(self, left, right): return left - right
                def sleep_ms(self, duration): self.now += duration
            class FakeUART:
                def __init__(self, *args, **kwargs): self.buffer = bytearray()
                def read(self, length=None):
                    length = len(self.buffer) if length is None else length
                    result = bytes(self.buffer[:length])
                    del self.buffer[:length]
                    return result or None
                def write(self, data):
                    self.buffer.extend(data)
                    self.buffer.extend(encode(0x82, 1, 7 if stale else 2, b"reply"))
                    return len(data)
                def txdone(self): return True
            class FakePin:
                OPEN_DRAIN = 7
                PULL_UP = 1
                def __init__(self, *args, **kwargs): pass
                def value(self): return 1
            with patch.dict(sys.modules, {"machine": types.SimpleNamespace(UART=FakeUART, Pin=FakePin),
                                          "time": FakeClock()}):
                response = Parser().feed(app.Bridge().exchange((2, 1, 2, b"request")))
            expected = (0xe2, 1, 2, b"\x04") if stale else (0x82, 1, 2, b"reply")
            self.assertEqual(response, [expected])


if __name__ == "__main__":
    unittest.main()
