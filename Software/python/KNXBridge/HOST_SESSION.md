# Sesión host lógica — compuerta READY

> Actualización157: el modelo lógico de este documento se compone ahora con host_control.py/serial_gateway.py y el perfil wire de [ADR0007](../../../docs/decisions/0007-ready-error-kvt-pa3.md). No cambia MemoryHostLink. READY y switching físico probados; estado/limitaciones en [reporte157](../../../tests/results/ready-kvt-integracion-20261126.json). Las referencias históricas a B1 pendiente quedan superadas para este perfil.

Fecha: 2026-11-09. Implementación: [host_session.py](host_session.py). Fuente arquitectónica: [sección 13 de la arquitectura V1](../../../docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md). Pruebas: [test_host_session.py](tests/test_host_session.py).

## Estado y alcance

Modelo de PC implementado y compuesto con MemoryHostLink mediante el parámetro optativo session_guard. La composición está probada con control y KNX/IP simulados. HostSession por sí solo no abre UART/KNX ni codifica TYPE 04 ERROR/05 STATUS. El enlace sin session_guard y los scripts directos conservan su comportamiento anterior; no tienen compuerta READY. El bloqueo B1 del contrato binario compartido continúa abierto.

El propietario consulta estado por un adaptador de control, hoy simulado/fuera de banda. Debe pasar explícitamente session_guard al enlace para obtener protección; no basta crear un objeto HostSession aislado. Una instancia de HostSession pertenece a una sola composición de enlace.

## Estados y API

| Estado | Admite aplicación | Cómo se alcanza |
|---|---|---|
| OFFLINE | No | Construcción o close() |
| SYNCHRONIZING | No | begin(), contexto lógico nuevo |
| WAIT_READY | No | next_status_query() |
| ACTIVE | Sí | Respuesta vigente READY con inicializaciones finalizadas y configuración completa |
| RECOVERING | No | invalidate(reason) o timeout absoluto |

- `begin()` invalida contexto/consulta/snapshot anteriores y fija un deadline absoluto a partir del reloj monotónico inyectado. No conserva bytes o solicitudes.
- `next_status_query()` devuelve un StatusQuery inmutable con contexto y correlación. Reemplaza una consulta lógica anterior, sin emitir bytes. El plazo global no se renueva con cada consulta.
- `accept_status(query, snapshot)` devuelve True solo si esa respuesta vigente habilita ACTIVE. Una respuesta INITIALIZING o con configuración incompleta puede ser aceptada y devolver False. Consultar estado/contadores para distinguirla de una respuesta ignorada.
- `admit_application_frame(raw)` valida KVT completo y TP estándar, admite únicamente RX_IND/TX_REQ y devuelve True solo en ACTIVE. No entrega, encola ni modifica el frame. False significa descartar, sin replay posterior.
- `poll()` evalúa el timeout incluso si no llega tráfico durante sincronización. Al vencer pasa a RECOVERING una sola vez.
- `invalidate(RecoveryReason)` cierra la compuerta ante desconexión, reset MCU, TX incierto o fallo del enlace. `begin()` será necesario para recuperar.
- `close()` deja OFFLINE e invalida cualquier respuesta pendiente. Los contadores se conservan.

Solo usar desde un mismo hilo/event loop. Los tokens son enteros positivos locales opacos, no el SEQ de un byte de KVT ni una asignación de campos wire. Una correlación coincidente por sí sola no prueba autenticidad, entrega física o vigencia de bytes retenidos en otro componente.

## Snapshot de dos equipos

StatusSnapshot es una estructura lógica inmutable: ready, init_done_mask, init_failed_mask, config_valid_mask y faults. Los tres masks utilizan únicamente bits 0/1 de los dos equipos; failed debe ser subconjunto de done. READY exige ambos intentos finalizados. El contador/campo faults se limita a uint32 interno sin definir una codificación de red.

READY con intentos fallidos puede habilitar la sesión si config_valid_mask=3. Esta decisión conserva READY como fin de inicialización acotada, no como prueba de apagado DALI ni de bus sano. Los detalles de fallo permanecen en el snapshot. Configuración incompleta no habilita ACTIVE aunque el MCU indique READY.

## Ejemplo con control simulado

```python
from host_session import HostSession, SessionState, StatusSnapshot

# Timeout ilustrativo para este ejemplo lógico; no fija tiempos UART.
session = HostSession(ready_timeout=5.0)
session.begin()
query = session.next_status_query()

# Un doble contesta exactamente query; todavía no hay codec STATUS.
snapshot = StatusSnapshot(
    ready=True, init_done_mask=3, init_failed_mask=0, config_valid_mask=3,
)
assert session.accept_status(query, snapshot)
assert session.state is SessionState.ACTIVE

# En el propietario del enlace: if session.admit_application_frame(raw):
#     await entregar_frame(raw)
# Una rama False descarta; no debe almacenar raw para enviarlo después.
```

## Composición protegida en memoria

El control lógico se completa antes de abrir el canal de bytes de aplicación. start() exige ACTIVE, o lanza SessionNotReadyError sin abrir KNX/IP ni crear extremos nuevos. No almacena comandos para enviarlos cuando llegue READY. Este orden corresponde al banco en memoria; todavía no es el transporte del control STATUS sobre una UART real.

