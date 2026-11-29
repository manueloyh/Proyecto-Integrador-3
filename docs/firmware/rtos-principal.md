# Firmware principal: cuatro tareas y ejecutor DALI

> Estado158: control KNX Virtual físico A/B aceptado en ON/OFF y dimming mantenido/STOP. Task_Gateway aplica la política explícita del demo (ADR0008); núcleo finito, cuatro tareas, prioridad local e idle conservados. [Reporte158](../../tests/results/knx-dimming-mantenido-20261126.json). Requiere pruebas físicas adicionales de recuperación/fallos antes de ampliar la aceptación.

> Estado157: Task_KNX conecta control READY/ERROR y KVT a PA3; Task_DALI publica primer intento done/failed. Cuatro tareas se conservan. [ADR0007](../decisions/0007-ready-error-kvt-pa3.md) y [guía](knx-virtual-serial.md). Switching A/B físico aceptado; dimming ETS100% pendiente.

> **Estado156,26/11/2026:** Gateway_Debug cargado y verificado en placa; cuatro tareas avanzan, panic0 y diagnóstico PA3 normal aceptado en24intercambios. El control local autónomo y sentido horario fueron aceptados en149–150. Ahora el diagnóstico de pilas se ejecuta desde idle, una pila cada250ms, para evitar la inanición causada por escanear las cuatro en cada vuelta de Task_DALI. [Reporte156](../../tests/results/pa3-latencia-corregida-20261126.json). READY/ERROR/KVT y KNX hacia LED siguen pendientes; los estados anteriores son históricos.

Actualización147 del25/11/2026: el usuario cargó Gateway_Debug, detectó panic=1
en la comprobación de prioridades de FreeRTOS y midió máscara NVIC0xE0. Con
el perfil de3 bits de [la corrección146](prioridades-nvic.md), informó cuatro
tareas ejecutadas y panic=0. La lectura se tomó en la etapa indicada con DALI
apagado; ready_mask=0 y no se acredita actuación DALI del principal. PA3 dispone
de un diagnóstico preparado, pendiente de consulta física. READY/ERROR/KVT y
la aplicación KNX siguen offline. [Cierre vigente](../reports/cierre-sesion-20261125.md).
El estado fechado24/11 a continuación es histórico.

Estado del 24/11/2026, bitácora141. `Gateway_Debug` es una configuración nueva del proyecto CubeIDE existente. Se compiló y se probó su lógica con dobles; **todavía no se cargó ni verificó en placa**. El enlace físico ESP32↔PA3 y READY/ERROR siguen pendientes. No se declara KNX↔LED completo validado.

## Entradas y comportamiento

| Entrada física | Canal lógico | Driver DALI | Función |
|---|---|---|---|
| J1 / PA0 | B | 1 | Selección de edición de B |
| J2 / PA1 | A | 0 | Selección de edición de A |
| J3 / PA4 / ADC1_IN4 | Compartido | Ambos seleccionados | Brillo progresivo y OFF |

Se invierte únicamente la asignación de switches por pedido del usuario tras armar el dispositivo. `Software/firmware/board_profile.h` es la referencia compartida por Local_Debug y Gateway_Debug. La asignación141 conserva polaridad activa baja, conexiones, direcciones DALI y GAs. El usuario confirma funcionamiento local autónomo de ambos canales en149. Desde149 se invierte además el sentido lógico del pote para que el giro horario aumente brillo; el usuario confirma en150 que el giro horario aumenta brillo tras la carga.

Seleccionar adopta el pote actual; deseleccionar conserva la última consigna, incluido OFF. Sin seleccionados, el pote no cambia las luces. Calibración30..2000 y P3_POT_DEFAULT_REVERSED=true (horario aumenta; antihorario llega a OFF), media de cuatro muestras, histéresis16, OFF≤82/ON≥123 sobre0..4095 y antirrebote30ms. Al arrancar o recuperarse un canal se exige apertura antes de seleccionarlo. No se guarda la consigna en Flash.

## Dueños y comunicación

| Tarea | Prioridad | Stack, palabras de32bits | Responsabilidad |
|---|---|---|---|
| Task_Inputs | 2 | 192 | ADC no bloqueante cada tick; filtro/muestreo5ms; switches; snapshot de última edición |
| Task_KNX | 2 | 384 | Parser KVT/TP, mapping, TX_REQ/TX_CON y sesión lógica |
| Task_Gateway | 3 | 320 | Único dueño de Gateway, prioridad local, rampas KNX, revisiones y observaciones |
| Task_DALI | 3 | 512 | Único dueño del puerto/ejecutor DALI, arranque, fade, salidas y consultas |

