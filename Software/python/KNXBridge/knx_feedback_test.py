import asyncio

from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType
from xknx.tools import group_value_write


def telegram_cb(telegram):
    print(
        f"{telegram.direction.value:8} "
        f"{telegram.source_address} -> "
        f"{telegram.destination_address} | "
        f"{telegram.payload}"
    )


async def main():
    connection_config = ConnectionConfig(
        connection_type=ConnectionType.TUNNELING,
        gateway_ip="127.0.0.1",
        gateway_port=3671,
    )

    xknx = XKNX(
        connection_config=connection_config,
    )

    # Queremos ver también los telegramas salientes
    xknx.telegram_queue.register_telegram_received_cb(
        telegram_cb,
        match_for_outgoing=True,
    )

    print("Conectando a KNX Virtual...")

    await xknx.start()

    print("Conectado.")
    print(f"Direccion KNX usada por XKNX: {xknx.current_address}")

    print("\nEnviando feedback ON a 0/0/3...")
    group_value_write(
        xknx,
        "0/0/3",
        True,
    )

    await asyncio.sleep(3)

    print("\nEnviando feedback OFF a 0/0/3...")
    group_value_write(
        xknx,
        "0/0/3",
        False,
    )

    await asyncio.sleep(3)

    await xknx.stop()

    print("\nPrueba finalizada.")


if __name__ == "__main__":
    asyncio.run(main())