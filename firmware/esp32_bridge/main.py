"""MicroPython ESP32 USB endpoint and single-wire transport prototype.

INFO is local to USB and initializes no peer GPIO. PA3/STM32 and its READY
contract require a subsequent increment and bench validation before wiring.
"""
import binascii
from esp32_bridge_wire import Parser, encode

IDENTITY = b"SHB-ESP32/1;GPIO27;38400;8N1;OD"


def info_reply(frame):
    operation, sequence, session, payload = frame
    if operation == 1 and not payload:
        return encode(0x81, sequence, session, IDENTITY)
    return None


class Bridge:
    def __init__(self):
        self.uart = None
        self.pin = None

    def exchange(self, frame):
        import machine
        import time
        operation, sequence, session, payload = frame
        def error(code):
            return encode(0xe2, sequence, session, bytes([code]))
        if operation not in (2, 3) or not session:
            return error(1)
        if self.uart is None:
            # Pin mode setup selects ordinary GPIO output in ESP-IDF. Do it
            # first; UART must own the output matrix route after initialization.
            self.pin = machine.Pin(27, machine.Pin.OPEN_DRAIN, pull=machine.Pin.PULL_UP, value=1)
            self.uart = machine.UART(2, baudrate=38400, tx=27, rx=27,
                                     rxbuf=512, txbuf=256, timeout=0, timeout_char=0)
        start = time.ticks_ms()
        high_since = start
        while time.ticks_diff(time.ticks_ms(), start) < 20:
            if not self.pin.value():
                high_since = time.ticks_ms()
            elif time.ticks_diff(time.ticks_ms(), high_since) >= 2:
                break
            time.sleep_ms(1)
        else:
            return error(2)
        self.uart.read()  # Discard stale bytes before admitting this request.
        request = encode(operation, sequence, session, payload)
        if self.uart.write(request) != len(request):
            return error(3)
        start = time.ticks_ms()
        while not self.uart.txdone():
            if time.ticks_diff(time.ticks_ms(), start) >= 100:
                return error(3)
            time.sleep_ms(1)
        # A future peer must delay its reply >=10 ms, reserving this echo interval.
        echo = bytearray()
        start = time.ticks_ms()
        while len(echo) < len(request) and time.ticks_diff(time.ticks_ms(), start) < 5:
            data = self.uart.read(len(request) - len(echo))
            if data:
                echo.extend(data)
            else:
                time.sleep_ms(1)
        if bytes(echo) != request:
            return error(3)
        parser = Parser()
        start = time.ticks_ms()
        while time.ticks_diff(time.ticks_ms(), start) < 250:
            data = self.uart.read(79)
            if data:
                for response in parser.feed(data):
                    op, seq, nonce, answer = response
                    if op == (operation | 0x80) and seq == sequence and nonce == session:
                        return encode(op, seq, nonce, answer)
            time.sleep_ms(1)
        return error(4)


def main():
    import select
    import sys
    import time
    poll = select.poll()
    poll.register(sys.stdin, select.POLLIN)
    bridge = Bridge()
    line = b""
    started = time.ticks_ms()
    while True:
        if line and time.ticks_diff(time.ticks_ms(), started) >= 200:
            line = b""
        if not poll.poll(5):
            continue
        char = sys.stdin.read(1)
        if not char:
            continue
        if char in ("\n", "\r"):
            try:
                if line.startswith(b"SB1 "):
                    frames = Parser().feed(binascii.unhexlify(line[4:]))
                    if len(frames) == 1:
                        response = info_reply(frames[0])
                        if response is None:
                            response = bridge.exchange(frames[0])
                        sys.stdout.write("SB1 " + binascii.hexlify(response).decode() + "\n")
            except (ValueError, TypeError):
                pass  # Malformed USB input never becomes peer traffic.
            line = b""
        elif len(line) < 162:
            if not line:
                started = time.ticks_ms()
            line += char.encode()
        else:
            line = b""


if __name__ == "__main__":
    main()
