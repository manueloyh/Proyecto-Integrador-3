import asyncio

from knx_tp import cemi_to_tp

from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType
from xknx.cemi.cemi_handler import CEMIHandler


# ---------------------------------------------------------
# Interceptamos el cEMI ANTES de que XKNX lo interprete.
# Esto es solo para nuestra etapa de desarrollo/análisis.
# ---------------------------------------------------------

_original_handle_raw_cemi = CEMIHandler.handle_raw_cemi


def handle_raw_cemi_debug(self, raw_cemi: bytes):
    print("\n========== cEMI RAW ==========")
    print(" ".join(f"{byte:02X}" for byte in raw_cemi))

    try:
        tp = cemi_to_tp(raw_cemi)
        print("\n======= KNX TP TELEGRAM ======")
        print(" ".join(f"{byte:02X}" for byte in tp))
        print("==============================\n")
    except (ValueError, NotImplementedError) as error:
        print(f"cEMI no convertido a TP: {error}")
    finally:
        # El observador no debe impedir el procesamiento normal de XKNX.
        _original_handle_raw_cemi(self, raw_cemi)


CEMIHandler.handle_raw_cemi = handle_raw_cemi_debug

# ---------------------------------------------------------
# Callback de alto nivel
# ---------------------------------------------------------

def telegram_received_cb(telegram):
    print("\n======= XKNX TELEGRAM ========")
    print(f"Origen:   {telegram.source_address}")
    print(f"Destino:  {telegram.destination_address}")
    print(f"Payload:  {telegram.payload}")
    print("==============================\n")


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