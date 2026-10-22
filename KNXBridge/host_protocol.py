from dataclasses import dataclass
import math
import time
from collections.abc import Callable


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

    body = bytes([
        PROTOCOL_VERSION,
        message_type,
        sequence,
    ])

    body += payload_length.to_bytes(2, byteorder="little")
    body += payload

    crc = crc16_ccitt_false(body)

    return (
        bytes([SYNC1, SYNC2])
        + body
        + crc.to_bytes(2, byteorder="little")
    )


def parse_host_frame(raw: bytes) -> HostFrame:
    minimum_size = 9

    if len(raw) < minimum_size:
        raise ValueError("Trama Host demasiado corta")

    if raw[0] != SYNC1 or raw[1] != SYNC2:
        raise ValueError("SYNC invalido")

    version = raw[2]

    if version != PROTOCOL_VERSION:
        raise ValueError(
            f"Version no soportada: 0x{version:02X}"
        )

    message_type = raw[3]
    sequence = raw[4]

    payload_length = int.from_bytes(
        raw[5:7],
        byteorder="little",
    )

    expected_size = 9 + payload_length

    if len(raw) != expected_size:
        raise ValueError(
            f"Longitud incorrecta: esperados {expected_size}, "
            f"recibidos {len(raw)}"
        )

    payload_start = 7
    payload_end = payload_start + payload_length

    payload = raw[payload_start:payload_end]

    received_crc = int.from_bytes(
        raw[payload_end:payload_end + 2],
        byteorder="little",
    )

    calculated_crc = crc16_ccitt_false(
        raw[2:payload_end]
    )

    if received_crc != calculated_crc:
        raise ValueError(
            f"CRC incorrecto: recibido 0x{received_crc:04X}, "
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


@dataclass
class StreamCounters:
    frames: int = 0
    discarded_bytes: int = 0
    version_errors: int = 0
    length_errors: int = 0
    crc_errors: int = 0
    timeouts: int = 0
    peak_buffer_size: int = 0


class HostStreamParser:
    """Extraer frames KVT v1 completos de un stream fragmentado de bytes.

    Sin IO ni asyncio. feed() devuelve una lista de frames binarios que
    pasaron parse_host_frame(), preparados para handle_host_frame(). TYPE y
    payload siguen opacos: el destinatario valida sentido/tipo y contenido TP.

    max_payload_length y frame_timeout son obligatorios: no se ha acordado
    un tamaño operativo ni un timing UART. max_buffer_size incluye cabecera
    y CRC; por defecto es max_payload_length + 9 y debe admitir ese tamaño.
    Incluso una llamada feed() grande se consume en porciones acotadas.
    El límite corresponde al buffer retenido, no a los datos del llamador ni
    a la lista de resultados. Usar lecturas acotadas si también se necesita
    limitar el volumen de resultados de una llamada.

    El plazo se mide desde que se observa un candidato incompleto y no se
    renueva con cada fragmento. No hay temporizador de fondo: llamar poll()
    periódicamente incluso sin tráfico. feed() también verifica el plazo
    antes de incorporar datos nuevos. clock debe ser monotónico (segundos).

    Ante cabecera/CRC inválidos o timeout se descarta un byte y se busca
    nuevamente SYNC, conservando candidatos solapados. Un frame válido se
    consume entero, aunque contenga SYNC u otros frames en su payload.
    No garantiza recuperación inequívoca ante cualquier corrupción: una
    secuencia con cabecera y CRC válidos es indistinguible de un frame real.
    """

    def __init__(
        self,
        *,
        max_payload_length: int,
        frame_timeout: float,
        max_buffer_size: int | None = None,
        clock: Callable[[], float] = time.monotonic,
    ):
        if (
            not isinstance(max_payload_length, int)
            or isinstance(max_payload_length, bool)
            or not 0 <= max_payload_length <= 0xFFFF
        ):
            raise ValueError("max_payload_length debe ser uint16")
        if not math.isfinite(frame_timeout) or frame_timeout <= 0:
            raise ValueError("frame_timeout debe ser positivo y finito")
        if max_buffer_size is None:
            max_buffer_size = max_payload_length + 9
        if (
            not isinstance(max_buffer_size, int)
            or isinstance(max_buffer_size, bool)
            or max_buffer_size < max_payload_length + 9
        ):
            raise ValueError("max_buffer_size debe admitir el frame máximo configurado")
        self._max_payload_length = max_payload_length
        self._max_buffer_size = max_buffer_size
        self._frame_timeout = frame_timeout
        self._clock = clock
        self._buffer = bytearray()
        self._pending_since = None
        self.stats = StreamCounters()

    @property
    def buffered_bytes(self) -> int:
        return len(self._buffer)

    def feed(self, data: bytes) -> list[bytes]:
        """Consumir bytes; cero, uno o varios frames válidos por llamada.

        También acepta bytearray/memoryview contiguos. No retiene vistas del
        input mutable. Una lectura UART/fragmento no implica límite de frame.
        """
        view = memoryview(data).cast("B")
        now = self._clock()
        output = []
        self._drain(now, output)
        offset = 0
        while offset < len(view):
            room = self._max_buffer_size - len(self._buffer)
            # _drain resuelve cualquier candidato completo; la capacidad
            # admite el mayor frame, por lo que siempre debe quedar espacio.
            if room <= 0:
                raise RuntimeError("Buffer KVT sin progreso")
            count = min(room, len(view) - offset)
            self._buffer.extend(view[offset:offset + count])
            offset += count
            self.stats.peak_buffer_size = max(
                self.stats.peak_buffer_size, len(self._buffer),
            )
            self._drain(now, output)
        return output

    def poll(self) -> list[bytes]:
        """Evaluar expiración sin nuevos bytes; puede rescatar frames retenidos."""
        return self.feed(b"")

    def reset(self) -> None:
        """Descartar el fragmento al cambiar de sesión; conservar estadísticas."""
        self._discard(len(self._buffer))

    def _discard(self, count: int) -> None:
        del self._buffer[:count]
        self.stats.discarded_bytes += count
        self._pending_since = None

    def _drain(self, now: float, output: list[bytes]) -> None:
        sync = bytes([SYNC1, SYNC2])
        while self._buffer:
            if (
                self._pending_since is not None
                and now - self._pending_since >= self._frame_timeout
            ):
                self.stats.timeouts += 1
                self._discard(1)
                continue

            start = self._buffer.find(sync)
            if start < 0:
                # Preservar el primer byte de un SYNC dividido entre lecturas.
                keep = 1 if self._buffer[-1] == SYNC1 else 0
                discarded = len(self._buffer) - keep
                if discarded:
                    self._discard(discarded)
                if keep:
                    self._wait(now)
                return
            if start:
                self._discard(start)
            if len(self._buffer) >= 3 and self._buffer[2] != PROTOCOL_VERSION:
                self.stats.version_errors += 1
                self._discard(1)
                continue
            if len(self._buffer) < 7:
                self._wait(now)
                return
            length = int.from_bytes(self._buffer[5:7], "little")
            if length > self._max_payload_length:
                self.stats.length_errors += 1
                self._discard(1)
                continue
            size = 9 + length
            if len(self._buffer) < size:
                self._wait(now)
                return
            raw = bytes(self._buffer[:size])
            try:
                parse_host_frame(raw)
            except ValueError:
                # SYNC, versión y longitud ya se comprobaron: resta el CRC.
                self.stats.crc_errors += 1
                self._discard(1)
                continue
            del self._buffer[:size]
            self._pending_since = None
            self.stats.frames += 1
            output.append(raw)

    def _wait(self, now: float) -> None:
        if self._pending_since is None:
            self._pending_since = now
