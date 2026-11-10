"""Modelo lógico de sesión host; sin UART ni payloads STATUS/ERROR.

El futuro adaptador de control debe asociar una respuesta con la consulta
realmente contestada, nunca etiquetar una respuesta vieja con el token actual.
Los tokens son identificadores locales opacos, no campos wire de KVT.
No conecta ni modifica MemoryHostLink/KnxTransceiver automáticamente.
"""

from collections.abc import Callable
from dataclasses import dataclass
from enum import Enum, auto
import math
import time

from host_protocol import TYPE_KNX_RX_IND, TYPE_KNX_TX_REQ, parse_host_frame
from knx_tp import validate_tp_frame


class SessionState(Enum):
    OFFLINE = auto()
    SYNCHRONIZING = auto()
    WAIT_READY = auto()
    ACTIVE = auto()
    RECOVERING = auto()


class RecoveryReason(Enum):
    DISCONNECTED = auto()
    MCU_RESET = auto()
    TX_UNCERTAIN = auto()
    LINK_ERROR = auto()
    READINESS_TIMEOUT = auto()


@dataclass(frozen=True)
class StatusQuery:
    session_context: int
    correlation_id: int

    def __post_init__(self):
        for value in (self.session_context, self.correlation_id):
            if type(value) is not int or value <= 0:
                raise ValueError("Los tokens lógicos deben ser enteros positivos")


@dataclass(frozen=True)
class StatusSnapshot:
    ready: bool
    init_done_mask: int
    init_failed_mask: int
    config_valid_mask: int
    faults: int = 0

    def __post_init__(self):
        if type(self.ready) is not bool:
            raise ValueError("ready debe ser bool")
        for name in ("init_done_mask", "init_failed_mask", "config_valid_mask"):
            value = getattr(self, name)
            if type(value) is not int or not 0 <= value <= 0b11:
                raise ValueError(f"{name} debe contener solo los dos equipos")
        if self.init_failed_mask & ~self.init_done_mask:
            raise ValueError("Un intento fallido debe estar finalizado")
        if self.ready and self.init_done_mask != 0b11:
            raise ValueError("READY requiere ambos intentos finalizados")
        if type(self.faults) is not int or not 0 <= self.faults <= 0xFFFFFFFF:
            raise ValueError("faults debe ser uint32 lógico, sin codificación wire")


@dataclass
class SessionCounters:
    opened: int = 0
    status_queries: int = 0
    status_accepted: int = 0
    status_ignored: int = 0
    readiness_timeouts: int = 0
    application_allowed: int = 0
    application_blocked: int = 0


class HostSession:
    """Compuerta explícita, usada desde un único event loop/hilo.

    begin() abre un contexto lógico nuevo y fija un deadline absoluto.
    La repetición de consultas/INITIALIZING no lo prolonga. Tras un fallo
    solo begin() inicia recuperación; no se guardan tramas para replay.

    No implementa heartbeat ni detecta un reboot por sí sola: el propietario
    debe llamar invalidate() ante el evento de transporte/MCU y close() al
    cerrar. poll() debe ejecutarse aun sin tráfico durante sincronización.
    """

    def __init__(self, *, ready_timeout: float, clock: Callable[[], float] = time.monotonic):
        if (isinstance(ready_timeout, bool)
                or not isinstance(ready_timeout, (int, float))
                or not math.isfinite(ready_timeout) or ready_timeout <= 0):
            raise ValueError("ready_timeout debe ser positivo y finito")
        self._ready_timeout = ready_timeout
        self._clock = clock
        self._state = SessionState.OFFLINE
        self._session_context = 0
        self._correlation_id = 0
        self._pending_query = None
        self._deadline = None
        self._last_status = None
        self._recovery_reason = None
        self.stats = SessionCounters()

    @property
    def state(self) -> SessionState:
        return self._state

    @property
    def session_context(self) -> int:
        """Identificador local; un transporte abierto lo captura y no lo cambia."""
        return self._session_context

    @property
    def last_status(self) -> StatusSnapshot | None:
        return self._last_status

    @property
    def recovery_reason(self) -> RecoveryReason | None:
        return self._recovery_reason

    def begin(self) -> None:
        """Invalidar contexto anterior sin conservar solicitudes ni bytes."""
        self._clear_context()
        self._session_context += 1
        self._deadline = self._clock() + self._ready_timeout
        self._state = SessionState.SYNCHRONIZING
        self._recovery_reason = None
        self.stats.opened += 1

    def next_status_query(self) -> StatusQuery:
        """Crear un token; reemplaza una consulta lógica anterior, sin emitir bytes."""
        self.poll()
        if self._state not in (SessionState.SYNCHRONIZING, SessionState.WAIT_READY):
            raise RuntimeError("Consultar READY requiere sincronización vigente")
        self._correlation_id += 1
        query = StatusQuery(self._session_context, self._correlation_id)
        self._pending_query = query
        self._state = SessionState.WAIT_READY
        self.stats.status_queries += 1
        return query

    def accept_status(self, query: StatusQuery, snapshot: StatusSnapshot) -> bool:
        """True solo si esta respuesta vigente habilita ACTIVE.

        INITIALIZING o configuración incompleta son respuestas aceptadas pero
        no habilitan comandos. Respuestas obsoletas no cambian ningún estado.
        """
        if not isinstance(query, StatusQuery) or not isinstance(snapshot, StatusSnapshot):
            raise TypeError("Se requieren consulta y snapshot lógicos")
        self.poll()
        if self._state is not SessionState.WAIT_READY or query != self._pending_query:
            self.stats.status_ignored += 1
            return False
        self._pending_query = None
        self._last_status = snapshot
        self.stats.status_accepted += 1
        if snapshot.ready and snapshot.config_valid_mask == 0b11:
            self._state = SessionState.ACTIVE
            self._deadline = None
            return True
        return False

    def admit_application_frame(self, raw: bytes) -> bool:
        """Validar RX_IND/TX_REQ completos y autorizar solo en ACTIVE.

        No entrega ni encola: el llamador respeta False y descarta el frame.
        TX_CON y control tienen otra ruta; no se someten a esta API.
        """
        frame = parse_host_frame(raw)
        if frame.message_type not in (TYPE_KNX_RX_IND, TYPE_KNX_TX_REQ):
            raise ValueError("La compuerta de aplicación solo admite RX_IND/TX_REQ")
        validate_tp_frame(frame.payload)
        self.poll()
        if self._state is SessionState.ACTIVE:
            self.stats.application_allowed += 1
            return True
        self.stats.application_blocked += 1
        return False

    def poll(self) -> None:
        if (self._state in (SessionState.SYNCHRONIZING, SessionState.WAIT_READY)
                and self._clock() >= self._deadline):
            self.stats.readiness_timeouts += 1
            self.invalidate(RecoveryReason.READINESS_TIMEOUT)

    def invalidate(self, reason: RecoveryReason) -> None:
        if not isinstance(reason, RecoveryReason):
            raise TypeError("Se requiere un motivo local de recuperación")
        self._clear_context()
        self._state = SessionState.RECOVERING
        self._recovery_reason = reason

    def close(self) -> None:
        self._clear_context()
        self._state = SessionState.OFFLINE
        self._recovery_reason = None

    def _clear_context(self) -> None:
        self._pending_query = None
        self._deadline = None
        self._last_status = None
