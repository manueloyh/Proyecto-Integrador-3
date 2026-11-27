"""ADR0007 control codecs. KVT v1 and full KNX TP remain unchanged."""
from dataclasses import dataclass
import struct
from host_protocol import build_host_frame, parse_host_frame
from host_session import StatusSnapshot

PROFILE = 1
QUERY, HELLO, CLOSE, ACTIVATE = 0, 1, 2, 3

class PeerError(ConnectionError):
    def __init__(self, code, certainty, reference):
        self.code, self.certainty, self.reference = code, certainty, reference
        super().__init__(f"STM32 ERROR code={code} certainty={certainty} ref={reference}")

@dataclass(frozen=True)
class ControlStatus:
    snapshot: StatusSnapshot
    active: bool

def control(sequence, opcode, source=None):
    if opcode not in (QUERY, HELLO, CLOSE, ACTIVATE):
        raise ValueError("Unknown control opcode")
    payload = bytes((PROFILE, opcode))
    if opcode == HELLO:
        if type(source) is not int or not 1 <= source <= 65535:
            raise ValueError("HELLO needs actual KNX tunnel individual address")
        payload += struct.pack("<H", source)
    elif source is not None:
        raise ValueError("Source is only valid in HELLO")
    return build_host_frame(5, sequence, payload)

def error_frame(sequence, code, certainty):
    if code not in range(1, 9) or certainty not in (0, 1):
        raise ValueError("Invalid ERROR")
    return build_host_frame(4, sequence, bytes((PROFILE, code, certainty, sequence)))

def split_frames(raw):
    if len(raw) > 60:
        raise ValueError("Operational reply exceeds STATUS plus one KVT frame")
    frames = []
    while raw:
        if len(raw) < 9:
            raise ValueError("Incomplete KVT")
        size = 9 + int.from_bytes(raw[5:7], "little")
        frame = raw[:size]
        parsed = parse_host_frame(frame)
        if len(parsed.payload) > 32:
            raise ValueError("Operational KVT payload exceeds32")
        frames.append(frame)
        raw = raw[size:]
    return frames

def decode_reply(raw, sequence):
    frames = split_frames(raw)
    if not 1 <= len(frames) <= 2:
        raise ValueError("Expected STATUS and at most one extra frame")
    status = parse_host_frame(frames[0])
    if status.message_type != 5 or status.sequence != (sequence & 255) or len(status.payload) != 10:
        raise ValueError("Missing/corrupt/correlated STATUS")
    version, opcode, flags, done, failed, config, faults = struct.unpack("<6BI", status.payload)
    if version != PROFILE or opcode != 0x81 or flags & ~3:
        raise ValueError("Unsupported STATUS")
    snapshot = StatusSnapshot(bool(flags & 1), done, failed, config, faults)
    if flags & 2 and (not snapshot.ready or config != 3):
        raise ValueError("ACTIVE without READY/config")
    extra = frames[1] if len(frames) == 2 else None
    if extra:
        f = parse_host_frame(extra)
        if f.message_type == 4:
            if len(f.payload) != 4 or f.payload[0] != PROFILE or f.payload[1] not in range(1, 9) or f.payload[2] > 1 or f.sequence != f.payload[3]:
                raise ValueError("Malformed ERROR")
            raise PeerError(*f.payload[1:])
        if f.message_type != 2:
            raise ValueError("Unexpected STM32 KVT direction")
    return ControlStatus(snapshot, bool(flags & 2)), extra
