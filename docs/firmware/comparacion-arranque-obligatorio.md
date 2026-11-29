# Comparación de arranque P3 con Obligatorio

Fecha: 2026-11-11. Se revisó el checkout local de Obligatorio en modo lectura; sus cambios previos se conservaron. El objetivo es diagnosticar la pérdida de acceso SWD al arrancar desde Flash. No se ejecutó ni se cargó firmware desde las herramientas del asistente.

| Punto | Obligatorio | SmartHome Bridge P3 | Conclusión |
|---|---|---|---|
| Startup y SystemInit | Startup STM32F103C8 y system_stm32f1xx.c | Mismos archivos, iguales normalizando saltos | No se encontró una diferencia aquí; VTOR explícito está deshabilitado en ambos |
| SWJ | HAL_MspInit llama __HAL_AFIO_REMAP_SWJ_ENABLE: JTAG y SWD habilitados | Antes escribía JTAGDISABLE: JTAG apagado, SWD habilitado | Diferencia innecesaria: se igualó P3 a full SWJ |
| Pines remapeados | Otros periféricos | TIM2 partial remap 2, CH3=PB10, CH4=PB11 | No necesita liberar PA15/PB3/PB4; full SWJ es compatible con este mapeo |
| Reloj MCU | HSI interno 8 MHz, habilitación explícita y espera acotada antes de SystemClock_Config | HSE externo 8 MHz, espera acotada y falla si no está listo | Diferencia pendiente de comprobar; se conserva HSE para aislar SWJ en este intento |
| Entorno | HAL y FreeRTOS | CMSIS independiente | No se traslada el scheduler ni la configuración del sensor al banco DALI |
| Reposo | Aplicación RTOS sin sleep explícito en Core/Proyecto; no se deduce su consumo | P3 ahora usa esperas activas | Retirar WFI no resolvió la reconexión informada; no se lo presenta como causa confirmada |
| Herramientas | OpenOCD externo, stlink-dap, dapdirect_swd, stm32f1x | Misma instalación y driver/transporte/target | Rutas de ejecutables y st_scripts iguales en las dos configuraciones locales |
| Sesión GDB | GDB Hardware Debugging, 127.0.0.1:3333, reset halt, mismo ELF para imagen/símbolos | Mismo flujo, más macros P3 | Diferencias de nombre/ELF corresponden al proyecto; no se encontró dependencia de otro servidor |
| Velocidad SWD | 1000 kHz | 100 kHz tras diagnóstico | Ya fallaron ambos BAT con arranque Flash; no demuestra que la velocidad sea la causa |

## Cambio aplicado

En Software/firmware/bench/p3/p3_target.c se sustituye AFIO_MAPR_SWJ_CFG_JTAGDISABLE por AFIO_MAPR_SWJ_CFG_RESET. El remapeo TIM2 sigue siendo partial remap 2, ahora expresado con su constante del proveedor. Se enmascara el campo SWJ antes de escribirlo porque su lectura no se usa para preservar configuración. Esto coincide con la política de depuración de HAL_MspInit de Obligatorio.

Según RM0008, el valor anterior mantiene SWD habilitado: no sería correcto afirmar que P3 apagaba ambos puertos ni que esta comparación demuestra la causa. Full SWJ elimina una diferencia que no necesita el banco y permite una comprobación acotada. HSE, temporización y commissioning permanecen iguales.

## Evidencia y próximo diagnóstico

Tras retirar WFI, el usuario obtuvo matched para .isr_vector y .text, pero al volver a BOOT0=0 reapareció init mode failed; ST-Link V2J46S7 y tensión reportada 3.260226 V. Esto descarta declarar resuelta la incidencia por ese cambio. No mide las condiciones eléctricas ni localiza una instrucción culpable.

La imagen nueva con full SWJ compiló en CubeIDE sin errores/advertencias y en build portable con Werror. El desensamblado CubeIDE confirma borrado del campo SWJ y remapeo 0x200 antes de escribir MAPR. Ambos ELF continúan sin WFI/WFE y con mailbox en 0x20000000. Hashes y comparación de fuentes en [evidencia](../../tests/results/p3-swj-full-20261111.json). No se repitieron suites del protocolo sin cambios en esas fuentes.

Siguiente intento guiado: recuperar con BOOT0=1/BOOT1=0 y única alimentación del ST-Link; compilar/cargar P3_Debug y obtener matched del ELF nuevo. Drivers y fuente DALI apagados. La reconexión normal se evaluará después de esa evidencia. Si sigue fallando, mantener acceso por ROM y detener antes de board_init para observar relojes y escritura MAPR sin volver a modificar varias condiciones a la vez. Sin borrar toda la Flash, modificar RDP ni actualizar el programador por inferencia.

Referencias locales consultadas: Obligatorio Core/Src/main.c (arranque_asegurar_hsi y SystemClock_Config), Core/Src/stm32f1xx_hal_msp.c (HAL_MspInit), startup/system, herramientas OpenOCD y perfil GDB. La revisión histórica docs/pruebas/10-revision-depuracion.md explica que su anterior sospecha de falla HSI resultó prematura por sesiones distintas; no se adopta como diagnóstico de este caso.

Fuente del modo SWJ: [ST RM0008, manual de referencia](https://community.st.com/ysqtg83639/attachments/ysqtg83639/stm32-mcu-products-forum/80598/1/13902_STM32_ReferenceManual_11.pdf).