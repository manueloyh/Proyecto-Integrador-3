import asyncio

from knx_tp import knx_tp_checksum, tp_to_cemi

from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType
from xknx.cemi.cemi_frame import CEMIFrame

from host_protocol import (
    TYPE_KNX_TX_REQ,
    build_host_frame,
    parse_host_frame,
    hex_string,
)


# ============================================================
# Construccion de telegrama TP DE PRUEBA
#
# Esto simula lo que mas adelante hara la STM32.
# Python no usara esta funcion en la arquitectura final.
# ============================================================

def build_test_tp_feedback(
    source: bytes,
    value: bool,
) -> bytes:

    if len(source) != 2:
        raise ValueError("Source debe tener 2 bytes")

    # Control Field
    control = 0xBC

    # Destination:
    # 0/0/3 = 0x0003
    destination = bytes([
        0x00,
        0x03,
    ])

    # E1:
    # Group Address
    # Hop Count = 6
    # Length = 1
    routing_length = 0xE1

    # GroupValueWrite:
    #
    # OFF -> 00 80
    # ON  -> 00 81
    apdu = bytes([
        0x00,
        0x81 if value else 0x80,
    ])

    frame_without_checksum = (
        bytes([control])
        + source
        + destination
        + bytes([routing_length])
        + apdu
    )

    checksum = knx_tp_checksum(
        frame_without_checksum
    )

    return (
        frame_without_checksum
        + bytes([checksum])
    )


# ============================================================
# Simular llegada de KNX_TX_REQ desde STM32
# ============================================================

async def send_simulated_tx_request(
    xknx: XKNX,
    value: bool,
    sequence: int,
):

    # --------------------------------------------------------
    # En esta prueba usamos la direccion que KNX Virtual
    # asigno a nuestra interfaz tunneling.
    #
    # Actualmente:
    # 1.0.255 = 10 FF
    # --------------------------------------------------------

    source = (
        xknx.current_address.to_knx()
    )

    print("\n========================================")
    print(
        f"SIMULANDO STM32 - "
        f"{'ON' if value else 'OFF'}"
    )
    print("========================================")

    # --------------------------------------------------------
    # 1. STM32 simulada construye telegrama KNX TP
    # --------------------------------------------------------

    tp_frame = build_test_tp_feedback(
        source=source,
        value=value,
    )

    print("\n1. Telegrama KNX TP generado")
    print("----------------------------------------")
    print(hex_string(tp_frame))

    # --------------------------------------------------------
    # 2. STM32 lo encapsula como KVT KNX_TX_REQ
    # --------------------------------------------------------

    host_frame = build_host_frame(
        message_type=TYPE_KNX_TX_REQ,
        sequence=sequence,
        payload=tp_frame,
    )

    print("\n2. KVT KNX_TX_REQ")
    print("----------------------------------------")
    print(hex_string(host_frame))

    # --------------------------------------------------------
    # 3. Python recibe y parsea KVT
    # --------------------------------------------------------

    parsed_host = parse_host_frame(
        host_frame
    )

    print("\n3. Python recupera Payload TP")
    print("----------------------------------------")
    print(
        hex_string(
            parsed_host.payload
        )
    )

    # --------------------------------------------------------
    # 4. Virtual Transceiver convierte TP -> cEMI
    # --------------------------------------------------------

    raw_cemi = tp_to_cemi(
        parsed_host.payload
    )

    print("\n4. cEMI L_Data.req")
    print("----------------------------------------")
    print(hex_string(raw_cemi))

    # --------------------------------------------------------
    # 5. Convertimos los bytes raw a objeto CEMIFrame
    #
    # Importante:
    # Esto NO interpreta la funcion KNX/DALI.
    # Solo permite que XKNX transporte nuestro cEMI.
    # --------------------------------------------------------

    cemi_frame = CEMIFrame.from_knx(
        raw_cemi
    )

    print("\n5. Enviando hacia KNX Virtual...")
    print("----------------------------------------")

    await xknx.knxip_interface.send_cemi(
        cemi_frame
    )

    print("cEMI enviado.")


# ============================================================
# MAIN
# ============================================================

async def main():

    connection_config = ConnectionConfig(
        connection_type=ConnectionType.TUNNELING,
        gateway_ip="127.0.0.1",
        gateway_port=3671,
    )

    xknx = XKNX(
        connection_config=connection_config,
    )

    print("========================================")
    print("SmartHome Bridge - KNX TX RAW Test")
    print("========================================")

    print("Conectando a KNX Virtual...")

    await xknx.start()

    print("Conectado.")

    print(
        f"Direccion KNX actual: "
        f"{xknx.current_address}"
    )

    # --------------------------------------------------------
    # Feedback ON
    # --------------------------------------------------------

    await send_simulated_tx_request(
        xknx=xknx,
        value=True,
        sequence=0x00,
    )

    await asyncio.sleep(3)

    # --------------------------------------------------------
    # Feedback OFF
    # --------------------------------------------------------

    await send_simulated_tx_request(
        xknx=xknx,
        value=False,
        sequence=0x01,
    )

    await asyncio.sleep(3)

    await xknx.stop()

    print("\nPrueba finalizada.")


if __name__ == "__main__":
    asyncio.run(main())