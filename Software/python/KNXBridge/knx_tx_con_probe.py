import asyncio

from knx_tp import knx_tp_checksum, tp_to_cemi

from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType
from xknx.cemi.cemi_frame import CEMIFrame
from xknx.cemi.cemi_handler import CEMIHandler
from xknx.cemi.const import CEMIFlags

from host_protocol import (
    TYPE_KNX_TX_REQ,
    TYPE_KNX_TX_CON,
    build_host_frame,
    parse_host_frame,
    hex_string,
)


# ============================================================
# Cola donde guardaremos L_Data.con
# ============================================================

confirmation_queue = asyncio.Queue()


# ============================================================
# Interceptar cEMI RAW recibido por XKNX
# ============================================================

_original_handle_raw_cemi = CEMIHandler.handle_raw_cemi


def handle_raw_cemi_probe(self, raw_cemi: bytes):

    print("\n[cEMI recibido por Python]")
    print(hex_string(raw_cemi))

    # 0x2E = L_Data.con
    if len(raw_cemi) > 0 and raw_cemi[0] == 0x2E:

        print(">>> Detectado L_Data.con")

        confirmation_queue.put_nowait(
            raw_cemi
        )

    # XKNX sigue procesando normalmente
    _original_handle_raw_cemi(
        self,
        raw_cemi,
    )


CEMIHandler.handle_raw_cemi = (
    handle_raw_cemi_probe
)


# ============================================================
# Simula el telegrama generado por STM32
# Feedback ON sobre 0/0/3
# ============================================================

def build_test_tp_feedback(
    source: bytes,
) -> bytes:

    frame_without_checksum = (
        bytes([0xBC])               # Control
        + source                    # Source
        + bytes([0x00, 0x03])       # GA 0/0/3
        + bytes([0xE1])             # Group + HC=6 + len=1
        + bytes([0x00, 0x81])       # GroupValueWrite(1)
    )

    checksum = knx_tp_checksum(
        frame_without_checksum
    )

    return (
        frame_without_checksum
        + bytes([checksum])
    )


# ============================================================
# Main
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
    print("SmartHome Bridge - L_Data.con Probe")
    print("========================================")

    print("Conectando a KNX Virtual...")

    await xknx.start()

    try:

        print("Conectado.")
        print(
            f"Direccion KNX: {xknx.current_address}"
        )

        source = xknx.current_address.to_knx()

        # --------------------------------------------------------
        # STM32 simulada genera TP
        # --------------------------------------------------------

        tp_frame = build_test_tp_feedback(
            source
        )

        print("\n1. KNX TP:")
        print(hex_string(tp_frame))

        # --------------------------------------------------------
        # Lo metemos en KVT TX_REQ
        # --------------------------------------------------------

        tx_req = build_host_frame(
            message_type=TYPE_KNX_TX_REQ,
            sequence=0x2A,
            payload=tp_frame,
        )

        print("\n2. KVT TX_REQ:")
        print(hex_string(tx_req))

        parsed = parse_host_frame(
            tx_req
        )

        # --------------------------------------------------------
        # Python TP -> cEMI
        # --------------------------------------------------------

        raw_cemi = tp_to_cemi(
            parsed.payload
        )

        print("\n3. cEMI L_Data.req:")
        print(hex_string(raw_cemi))

        cemi_frame = CEMIFrame.from_knx(
            raw_cemi
        )

        # --------------------------------------------------------
        # Transmisión
        # --------------------------------------------------------

        print("\n4. Enviando...")

        await xknx.knxip_interface.send_cemi(
            cemi_frame
        )

        print("L_Data.req enviado.")

        # --------------------------------------------------------
        # Esperar confirmación
        # --------------------------------------------------------

        print("\n5. Esperando L_Data.con...")

        try:

            confirmation = await asyncio.wait_for(
                confirmation_queue.get(),
                timeout=3.0,
            )

            print("\nCONFIRMACION RECIBIDA:")
            print(hex_string(confirmation))

            # ----------------------------------------------------
            # Interpretar L_Data.con
            # ----------------------------------------------------

            cemi_confirmation = CEMIFrame.from_knx(
                confirmation
            )

            confirm_error = bool(
                cemi_confirmation.data.flags
                & CEMIFlags.CONFIRM_ERROR
            )

            if confirm_error:

                tx_status = 0x01

                print(
                    "\nEstado KNX: CONFIRM ERROR"
                )

            else:

                tx_status = 0x00

                print(
                    "\nEstado KNX: TX OK"
                )

            # ----------------------------------------------------
            # Construir KVT TX_CON
            #
            # Mismo SEQ que el TX_REQ: 0x2A
            # ----------------------------------------------------

            tx_con = build_host_frame(
                message_type=TYPE_KNX_TX_CON,
                sequence=0x2A,
                payload=bytes([
                    tx_status
                ]),
            )

            print("\n6. KVT TX_CON:")
            print(hex_string(tx_con))

            # ----------------------------------------------------
            # Simular recepción STM32
            # ----------------------------------------------------

            parsed_con = parse_host_frame(
                tx_con
            )

            print(
                "\n7. STM32 simulada recibe:"
            )

            print(
                f"TYPE:   "
                f"0x{parsed_con.message_type:02X}"
            )

            print(
                f"SEQ:    "
                f"0x{parsed_con.sequence:02X}"
            )

            print(
                f"STATUS: "
                f"0x{parsed_con.payload[0]:02X}"
            )

            if parsed_con.payload[0] == 0x00:

                print(
                    "RESULTADO: TX_CONFIRM OK"
                )

            else:

                print(
                    "RESULTADO: TX_CONFIRM ERROR"
                )

        except asyncio.TimeoutError:

            print(
                "\nERROR: no llego L_Data.con "
                "en 3 segundos."
            )

    finally:

        # Esto garantiza que XKNX se cierre incluso
        # si ocurre una excepción.
        await xknx.stop()

    print("\nPrueba finalizada.")


if __name__ == "__main__":
    asyncio.run(main())