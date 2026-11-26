# Arranque Gateway_Debug y perfil de prioridad del banco

Actualización al cierre147: después del parche146, el usuario devuelve panic=0,
iterations={1322,1322,5296,796} y stack libre positivo en las cuatro tareas.
El bloqueo de prioridad anterior no aparece en esa ejecución. Quedan pendientes
la segunda muestra en avance y una lectura nueva del reloj. La consulta del
enlace ESP32↔STM32 tampoco se ejecutó. Ver el [cierre](../reports/cierre-sesion-20261125.md).
Las secciones siguientes conservan el diagnóstico y la preparación del parche.

Incremento146,25/11/2026. El usuario confirma build CubeIDE sin errores y
compare-sections matched para .isr_vector/.text. Al ejecutar, SystemCoreClock
vale8000000, g_shb_rtos.panic=1 y las cuatro iterations permanecen en cero.
g_shb_pa3.version=1, contadores cero. Esto acredita inicialización del diagnóstico,
sin acreditar comunicación UART ni ejecución de tareas.

La traza conserva la cadena shb_board_panic(1), xPortStartScheduler(port.c:340),
vTaskStartScheduler, shb_tasks_start y main. La comprobación que falla exige que
configMAX_SYSCALL_INTERRUPT_PRIORITY no use bits de prioridad sin implementar.
Desde ese frame, el usuario lee:

```text
ucMaxPriorityValue = 0xE0
ucMaxSysCallPriority = 0x40
*(uint8_t *)0xE000E400 = 0xE0
```

FreeRTOS ya escribió0xFF en ese registro para descubrir su máscara y aún no lo
restauró cuando se detiene. Las consultas anteriores son de lectura. La máscara
observada expone3 bits. El valor antiguo0x50 usa el bit0x10, que no queda almacenado,
y por ello falla la aserción. Este dato no identifica fabricante o modelo del
silicio ni autoriza ampliar la memoria de la imagen.

## Corrección para la placa medida

irq_priority.h define el perfil de3 bits observado y lo comparte con FreeRTOSConfig.
La biblioteca ST conservada declara4 bits para STM32F103xB. El helper del proyecto
escribe el byte de prioridad NVIC directamente para evitar que esa declaración
codifique incorrectamente las IRQ. Los archivos de proveedor permanecen intactos.

| Uso | Prioridad lógica,0 más alta | Byte NVIC |
|---|---:|---:|
| TIM2 DALI | 0 | 0x00 |
| Umbral máximo de API FreeRTOS | 5 | 0xA0 |
| DMA PA3 | 6 | 0xC0 |
| USART2 PA3 | 7 | 0xE0 |
| PendSV/SysTick del kernel | 7 | 0xE0 |

TIM2 y las IRQ PA3 conservan su política de no llamar APIs FreeRTOS.
La prioridad de arbitraje de los canales DMA permanece independiente.
configASSERT y las comprobaciones originales del kernel se mantienen activas.
El perfil se aplica al módulo medido. Revalidar máscara y perfil al cambiar de
módulo; el encabezado no afirma que todo STM32F103 tenga3 bits.

## Carga y aceptación pendientes

El parche146 es incremental sobre la entrega145 ya aplicada. git apply --check
debe aprobar antes de git apply. Compilar Gateway_Debug con Clean/Build y cargar
el ELF habitual mediante smarthouse_bridge Gateway OpenOCD.

Fuente24V y ambos drivers desenchufados durante toda esta prueba. ESP32 separado
y sin USB. STM32 usa exclusivamente el esquema ST-Link3,3V ya verificado.
Conservar todas las conexiones existentes y los dominios de masa.

Exigir matched en .isr_vector/.text, F8, esperar3s y pausar. Consultar:

```gdb
p SystemCoreClock
p g_shb_rtos
p g_shb_pa3
```

Esperado reloj8000000, panic=0, cuatro iterations mayores que cero, ready_mask=0
y host_online=0 con DALI apagado. Reanudar2s, pausar y releer iterations: deben
avanzar las cuatro. Los fallos DALI por bus apagado son esperables en esta etapa.
Ante otro panic, conservar bt y estado antes de reiniciar. El cableado al ESP32
solo sigue después de aprobar el arranque y retirar previamente todas las fuentes.

## Verificación de software

La regresión de prioridades usa la máscara0xE0 observada: reproduce el fallo del
valor0x50, acepta0xA0, comprueba el byte de las ocho prioridades y que escribir una
IRQ no altera sus vecinas. El test PA3 comprueba0xC0/0xE0 al inicializar el backend.
Se repite la suite C de núcleo, ejecutor, tareas, PHY y framing y las pruebas
Python. Los registros dobles no emulan el NVIC completo ni un cambio de contexto.

Se compila/enlaza Cortex-M3 con Clang/LLD para revisar integración y presupuesto,
con las mismas limitaciones de herramienta documentadas en la guía PA3. La
compilación CubeIDE de esta corrección y el arranque físico corregido están
pendientes del usuario. El reporte146 conserva comandos, fuentes y resultados.

Referencias primarias consultadas:

- https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/V11.1.0/portable/GCC/ARM_CM3/port.c
- https://arm-software.github.io/CMSIS_5/5.9.0/Core/html/group__NVIC__gr.html