FreeRTOS V11.1.0 con preempción y tick1kHz; cuatro tareas de aplicación más Idle estático de128 palabras. No hay timer task, heap ni tareas creadas dinámicamente. Todos los bucles ceden CPU; una iteración de Gateway consume como máximo ocho eventos. Inputs publica la última edición bajo una sección crítica corta. Gateway la consume antes que los mandos KNX. Los targets también usan mailboxes por canal para coalescer objetivos sin desbordar una cola.

Tres colas estáticas: Gateway24 eventos, DALI4 consultas, KNX8 snapshots de feedback. Resultados DALI sin espacio se conservan en un slot pendiente; no se inicia otra operación hasta entregarlos. La última muestra local no depende del espacio de cola. Sesión host usa además un snapshot atómico vigente: una cola llena no mantiene abierta una sesión ya cerrada. Se cuentan saturaciones y descartes. Una pérdida de feedback se registra, no se interpreta como confirmación KNX.

Los mensajes son estructuras internas tipadas; no se transmiten sus bytes C por el enlace. KNX no lee ni modifica el Gateway mutable. Las revisiones invalidan resultados y feedback encolado anteriores a una nueva consigna. No hay replay remoto después de reconectar. TX_CON correlaciona TYPE03/SEQ, con timeout1s; fallo cierra la compuerta hasta otra sesión verificada. Su recepción positiva confirma transporte KNX, no una actuación luminosa.

## Ejecutor y periferia DALI

Arranque independiente por driver: OFF y lectura de nivel; preparación de FADE TIME código1; consulta de presencia, MIN, MAX, fade, nivel y STATUS. Solo un perfil válido con OFF observado habilita ese canal. Los límites de B se leen del equipo;100..230 existe únicamente en el doble de pruebas. STATUS bit0 bloquea; bit1 se conserva como diagnóstico y no bloquea por sí solo.

Fade1 conserva FADE RATE. Se lee antes y no se escribe si ya coincide. Hay como máximo una tentativa de STORE por canal y arranque; un fallo no desencadena escrituras NVM repetidas. Si el perfil no confirma fade1, el canal permanece sin habilitar. El par STORE sigue siendo adyacente y con su ventana verificada por el helper P3.

En ejecución se envía una sola trama de nivel por target. SENT no significa VERIFIED. La lectura de nivel/STATUS se difiere100ms mientras hay transición y se supervisa periódicamente cada1s; durante cambios continuos también se fuerza supervisión para evitar inanición. FADE RUNNING permite esperar hasta1,5s desde el envío. La verificación estable comprueba nivel exacto y coherencia de STATUS. Una consulta GroupRead genera respuesta desde una nueva observación DALI, incluso si la luz sigue en el OFF inicial.

Se coalescen targets por equipo conservando la fecha de admisión más antigua; caducan a2s aunque se reemplacen. Un helper tiene presupuesto1s, comprobado antes de cada transacción/espera. Cada transacción física tiene espera de reposo≤50ms y watchdog de TX80ms. Un fallo invalida el canal y su observación; reintenta arranque OFF tras1s. El otro canal sigue atendido por turnos. No se garantiza OFF físico si el equipo o el enlace no responden.

El backend conserva HSE8MHz, PA8 TX activo bajo/reposo alto, TIM1_UP→DMA1 canal5→BSRR cada417µs y TIM2 CH3/PB10 con polaridad alternada en ISR. **CH4 se usa como compare temporal sin pin, no como segundo input capture.** Al terminar la trama arma RX en IRQ, antes de que despierte la tarea; evita perder el primer flanco por latencia del scheduler. Se descartan flags de eco TX antes de capturar la respuesta. El ISR prioridad0 no llama APIs FreeRTOS; kernel15 y máximo syscall5. Se mantiene SWJ completo y timers sin freeze de depuración.

`vTaskDelay` solo cede CPU durante esperas y entre iteraciones; no genera semibits ni timestamps de captura. Se conserva la envolvente del banco:12ms sin actividad antes de transmitir, guarda mínima55ms por transacción y ventana de respuesta24ms. Son parámetros de implementación, no mediciones ni certificación DALI. Un objetivo cada50ms es una limitación lógica por canal; compartir bus, consultas y fade añade latencia efectiva.

## Compilar y depurar

