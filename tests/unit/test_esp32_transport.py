import asyncio
import binascii
from pathlib import Path
import sys
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[2]/ "Software/python"))
from esp32_transport import SerialTransport
from esp32_bridge_wire import encode

class FakeSerial:
    def __init__(self, **kwargs):
        self.lines = []
        self.writes = []
        self.closed = False
        self.short = False
    def write(self, data):
        self.writes.append(data)
        return len(data)-int(self.short)
    def flush(self): pass
    def readline(self, size): return self.lines.pop(0)
    def close(self): self.closed = True

class USBTransportTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.serial = FakeSerial()
        with patch.dict(sys.modules, {"serial": SimpleNamespace(Serial=lambda **kwargs: self.serial)}):
            self.transport = SerialTransport("COM-test")
    async def test_full_payload_correlation_and_single_write(self):
        stale = encode(0x83, 9, 6, b"old")
        current = encode(0x83, 10, 7, bytes(range(60)))
        self.serial.lines = [b"boot\n", b"SB1 "+binascii.hexlify(stale)+b"\n", b"SB1 "+binascii.hexlify(current)+b"\n"]
        result = await self.transport.exchange(3, 10, 7, b"request")
        self.assertEqual(result, (0x83,10,7,bytes(range(60))))
        self.assertEqual(len(self.serial.writes), 1)
    async def test_short_write_is_uncertain_and_not_retried(self):
        self.serial.short = True
        with self.assertRaises(ConnectionError):
            await self.transport.exchange(3, 1, 2, b"")
        self.assertEqual(len(self.serial.writes), 1)
    async def test_cancel_waits_for_inflight_thread_before_port_close(self):
        started, release = threading.Event(), threading.Event()
        def exchange(*args):
            started.set()
            release.wait(1)
            return 0x83,1,2,b""
        self.transport._exchange = exchange
        request = asyncio.create_task(self.transport.exchange(3,1,2,b""))
        self.assertTrue(await asyncio.to_thread(started.wait,.5))
        request.cancel()
        await asyncio.sleep(.01)
        self.assertFalse(request.done())
        release.set()
        with self.assertRaises(asyncio.CancelledError): await request
        await self.transport.close()
        self.assertTrue(self.serial.closed)
