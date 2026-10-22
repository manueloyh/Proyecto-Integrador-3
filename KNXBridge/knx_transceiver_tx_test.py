"""Ensayo manual TX del adaptador con el vector histórico de STM32 simulada.

Requiere KNX Virtual con IA 1.0.255, ETS cerrado y D4 CH4 configurado.
Envía feedback ON a 0/0/3. No instala parches globales al importar.
No prueba UART ni estado/actuación DALI.
"""

import asyncio
import logging

from host_protocol import hex_string, parse_host_frame
from knx_transceiver import KnxTransceiver


async def simulated_host(raw: bytes) -> None:
    frame = parse_host_frame(raw)
    print(f"KVT: {hex_string(raw)}")
    print(f"STM32 simulada: TYPE={frame.message_type:02X} "
          f"SEQ={frame.sequence:02X} PAYLOAD={hex_string(frame.payload)}")


async def main() -> None:
    transceiver = KnxTransceiver(simulated_host)
    try:
        await transceiver.start()
        if transceiver.client.current_address.to_knx() != bytes.fromhex("10 FF"):
            raise RuntimeError("El vector histórico requiere IA del túnel 1.0.255")
        # Petición histórica literal: construcción funcional atribuida al
        # firmware simulado, fuera del transceiver productivo.
        raw = bytes.fromhex("A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B")
        print(f"STM32 simulada emite: {hex_string(raw)}")
        result = parse_host_frame(await transceiver.handle_host_frame(raw))
        print(f"Resultado de enlace local: {result.payload[0]:02X} "
              "(00=confirmación positiva, 01=negativa, 02=timeout)")
    finally:
        await transceiver.stop()
        print(f"RX: {transceiver.rx}; TX: {transceiver.tx}")


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("Programa finalizado.")
