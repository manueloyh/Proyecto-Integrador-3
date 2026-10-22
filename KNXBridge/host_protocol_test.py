from dataclasses import dataclass


# ============================================================
# KVT Host Protocol v1
# ============================================================

SYNC1 = 0xA5
SYNC2 = 0x5A

PROTOCOL_VERSION = 0x01

TYPE_KNX_RX_IND = 0x01
TYPE_KNX_TX_REQ = 0x02
TYPE_KNX_TX_CON = 0x03
TYPE_ERROR      = 0x04
TYPE_STATUS     = 0x05


@dataclass
class HostFrame:
    version: int
    message_type: int
    sequence: int
    payload: bytes


# ============================================================
# CRC-16/CCITT-FALSE
#
# Polynomial = 0x1021
# Init       = 0xFFFF
# RefIn      = False
# RefOut     = False
# XorOut     = 0x0000
# ============================================================

def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF

    for byte in data:
        crc ^= byte << 8

        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF

    return crc


# ============================================================
# Construcción de trama Host
# ============================================================

def build_host_frame(
    message_type: int,
    sequence: int,
    payload: bytes,
) -> bytes:

    if not 0 <= message_type <= 0xFF:
        raise ValueError("message_type debe entrar en un byte")

    if not 0 <= sequence <= 0xFF:
        raise ValueError("sequence debe entrar en un byte")

    if len(payload) > 0xFFFF:
        raise ValueError("Payload demasiado grande")

    payload_length = len(payload)

    # Header protegido por CRC, sin SYNC
    body = bytes([
        PROTOCOL_VERSION,
        message_type,
        sequence,
    ])

    # LENGTH little-endian
    body += payload_length.to_bytes(2, byteorder="little")

    # Telegrama KNX u otro payload
    body += payload

    crc = crc16_ccitt_false(body)

    # CRC también little-endian sobre UART
    crc_bytes = crc.to_bytes(2, byteorder="little")

    return bytes([
        SYNC1,
        SYNC2,
    ]) + body + crc_bytes


# ============================================================
# Parsing de trama Host
# ============================================================

def parse_host_frame(raw: bytes) -> HostFrame:

    # 2 SYNC
    # 1 VERSION
    # 1 TYPE
    # 1 SEQ
    # 2 LENGTH
    # 0+ PAYLOAD
    # 2 CRC
    minimum_size = 9

    if len(raw) < minimum_size:
        raise ValueError("Trama Host demasiado corta")

    if raw[0] != SYNC1 or raw[1] != SYNC2:
        raise ValueError("SYNC inválido")

    version = raw[2]
    message_type = raw[3]
    sequence = raw[4]

    payload_length = int.from_bytes(
        raw[5:7],
        byteorder="little",
    )

    expected_size = (
        2      # SYNC
        + 1    # VERSION
        + 1    # TYPE
        + 1    # SEQ
        + 2    # LENGTH
        + payload_length
        + 2    # CRC
    )

    if len(raw) != expected_size:
        raise ValueError(
            f"Longitud incorrecta: "
            f"esperados {expected_size} bytes, "
            f"recibidos {len(raw)}"
        )

    payload_start = 7
    payload_end = payload_start + payload_length

    payload = raw[payload_start:payload_end]

    received_crc = int.from_bytes(
        raw[payload_end:payload_end + 2],
        byteorder="little",
    )

    # El CRC cubre:
    # VERSION | TYPE | SEQ | LENGTH | PAYLOAD
    crc_data = raw[2:payload_end]

    calculated_crc = crc16_ccitt_false(crc_data)

    if received_crc != calculated_crc:
        raise ValueError(
            f"CRC incorrecto: "
            f"recibido 0x{received_crc:04X}, "
            f"calculado 0x{calculated_crc:04X}"
        )

    return HostFrame(
        version=version,
        message_type=message_type,
        sequence=sequence,
        payload=payload,
    )


def hex_string(data: bytes) -> str:
    return " ".join(f"{byte:02X}" for byte in data)


# ============================================================
# Test con nuestro telegrama KNX real
# ============================================================

if __name__ == "__main__":

    knx_tp = bytes.fromhex(
        "BC 10 01 00 01 E1 00 81 33"
    )

    print("Telegrama KNX TP original:")
    print(hex_string(knx_tp))

    host_frame = build_host_frame(
        message_type=TYPE_KNX_RX_IND,
        sequence=0x2A,
        payload=knx_tp,
    )

    print("\nKVT Host Frame:")
    print(hex_string(host_frame))

    parsed = parse_host_frame(host_frame)

    print("\nFrame deserializado:")
    print(f"Version:  0x{parsed.version:02X}")
    print(f"Type:     0x{parsed.message_type:02X}")
    print(f"Sequence: 0x{parsed.sequence:02X}")
    print(f"Payload:  {hex_string(parsed.payload)}")

    print("\nComparacion:")
    print(f"Original: {hex_string(knx_tp)}")
    print(f"Recibido: {hex_string(parsed.payload)}")

    if parsed.payload == knx_tp:
        print("\nTEST OK: payload recuperado sin cambios.")
    else:
        print("\nTEST ERROR: payload diferente.")

    print("\n===================================")
    print("TEST 2: corrupcion intencional")
    print("===================================")

    corrupted = bytearray(host_frame)

    # Alteramos un bit dentro del payload KNX
    corrupted[12] ^= 0x01

    print("Frame original:")
    print(hex_string(host_frame))

    print("\nFrame corrupto:")
    print(hex_string(corrupted))

    try:
        parse_host_frame(bytes(corrupted))

        print("\nTEST ERROR: la corrupcion no fue detectada.")

    except ValueError as error:
        print(f"\nError detectado correctamente:")
        print(error)

        print("\nTEST OK: CRC detecto la corrupcion.")