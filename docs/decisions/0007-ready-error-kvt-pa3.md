# ADR0007 — Sesión READY/ERROR y KVT sobre PA3

Fecha:26/11/2026. Adoptada para esta integración por pedido del usuario. Mantiene ADR0003/0005/0006. Implementación y evidencia vigente en la bitácora157; pruebas de software no equivalen a ensayo físico.

## Capas y límites

KVT v1 conserva A5 5A, versión1, TYPE/SEQ/LENGTH16LE/payload/CRC16. TYPE01 RX_IND,02 TX_REQ y03 TX_CON no cambian: TP lógico completo y confirmación00/01/02. Perfil operacional: payload KVT≤32bytes, frame≤41. No soporta TP extendido. PC no interpreta GA/DPT/DALI.

El sobre SB v1 existente conserva CRC/cabecera. Op01 INFO es local ESP32; op02/82 conserva diagnóstico STM1. Op03/83 intercambia KVT: solicitud vacía (poll) o un frame completo≤41. Respuesta obligatoria STATUS, seguida como máximo de un TX_REQ o ERROR. STATUS19bytes + KVT41=60; sobre completo≤75bytes. La ESP32 solo transporta bytes opacos; nunca interpreta KVT ni READY. USART38400 8N1/OD, eco y espera mínima10ms, watchdog STM32 TX80ms y timeout ESP32 original250ms. Una solicitud SB en vuelo, sin reintentos.

## Perfil de control1 (TYPE05 y04)

TYPE05 PC→MCU, payloads exactos:

| Opcode | Payload hexadecimal/esquema | Efecto |
|---|---|---|
|0 QUERY|01 00|Estado actual, sin habilitar aplicación|
|1 HELLO|01 01 IAlo IAhi|Nuevo contexto con la IA real del túnel, descarta buzones previos; aún cerrado|
|2 CLOSE|01 02|Cierra y descarta buzones|
|3 ACTIVATE|01 03|Habilita solo si READY y configuración válida|

SEQ del control coincide con el byte bajo de SEQ32 SB; el sobre completo aporta correlación. TYPE05 MCU→PC: payload exacto10bytes `<6BI>`: versión01, opcode81, flags, init_done_mask, init_failed_mask, config_valid_mask, faults32LE. flags.bit0=READY, bit1=aplicación activa; resto0. Los masks solo usan bits0/1. READY significa ambos primeros intentos finalizados, incluso fallidos; failed es subconjunto de done y queda como resultado del primer intento. config_valid=3 indica mapping estático de este banco válido; no salud DALI. faults bits0/1 indican canales inicializados actualmente no disponibles. Solo el canal con perfil y OFF observado acepta órdenes DALI.

TYPE04 bilateral: payload exacto4bytes `[01,reason,certainty,reference_seq]`, con KVT.SEQ=reference_seq. certainty0=rechazado antes de entregar el frame de esta solicitud,1=resultado incierto. reference_seq refiere al KVT cuando existe; FF se usa si no hay referencia identificada (no es un identificador universal). ERROR cierra la sesión y no es TX_CON ni evidencia DALI. No contestar ERROR con ERROR. Códigos:

|Code|Reason|
|---|---|
|1|BAD_REQUEST: tipo, tamaño, perfil o KVT inválido|
|2|NOT_READY: aplicación aún cerrada|
|3|SESSION: contexto ausente/distinto|
|4|BUSY: buzón RX ocupado|
|5|SEQUENCE: repetición/orden antiguo/HELLO del contexto vigente|
|6|TX_UNCERTAIN: fallo del enlace/transmisión|
|7|DISCONNECTED: cierre del transporte|
|8|LEASE_EXPIRED: falta de intercambios válidos por3000ms|

ERROR de un frame de control/datos no afirma que una orden anterior no haya actuado. Errores de CRC UART/SB se descartan sin tormenta de ERROR; el timeout obliga a recuperar.

## Sesión y recuperación

PC abre el túnel con compuerta cerrada, obtiene su IA efectiva y elige un epoch32 aleatorio no cero. HELLO inicia contexto; QUERY espera READY con plazo absoluto15s. Se utiliza el modelo HostSession existente y solo una respuesta del SB.SEQ/epoch realmente contestado puede aceptar su token lógico. ACTIVATE separa READY de admisión: ni PC ni MCU entregan aplicación antes de su confirmación. Se descartan RX capturados durante sincronización. Selección local tiene prioridad y deselección conserva valor según ADR0005.

Cada solicitud de op03 lleva epoch32 y SEQ32 creciente. MCU rechaza época distinta, repetición u orden antiguo; antes de agotar SEQ32 PC debe crear un contexto nuevo. Un HELLO de época diferente purga ambos buzones, TX pendiente y parsers de aplicación. La última época cerrada no se reabre con su HELLO; se exige otra. Tras reboot MCU vuelve cerrado, por lo que datos de la sesión previa reciben ERROR. No se promete autenticación ni protección contra reproducción arbitraria de una sesión completa después de reinicio; el canal de laboratorio no es un enlace seguro.

Un STATUS acompaña cada poll como heartbeat; lease MCU3000ms. En ACTIVE la PC consulta continuamente (pausa nominal10ms entre intercambios; la UART/USB añade su duración). Timeout, desconexión KNX/USB, ERROR, pérdida de READY/config/activo o saturación cierran la compuerta y vacían colas. No hay reconexión ni replay automáticos; reiniciar el programa crea otro epoch. El cierre es best effort; el lease cubre la pérdida abrupta. El dominio local y una operación DALI ya admitida pueden continuar; cerrar host no equivale a apagar luminarias.

## Propietarios y confirmaciones

Task_KNX es único dueño del estado PA3/control y buzones de un frame por sentido. Task_DALI publica done/failed del primer intento; Gateway sigue siendo dueño de los estados de luz. Todo control del bus es STM32. ISR solo mueve bytes/DMA, sin APIs RTOS; sin cambios a TIM1/TIM2 o pin PA2. Buffer TX PA3 dimensionado al máximo SB79bytes, aunque el perfil utiliza≤75. Se conserva diagnóstico idle de156.

PC compone el KnxTransceiver probado, dos colas acotadas (8hacia MCU,1TX_REQ pendiente) y un único trabajador TX. TX_CON se envía una sola vez; confirm_timeout0,5s y send_timeout0,25s deben caber en el plazo MCU1s. Errores inciertos cierran; nunca se fabrica un TX_OK por haber enviado USB o tunneling. Si se pierde una respuesta no se reenvía automáticamente el KVT.

Fixtures comunes: [control-profile1.json](../../tests/fixtures/kvt-v1/control-profile1.json), consumidos por Python y por el generador de cabecera de las pruebas C. La evidencia de bitácora distingue dobles, compilación, sesión física y KNX/DALI real.
