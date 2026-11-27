"""Run the real KNX Virtual -> KVT -> ESP32 -> STM32 gateway. No GA mapping here."""
import argparse
import asyncio
import logging
import json
from pathlib import Path
import sys
import time
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "KNXBridge"))
from serial_gateway import SerialGateway
from esp32_transport import SerialTransport

async def run(port, seconds, trace_file=None):
    transport = SerialTransport(port)
    trace = Path(trace_file).open("w", encoding="utf-8") if trace_file else None
    def observe(direction, raw):
        print(json.dumps({"monotonic":time.monotonic(), "direction":direction, "kvt_hex":raw.hex()}), file=trace, flush=True)
    gateway = SerialGateway(transport, trace=observe if trace else None)
    try:
        await transport.open()
        await gateway.start()
        print(f"READY: epoch={gateway.epoch} tunnel={gateway.transceiver.client.current_address} "
              f"init={gateway.last_status.snapshot.init_done_mask} failed={gateway.last_status.snapshot.init_failed_mask}", flush=True)
        started = time.monotonic()
        while seconds is None or time.monotonic()-started < seconds:
            await gateway.step()
            await asyncio.sleep(.01)
    finally:
        await gateway.stop()
        await transport.close()
        if trace:
            trace.close()
        print(f"CLOSED: exchanges={gateway.exchanges} RX={gateway.transceiver.rx} TX={gateway.transceiver.tx}", flush=True)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--seconds", type=float, help="Optional bounded observation interval")
    parser.add_argument("--trace-file", help="Optional opaque KVT JSONL capture for bench diagnosis")
    args = parser.parse_args()
    if args.seconds is not None and args.seconds <= 0:
        parser.error("--seconds must be positive")
    logging.basicConfig(level=logging.INFO)
    try:
        asyncio.run(run(args.port, args.seconds, args.trace_file))
    except KeyboardInterrupt:
        pass
