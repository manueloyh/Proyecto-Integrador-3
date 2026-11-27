"""One outstanding USB/SB request. No retries or application interpretation."""
import asyncio
import binascii
import time
from esp32_bridge_wire import Parser, encode

class SerialTransport:
    def __init__(self, port):
        import serial
        self.serial = serial.Serial(port=None, baudrate=115200, timeout=.02, write_timeout=.2)
        self.serial.dtr = False
        self.serial.rts = False
        self.serial.port = port
        self.lock = asyncio.Lock()

    async def open(self):
        self.serial.open()
        await asyncio.sleep(2)
        self.serial.reset_input_buffer()

    def _exchange(self, operation, sequence, session, payload):
        request = b"SB1 " + binascii.hexlify(encode(operation, sequence, session, payload)) + b"\n"
        if self.serial.write(request) != len(request):
            raise ConnectionError("Short USB write; delivery uncertain")
        self.serial.flush()
        deadline = time.monotonic() + .6
        parser = Parser()
        while time.monotonic() < deadline:
            line = self.serial.readline(200).strip()
            if not line.startswith(b"SB1 "):
                continue
            try:
                decoded = binascii.unhexlify(line[4:])
            except (ValueError, binascii.Error):
                continue
            for frame in parser.feed(decoded):
                if frame[1:3] == (sequence, session):
                    return frame
        raise TimeoutError("USB/STM32 reply timeout; no automatic replay")

    async def exchange(self, operation, sequence, session, payload):
        async with self.lock:
            task = asyncio.create_task(asyncio.to_thread(self._exchange, operation, sequence, session, payload))
            try:
                return await asyncio.shield(task)
            except asyncio.CancelledError:
                # A serial operation in a worker cannot be cancelled halfway.
                # Settle its bounded result before closing/reusing the port.
                try:
                    await task
                except Exception:
                    pass
                raise

    async def close(self):
        async with self.lock:
            self.serial.close()
