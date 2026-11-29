"""Ensayo manual RX con el adaptador; requiere KNX Virtual y ETS cerrado.

La recepción STM32 se simula parseando el frame KVT, sin UART ni DALI.
No instala interceptores al importar este archivo.
"""

import asyncio
import logging

from host_protocol import hex_string, parse_host_frame
from knx_transceiver import KnxTransceiver


async def simulated_host(raw: bytes) -> None:
    frame = parse_host_frame(raw)
    print(f"KVT: {hex_string(raw)}")
    print(f"STM32 simulada: TYPE={frame.message_type:02X} "
          f"SEQ={frame.sequence:02X} TP={hex_string(frame.payload)}")


async def main() -> None:
    transceiver = KnxTransceiver(simulated_host)
    try:
        await transceiver.start()
        print(f"Conectado. Dirección KNX: {transceiver.client.current_address}")
        print("Esperando D4 CH4 (0/0/2); Ctrl+C para cerrar.")
        await asyncio.Event().wait()
    finally:
        await transceiver.stop()
        print(f"RX: {transceiver.rx}")


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("Programa finalizado.")
