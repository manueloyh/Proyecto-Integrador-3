import asyncio

from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType


def telegram_received_cb(telegram):
    print("\n========== TELEGRAMA KNX ==========")
    print(f"Origen:   {telegram.source_address}")
    print(f"Destino:  {telegram.destination_address}")
    print(f"Payload:  {telegram.payload}")
    print(f"Completo: {telegram}")
    print("===================================\n")


async def main():
    connection_config = ConnectionConfig(
        connection_type=ConnectionType.TUNNELING,
        gateway_ip="127.0.0.1",
        gateway_port=3671,
    )

    xknx = XKNX(
        connection_config=connection_config,
        telegram_received_cb=telegram_received_cb,
    )

    print("Conectando a KNX Virtual...")

    await xknx.start()

    print("Conectado.")
    print("Esperando telegramas KNX...")
    print("Presiona Ctrl+C para terminar.\n")

    try:
        await asyncio.Event().wait()
    finally:
        await xknx.stop()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nPrograma finalizado.")