En CubeIDE: refrescar el proyecto `smarthouse_bridge`, elegir **Build Configurations → Set Active → Gateway_Debug**, Clean y Build. El ELF es `Software/firmware/stm32/Gateway_Debug/smarthouse_bridge_gateway.elf`. No usar el ELF de Local_Debug o P3_Debug para depurar el principal.

Para generar el perfil local GDB Hardware Debugging, después de localizar las herramientas con el mecanismo existente:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/openocd/configure_profile.ps1 -Configuration Gateway_Debug
```

Esto genera `smarthouse_bridge Gateway OpenOCD.launch`, ignorado por Git, y no abre OpenOCD ni graba hardware. Mantiene el servidor externo127.0.0.1:3333 del flujo existente. Verifica `.isr_vector` y `.text` y carga `tools/openocd/gateway.gdb`; no ejecuta los comandos P3 de commissioning. El ajuste ExecutionPolicy es solo para ese proceso, sin cambiar la política del equipo.

El arranque real realiza OFF y preparación del fade en los equipos0/1; no es un perfil de lectura exclusivamente. Usar las direcciones ya comisionadas. Reanudar el CPU para que corran tareas y ADC. En reposo se puede observar:

```gdb
gateway_status
gateway_inputs
```

`g_shb_rtos` muestra `ready_mask` (bit0 A, bit1 B), iteraciones de las cuatro tareas, picos/saturación de colas, palabras libres de stack, errores y sesión. `dali_last_result[0/1]`, `dali_faults[0/1]` y `dali_phase[0/1]` permiten localizar un arranque fallido: fases0 OFF,1 fade,2 perfil,3 habilitado. `g_shb_gateway.channel[0/1]` muestra target, sent, observación y su validez. `panic=0` es condición necesaria, no prueba suficiente. Los contadores/stack high-water deben medirse en placa; no se inventan aquí.

La implementación de `shb_board_host_session/read/write` permanece offline. No configura PA2 ni PA3 para simular una comunicación inexistente; `host_online=0` es el resultado esperado. Los switches/pote y DALI funcionan sin host. Los tests inyectan sesión y bytes por un puerto falso, no mediante un bypass READY en la placa.

## Pruebas y siguiente ensayo

```text
python -B tools/test_firmware_core.py --cc cc
python -B tools/test_p3.py --cc cc
python -B -m unittest discover -s tests/unit -q
python -B tools/build_firmware_v1.py
python -B tools/check_p3_cubeide.py --configuration Gateway_Debug --ide RUTA_CUBEIDEC
```

El build CLI usa `ARM_GCC_BIN`; la verificación Gateway de CubeIDE usa la misma variable para `size`/`nm`. CLI y CubeIDE producen ELF por separado y comprueban64KiB Flash,20KiB RAM, al menos2KiB sin comprometer, ausencia de heap y fuentes previstas. El linker reserva1536B MSP. Kernel y licencia se conservan con hashes en UPSTREAM.json. CI ejecuta tests nativos con sanitizadores y build ARM; el workflow editado aún no se ha ejecutado remotamente.

El [reporte141](../../tests/results/rtos-dali-integracion-software-20261124.json) contiene resultados y hashes. `test_tasks.c` ejecuta los cuerpos reales de las cuatro tareas con colas/scheduler/driver dobles; `test_phy.c` ejercita el backend real con registros dobles. No simulan el cambio de contexto Cortex-M3 ni acreditan tiempos eléctricos, prioridades efectivas o margen de stack bajo carga real.

Ensayo pendiente: cargar Gateway_Debug, confirmar cuatro iteraciones crecientes, `panic=0`, `ready_mask=3`, host cerrado y OFF inicial observado; J2 selecciona A, J1 selecciona B; retención y reselección con pote; ambos seleccionados siguen el pote y al mínimo quedan OFF. Registrar ADC, colas, stack y errores. Comprobar independencia al desconectar un equipo únicamente en un montaje preparado para ello. La continuidad eléctrica bajo carga y fade/STOP óptico necesitan banco. Después implementar PA3/ESP32, contrato READY/ERROR y fixtures C/Python antes del ensayo extremo a extremo KNX.

Desde156, `configUSE_IDLE_HOOK=1`: `vApplicationIdleHook` actualiza una entrada de `stack_free` cada250ms, alternando las cuatro tareas. El dato puede permanecer0 hasta el primer turno o conservar su última muestra si no hay tiempo ocioso. No se escanean pilas desde Task_DALI; la supervisión es de prioridad idle, sin espera ni ráfaga para compensar intervalos perdidos. El kernel y los temporizadores de señal permanecen intactos.
