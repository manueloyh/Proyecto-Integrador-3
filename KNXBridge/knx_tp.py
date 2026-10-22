"""Conversión estructural entre cEMI y KNX TP lógico estándar.

Funciones puras, sin XKNX, IO ni interpretación de GA/DPT/APCI. La APDU
se conserva opaca. TP incluye el check byte; cEMI no lo incluye.

Alcance: RX L_Data.ind sin Additional Information y TX L_Data.req.
Se rechazan explícitamente tramas extendidas y formatos no representables
en TP estándar. Las comprobaciones son estructurales, no una validación
semántica completa de KNX ni una simulación del medio eléctrico TP1.

ValueError indica una trama mal formada; NotImplementedError indica un
servicio o formato fuera del alcance. Los flags de control representables
se conservan, sin asignarles una función de aplicación.
"""


def knx_tp_checksum(data: bytes) -> int:
    """Calcular el complemento del XOR de los bytes anteriores al check."""
    checksum = 0xFF
    for byte in data:
        checksum ^= byte
    return checksum


def _require_standard_frame(ctrl1: int) -> None:
    if not ctrl1 & 0x80:
        raise NotImplementedError("KNX TP extendido no soportado")


def validate_tp_frame(raw_tp: bytes) -> None:
    """Validar formato estándar, longitud exacta y check byte TP.

    La longitud NPDU ocupa cuatro bits e indica bytes de APDU menos uno:
    TP tiene 6 bytes de cabecera + (length + 1) bytes + 1 check byte.
    Se admite APDU de un byte para transporte; no se interpreta su TPCI.
    """
    if len(raw_tp) < 8:
        raise ValueError("Telegrama KNX TP demasiado corto")
    _require_standard_frame(raw_tp[0])

    expected_size = 8 + (raw_tp[5] & 0x0F)
    if len(raw_tp) != expected_size:
        raise ValueError(
            f"Longitud TP incorrecta: esperados {expected_size}, "
            f"recibidos {len(raw_tp)}"
        )

    calculated = knx_tp_checksum(raw_tp[:-1])
    if raw_tp[-1] != calculated:
        raise ValueError(
            f"KNX TP checksum incorrecto: recibido 0x{raw_tp[-1]:02X}, "
            f"calculado 0x{calculated:02X}"
        )


def cemi_to_tp(raw_cemi: bytes) -> bytes:
    """Convertir un L_Data.ind estándar completo en TP con check byte."""
    if len(raw_cemi) < 10:
        raise ValueError("cEMI demasiado corto")
    if raw_cemi[0] != 0x29:
        raise NotImplementedError(
            f"Message Code cEMI no soportado: 0x{raw_cemi[0]:02X}"
        )
    if raw_cemi[1] != 0:
        raise NotImplementedError("Additional Information no soportada")

    ctrl1, ctrl2 = raw_cemi[2:4]
    _require_standard_frame(ctrl1)
    # El nibble bajo de ctrl2 no tiene representación en este TP estándar.
    # Rechazarlo evita perder información silenciosamente al enmascarar.
    if ctrl2 & 0x0F:
        raise NotImplementedError("Formato cEMI ctrl2 no soportado")
    data_length = raw_cemi[8]
    if data_length > 0x0F:
        raise ValueError("Longitud cEMI fuera del rango TP estándar")
    expected_size = 10 + data_length
    if len(raw_cemi) != expected_size:
        raise ValueError(
            f"Longitud cEMI incorrecta: esperados {expected_size}, "
            f"recibidos {len(raw_cemi)}"
        )

    body = (
        bytes([ctrl1])
        + raw_cemi[4:8]
        + bytes([(ctrl2 & 0xF0) | data_length])
        + raw_cemi[9:]
    )
    return body + bytes([knx_tp_checksum(body)])


def tp_to_cemi(raw_tp: bytes) -> bytes:
    """Convertir TP válido en L_Data.req, sin Additional Information.

    No reescribe origen ni destino. La elección de la dirección de la
    interfaz pertenece al emisor, no al conversor.
    """
    validate_tp_frame(raw_tp)
    routing_length = raw_tp[5]
    return (
        bytes([0x11, 0x00, raw_tp[0], routing_length & 0xF0])
        + raw_tp[1:5]
        + bytes([routing_length & 0x0F])
        + raw_tp[6:-1]
    )
