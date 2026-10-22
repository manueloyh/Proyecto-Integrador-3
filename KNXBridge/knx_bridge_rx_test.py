import asyncio

from knx_tp import cemi_to_tp

from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType
from xknx.cemi.cemi_handler import CEMIHandler

from host_protocol import (
    TYPE_KNX_RX_IND,
    build_host_frame,
    parse_host_frame,
    hex_string,
)


# ============================================================
# Numero de secuencia Host
# ============================================================

sequence = 0


def next_sequence() -> int:
    global sequence

    current = sequence
    sequence = (sequence + 1) & 0xFF

    return current


# ============================================================
# Interceptacion cEMI de XKNX
# ============================================================

_original_handle_raw_cemi = CEMIHandler.handle_raw_cemi


def handle_raw_cemi_bridge(self, raw_cemi: bytes):

    try:
        # 1. cEMI recibido
        print("\n========================================")
        print("1. cEMI recibido")
        print("========================================")
        print(hex_string(raw_cemi))

        # 2. Reconstruccion de telegrama TP
        tp_frame = cemi_to_tp(raw_cemi)

        print("\n2. Telegrama KNX TP")
        print("----------------------------------------")
        print(hex_string(tp_frame))

        # 3. Encapsulacion en protocolo Host
        seq = next_sequence()

        host_frame = build_host_frame(
            message_type=TYPE_KNX_RX_IND,
            sequence=seq,
            payload=tp_frame,
        )

        print("\n3. KVT Host Frame")
        print("----------------------------------------")
        print(hex_string(host_frame))

        # 4. Simulamos al receptor
        parsed = parse_host_frame(host_frame)

        print("\n4. Simulacion receptor STM32")
        print("----------------------------------------")
        print(f"TYPE:    0x{parsed.message_type:02X}")
        print(f"SEQ:     0x{parsed.sequence:02X}")
        print(f"LENGTH:  {len(parsed.payload)}")
        print(f"PAYLOAD: {hex_string(parsed.payload)}")

        if parsed.payload != tp_frame:
            raise RuntimeError(
                "El payload recibido no coincide con el TP original"
            )

        print("\nHOST FRAME: OK")
        print("========================================\n")

    except Exception as error:
        print("\nERROR EN VIRTUAL TRANSCEIVER:")
        print(error)

    # Permitimos que XKNX siga procesando el mismo cEMI
    _original_handle_raw_cemi(self, raw_cemi)


CEMIHandler.handle_raw_cemi = handle_raw_cemi_bridge


# ============================================================
# Telegrama XKNX de alto nivel
# Solo se muestra como referencia durante desarrollo.
# ============================================================

def telegram_received_cb(telegram):
    print("XKNX interpreta:")
    print(f"Origen:  {telegram.source_address}")
    print(f"Destino: {telegram.destination_address}")
    print(f"Payload: {telegram.payload}")
    print()


# ============================================================
# Conexion KNX Virtual
# ============================================================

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

    print("========================================")
    print("SmartHome Bridge - KNX RX Test")
    print("========================================")
    print("Conectando a KNX Virtual...")

    await xknx.start()

    print("Conectado.")
    print("Esperando telegramas KNX...")
    print("Ctrl+C para terminar.\n")

    try:
        await asyncio.Event().wait()

    finally:
        await xknx.stop()


if __name__ == "__main__":
    try:
        asyncio.run(main())

    except KeyboardInterrupt:
        print("\nPrograma finalizado.")