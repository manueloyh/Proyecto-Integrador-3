# Núcleo portable V1

Domain/, Protocol/, Services/ y Drivers/ son C11 portable sin HAL/RTOS ni GPIO.
Tasks/ integra ese núcleo por eventos con FreeRTOS y el backend de Platform/.
Los headers son el
contrato público; inicializar las estructuras con `{0}` salvo cuando exista una
función `init`. Las funciones requieren punteros válidos a sus objetos; no son
interfaces para datos binarios sin validar ni son thread-safe.

## Qué hace cada módulo

| Módulo | Responsabilidad implementada | Dueño futuro |
|---|---|---|
| Domain/brightness | Bandas, validación de niveles y equivalentes observados 0/20/60/100; DPT 5.001 | Funciones puras |
| Domain/inputs | Tres muestras de antirrebote, media ADC de cuatro, calibración y banda estable | Task_Inputs |
| Domain/gateway | Dos equipos, último deseado, arbitraje físico/KNX, revisiones y resultados vigentes | Task_Gateway |
| Protocol/dali_protocol | OFF, DAPC y consultas por dirección corta; semibits lógicos offline | Task_DALI |
| Protocol/kvt | CRC, encoder y parser incremental acotado a 32 B de payload | Task_KNX |
| Protocol/knx_protocol | TP estándar de grupo para Read/Response/Write y datos de 1/8 bits | Task_KNX |
| Protocol/knx_mapping | Tabla de siete objetos por equipo; validación de GAs y DPT | Task_KNX |
| Services/dali_pending | Dos pendientes de actuación, dos consultas, alternancia y expiración | Task_DALI |
| Services/host_session | Compuerta lógica de READY con correlación inyectada | Task_KNX |
| Services/host_ingress | RX_IND → validación TP → mapping, condicionado a sesión y MCU listos | Task_KNX |
| Services/dali_manager | INIT_OFF, reintentos acotados, status/fade/nivel, resultados y supersession | Task_DALI |
| Services/knx_feedback | Flags antes de valores; publicaciones y respuestas a lecturas coalescidas | Task_KNX |
| Services/knx_tx | Única TX_REQ, SEQ variable, TX_CON y recuperación tras incertidumbre | Task_KNX |
| Drivers/dali_rx | Decodificación backward por flancos normalizados, sin registros MCU | Task_DALI |
| Drivers/dali_timing | Coherencia interna de perfil temporal inyectado; no certifica IEC | Función pura |

Uso del target de placa: [target V1](../../../docs/firmware/target-v1.md).
Los nombres «futuro» de los pasos siguientes describen las fronteras del núcleo;
Tasks/ ya las conecta, con las limitaciones de esa guía y sin HIL ejecutado.

## Flujo de uso

1. Validar calibración y configuración; `Config/gateway_config.example.h` viene con
   ambos canales **deshabilitados** y direcciones `UNCONFIGURED`. Las direcciones
   7/23 de los tests son sintéticas, nunca valores de puesta en marcha.
2. Inicializar `ShbGateway` con cuatro muestras reales ya filtradas de POT. La
   función deja ambos equipos deseados OFF y `ready=false`. Las entradas digitales
   toman su referencia inicial sin generar toggle.
3. Task_DALI ejecuta INIT_OFF acotado por equipo mediante DALIManager. Gateway
   habilita READY local tras concluir ambos intentos y disponer de entradas
   inicializadas; esto no abre la sesión host ni afirma observación OFF.
4. Cada 20 ms, entregar muestras reales a Inputs. Eventos TOGGLE pasan a
   `shb_gateway_toggle`; POT entrega **percent y band estabilizada** a
   `shb_gateway_pot`. No recalcular la banda desde percent en el consumidor.
5. Task_KNX alimenta el parser KVT por fragmentos y llama `shb_kvt_poll` aunque
   no lleguen bytes. Copiar el frame del callback antes de retornar. No llamar de
   nuevo al parser desde su callback. Tras overrun: `shb_kvt_reset`, recuperar
   transporte/sesión y descartar comandos anteriores, sin replay.
6. `shb_host_command` solo admite TYPE 01 si sesión y MCU están listos. Devuelve
   evento lógico; encolarlo antes de aplicar. TYPE 03 requiere el futuro gestor
   TX_CON. TYPE 04/05 no ejecutan órdenes ni tienen wire implementado.
