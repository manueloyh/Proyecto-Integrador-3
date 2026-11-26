"""Check ESP32 USB identity, or STM32 diagnostic status with --peer.

Keep DALI source and drivers unplugged. INFO needs only ESP32 USB.
For --peer, follow docs/firmware/enlace-pa3.md for MCU power and wiring.
"""
import argparse
import binascii
import secrets
import time
import struct
from esp32_bridge_wire import Parser, encode


def peer_status(payload: bytes):
    if len(payload) != 32:
        raise ValueError("Unexpected STM32 status length")
    marker, *values = struct.unpack("<4s7I", payload)
    if marker != b"STM1" or values[0] != 8000000 or values[1] > 3 or values[2] > 1:
        raise ValueError("Unexpected STM32 status identity or fields")
    names = ("clock_hz", "ready_mask", "host_online", "rx_errors", "tx_errors", "rx_frames", "tx_frames")
    return dict(zip(names, values))


def probe(port: str, peer: bool = False):
    import serial
    # INFO or read-only peer status. Neither request opens a KNX session.
    connection = serial.Serial(port=None, baudrate=115200, timeout=0.1, write_timeout=1)
    connection.dtr = False
    connection.rts = False
    connection.port = port
    try:
        connection.open()
        time.sleep(2)  # Allow reset/boot messages on boards that reset when opening a port.
        boot_log = connection.read(min(connection.in_waiting, 1024))
        connection.reset_input_buffer()
        nonce = secrets.randbelow(0xffffffff) + 1
        operation = 2 if peer else 1
        connection.write(b"SB1 " + binascii.hexlify(encode(operation, 1, nonce)) + b"\n")
        connection.flush()
        parser = Parser()
        observed = []
        deadline = time.monotonic() + 3
        while time.monotonic() < deadline:
            line = connection.readline(200).strip()
            if not line.startswith(b"SB1 "):
                if line:
                    observed.append(line)
                    observed = observed[-5:]
                continue
            try:
                raw = binascii.unhexlify(line[4:])
            except (ValueError, binascii.Error):
                continue
            for operation, sequence, session, payload in parser.feed(raw):
                if sequence != 1 or session != nonce:
                    continue
                if operation == 0xe2 and len(payload) == 1:
                    reasons = {1: "invalid request", 2: "line busy", 3: "UART echo/TX error", 4: "STM32 timeout"}
                    raise RuntimeError("Bridge reports: " + reasons.get(payload[0], "unknown error"))
                if operation != (0x82 if peer else 0x81):
                    raise RuntimeError(f"Unexpected reply {operation:#x}: {payload.hex()}")
                if peer:
                    status = peer_status(payload)
                    print("STM32 OK: " + " ".join(f"{key}={value}" for key, value in status.items()))
                    print("Peer transport observed; KNX session remains closed in this stage.")
                    return
                info = payload.decode("ascii")
                if info != "SHB-ESP32/1;GPIO27;38400;8N1;OD":
                    raise RuntimeError(f"Unexpected firmware identity: {info}")
                print(f"USB OK: {info}")
                print("STM32/DALI exchange remains pending hardware and peer firmware validation.")
                return
        diagnostic = (boot_log + b"\n" + b"\n".join(observed)).decode("utf-8", "replace").strip()
        raise TimeoutError("No valid firmware reply. Check COM port and uploaded files.\n"
                           "ESP32 output:\n" + (diagnostic or "No text received."))
    finally:
        connection.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--peer", action="store_true", help="Read STM32 status through the wired peer")
    args = parser.parse_args()
    probe(args.port, args.peer)
