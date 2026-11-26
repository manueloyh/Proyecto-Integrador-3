"""Bounded transport framing shared verbatim by CPython and MicroPython.

The application payload stays opaque. This envelope does not establish READY.
"""
import struct

HEADER_FORMAT = "<2sBBIIB"
HEADER_SIZE = 13
MAX_PAYLOAD = 64


def crc16(data):
    crc = 0xffff
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xffff if crc & 0x8000 else (crc << 1) & 0xffff
    return crc


def encode(operation, sequence, session, payload=b""):
    if len(payload) > MAX_PAYLOAD:
        raise ValueError("Bridge payload exceeds 64 bytes")
    body = struct.pack(HEADER_FORMAT, b"SB", 1, operation, sequence, session, len(payload)) + payload
    return body + struct.pack("<H", crc16(body[2:]))


class Parser:
    def __init__(self):
        self.buffer = b""

    def feed(self, data):
        frames = []
        for byte in data:
            self.buffer += bytes([byte])
            while self.buffer:
                raw = self.buffer
                invalid = (raw[0] != ord("S") or
                           (len(raw) >= 2 and raw[1] != ord("B")) or
                           (len(raw) >= 3 and raw[2] != 1) or
                           (len(raw) >= HEADER_SIZE and raw[12] > MAX_PAYLOAD))
                if invalid:
                    self.buffer = raw[1:]
                    continue
                if len(raw) < HEADER_SIZE:
                    break
                length = HEADER_SIZE + raw[12] + 2
                if len(raw) < length:
                    break
                crc, = struct.unpack("<H", bytes(raw[length-2:length]))
                if crc != crc16(raw[2:length-2]):
                    self.buffer = raw[1:]
                    continue
                _, _, operation, sequence, session, _ = struct.unpack(HEADER_FORMAT, bytes(raw[:HEADER_SIZE]))
                frames.append((operation, sequence, session, bytes(raw[HEADER_SIZE:length-2])))
                self.buffer = raw[length:]
        return frames