Fragmento dentro de una corutina, con un `client` KNX ya elegido/injectado (doble en tests; XKNX real requiere su banco):

```python
from host_link import MemoryHostLink

link = MemoryHostLink(
    max_payload_length=32, frame_timeout=0.1, read_size=32,
    stream_capacity=512, tx_queue_capacity=4, poll_interval=0.005,
    session_guard=session, client=client,
)
# session ya recibió la respuesta READY vigente del ejemplo anterior.
host = await link.start()
# host.write(TX_REQ) -> parser -> FIFO -> compuerta -> transceiver.
# RX_IND y TX_CON -> compuerta/contexto del enlace -> host.read(...).
```

Son parámetros de ejemplo del transporte en memoria, no medidas ni dimensiones UART verificadas. No habilitar la rama de aplicación de una integración firmware omitiendo el guard.

El enlace captura session_context al abrirse. Comprueba estado/contexto antes de encolar y enviar TX, antes de entregar salida y durante polling. Un nuevo contexto ACTIVE no habilita el canal viejo: primero se cierran los extremos, se cancelan tareas y se descartan parser/colas/bytes pendientes. Tras esperar wait_closed(), start() crea extremos nuevos para la nueva sincronización. No acceder directamente al transceiver propiedad del enlace para saltar esas comprobaciones.

Se invalidan y cierran el canal ante reset/invalidación del modelo, cierre del peer, desconexión KNX/IP, fallo de lectura/salida o TX incierto. La comprobación de cierre del peer también ocurre antes de despachar cada TX: no se espera a que el reader detecte EOF para impedir una solicitud en cola. TX_BUSY inesperado sigue siendo diagnóstico local; una confirmación negativa 01 no se confunde con timeout incierto.

Un stop normal cierra el contexto que posee y deja OFFLINE. Una recuperación conserva RECOVERING y su causa. La limpieza de un canal antiguo no borra un contexto nuevo ya sincronizado. Suscripciones de conexión se retiran al cerrar, también ante fallo de arranque.

El cierre **aborta**, no drena: bytes de salida no consumidos, incluido un TX_CON, pueden descartarse. completed cuenta llamadas TX terminadas, no confirmaciones consumidas por el host. El fallo se observa localmente en el modelo/events; su notificación binaria requiere B1. No garantizar entrega de un TX_CON 02 antes de recuperar: el protocolo de control futuro debe resolver ese resultado incierto.

Contadores nuevos del enlace: guard_stops (cierre por pérdida/cambio de sesión) y output_discarded (frames cuyo sink fue descartado por guard/contexto). Se distinguen de los contadores RX del transceiver: delivered allí significa entrega al sink, no consumo de bytes por el peer. Los eventos de sesión siguen siendo diagnóstico local, sin wire ERROR/STATUS.

## Integración pendiente y límites

1. Acordar ADR/fixtures C y Python de READY/ERROR, session epoch y correlación efectiva. El adaptador debe reconstruir el token de la consulta realmente contestada; jamás adornar una respuesta antigua con la consulta actual para hacerla coincidir.
2. Llevar la composición ya probada en memoria al futuro transporte UART/control, manteniendo descarte de bytes/colas/contextos y sin omitir la protección. No se implementó aún el canal binario para consultar READY.
3. Definir heartbeat/reconsultas en ACTIVE. Este modelo no detecta un reboot por sí solo; el propietario debe llamar invalidate() al recibir el evento correspondiente. El timeout de arranque no funciona como heartbeat y no se aplica después de ACTIVE.
4. Probar UART, codec de control y STM32 con las mismas garantías. La composición en memoria ya cubre compuerta, ambos sentidos, contexto/replay y reset; los scripts KNX directos todavía no tienen esta protección conectada.

TX_CON y mensajes de control tienen ruta propia: la API de aplicación los rechaza, por lo que no deben pasar por ella. La confirmación de enlace no se transforma en READY ni en estado verificado del equipo DALI. El modelo no decide GA, DPT, mapping o brillo.

## Verificación ejecutada

Desde KNXBridge: `.venv/Scripts/python.exe -B -m unittest discover -s tests -q` → 205 pruebas, OK: 24 del modelo lógico, 25 nuevas de composición protegida y las 156 anteriores del árbol local. Casos: antes de READY, inicialización degradada, configuración incompleta, correlación antigua, cambio de contexto, timeout sin tráfico, plazo no renovable, invalidación, cierre, frames inválidos y ausencia de replay interno. Sin conexión real a KNX Virtual, UART o MCU en estas pruebas.

Las 25 pruebas integradas incluyen inicio antes de READY/config incompleta, frames fragmentados, RX/TX_CON, READY degradado, nuevo contexto ya ACTIVE, colas/fragmentos/output antiguos, cierre de peer antes del siguiente TX, RX con backpressure, desconexión KNX, timeout, errores de envío/lectura/arranque provocados y retiro de callbacks. Son fallos intencionales verificados, no fallos de la suite. Última ejecución: 205 pruebas en 2.286 s, OK.