7. Task_Gateway aplica comandos en orden de admisión. En un Read, crear consulta
   física con ID propio; no contestar copiando el deseado.
8. Al cambiar el objetivo físico, obtener `ShbActuation` mediante
   `shb_gateway_target`. Es un snapshot, no una extracción destructiva: conservar
   la última revisión admitida por canal para no enviarla dos veces. Enviar solo
   estados PENDING nuevos. INIT_OFF y GET_STATE tienen su propio ciclo de vida.
9. Task_DALI admite snapshots a `dali_pending`. `take` devuelve trabajo, vacío o
   expiración explícita. Al recibir trabajo disponible, la tarea termina la
   transacción activa, sus ventanas y guardas antes de llamar `complete`.
10. Solo para **actuaciones**, devolver observación a `shb_gateway_result` con el
    snapshot original. Un resultado obsoleto/duplicado no modifica nada. Una
    consulta no debe reutilizar esta función para confirmar una actuación.

## Semántica que hay que conservar

- Brillo estando OFF se guarda sin encender; el siguiente ON usa ese nivel.
- Cambios dentro de la misma banda no incrementan revisión física. Se conserva
  una verificación vigente que sigue correspondiendo al mismo objetivo.
- POT recupera ambos canales tras KNX; estando en físico acumula tres puntos
  desde la última consigna aplicada o cambia por banda estabilizada.
- Transmitir no confirma ejecución. Resultado VERIFIED exige ON/OFF y nivel
  válidos/coincidentes. Una respuesta contradictoria permanece válida y FAILED.
- `observed_level=255` no es un nivel válido. Otro nivel fuera de bandas puede
  conservarse como observación, pero no tiene equivalente porcentual.
- Nivel 170/220/254 es diseño inicial de laboratorio, no medida de iluminación.
- `operation_id` y `revision` usan uint32; no reciclar IDs mientras haya operaciones
  antiguas vivas. Los tests verifican wrap inmediato, no antigüedad arbitraria.

## Qué NO representa el planificador de pendientes

`dali_pending` es una pieza de DALIManager, no el manager completo. No interpreta
bits de status ni fade, no realiza reintentos, no genera timeouts de recepción ni
finaliza INIT_OFF. Los presupuestos 2000/4000 ms incluyen residencia pendiente:
el futuro ejecutor conserva `admitted_ms` al tomar trabajo y descuenta tiempo ya
consumido. Sustituir una actuación pendiente no renueva su deadline.

Una consulta comprometida tiene prioridad en el siguiente turno de su equipo;
un equipo no monopoliza turnos. Nuevas órdenes no interrumpen una transacción
activa. Ante expiración, el caller informa el fallo y sigue consumiendo trabajo.
El caller debe dar servicio periódicamente; no dejar una operación activa
bloqueada y esperar que este contenedor la cancele por sí mismo.

## Fronteras de integración pendientes

Tasks/, DALIManager, feedback/TX_CON y backend CMSIS/DMA ya existen. Su compilación
y las pruebas puras no validan periféricos ni scheduler real. Falta perfil de
banco y contrato binario READY/ERROR: `host_session` replica el puerto lógico
Python, no protege contra replay arbitrario en el wire actual. `begin`,
`next_query`, `status` y `poll` manejan contexto/consulta consumible y deadline
absoluto. La correlación debe provenir del contrato que se acuerde; nunca abrir
manualmente esa compuerta en producción. Task_KNX permanece OFFLINE por ahora.

`shb_dali_halves` solo dibuja el forward de 16 bits con cuatro semibits finales
de reposo. No incluye ventanas de recepción, tiempos/guardas ni tolerancias de
edición IEC. Referencia de Manchester: [Microchip TB3200](https://onlinedocs.microchip.com/oxy/GUID-0CDBB4BA-5972-4F58-98B2-3F0408F3E10B-en-US-1/GUID-910C4B97-3A38-4F04-A78A-DF74EE1A3612.html).
Seleccionar un perfil de banco antes de convertir semibits en flancos reales.

Cambios de esta capa se comprueban con `python tools/test_firmware_core.py`.
El script del PWM deliberadamente no incorpora App: no enlazar objetos sin
consumidores ni declarar terminado el firmware por haberlos compilado.
