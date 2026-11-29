# Cierre de sesión — 11/11/2026

**Resultado:** banco P3 funcional con un LCM-40DA aprobado en los ensayos informados. Driver A queda en **dirección corta 0**, LED desconectado. El usuario solicitó finalizar la sesión, documentar y publicar los cambios en main. No se informa apagado físico del banco sin confirmación del usuario.

## Qué se entrega

- Software/firmware/bench/p3: utilidad CMSIS STM32F103C8, HSE 8 MHz, sin tráfico al arrancar; scan, assign0/1 y verify0/1 por mailbox SWD.
- P3_Debug dentro del proyecto smarthouse_bridge existente. Originales Debug/Release/PWM conservados; no se regeneró CubeMX ni se fusionó firmware/v1-integracion-banco.
- OpenOCD externo + perfil local **GDB Hardware Debugging**, adaptado en lectura del repo Obligatorio. Finder/generador y plantilla portables; rutas y perfiles personales fuera de Git.
- TX TIM1/DMA y RX TIM2 CH3 secuencial, con inversión PB10. Full SWJ, sin WFI. La captura dual dio timestamps duplicados; se aplicó el antecedente documentado en Obligatorio y se probaron el ISR real y las trazas.
- [Guía de operación actual](../firmware/banco-p3.md), [informe físico](../../tests/results/P3-UN-DRIVER-20261111.md), evidencias JSON, plan de campaña y [bitácora](../../Software/python/KNXBridge/BITACORA.md). Fallos históricos y negativos deliberados se conservan.

## Resultados de banco

El usuario ejecutó las pruebas y aportó sus salidas GDB. Scan completo, diez respuestas en 0, negativo en dirección 1 y recuperación sin reset; programación 0→1, diez respuestas y retención tras corte; programación 1→0 y retención final; negativo de bus sin alimentación y recuperación sin reset. Operaciones finales: run_id=11, DONE/OK, diez respuestas, errores RX/DMA=0.

Verify1 cronometrado por el usuario: aproximadamente diez segundos frente a 9550 ms del firmware. No es calibración de oscilador. TP5/TP6: 3,3 V informados. No se aportaron oscilogramas, tensión J6 del ensayo de corte ni mediciones térmicas. La lectura de Flash=256 KiB y device_id=0x10010414 no amplió el linker de 64 KiB/20 KiB ni confirma el marcado real del MCU.

## Comprobaciones de software

Pruebas portables P3: 3008; ISR con registros simulados: 57998; Python raíz: 18; interfaz KNX: 205. Builds CubeIDE P3_Debug y portable sin errores/advertencias. Conectividad del diseño: 55 componentes, 135 pads y cuatro hojas, sin nueva aceptación de montaje/ERC/DRC por esta campaña. Las pruebas PC no sustituyen el banco. Consultar la [evidencia de cierre](../../tests/results/p3-cierre-software-20261111.json) para la verificación final y hashes. Los binarios nativos ya compilados se reejecutaron tras verificar todos sus hashes de fuentes; los builds ARM/CubeIDE sí se recompilaron. La recuperación del compilador temporal agotó espacio al extraer y se retiró solo esa extracción, sin afectar fuentes o evidencias.

## Retomar la próxima sesión

1. Preparar el segundo LCM, **B**, con todo apagado y A fuera del bus. No asumir dirección de B.
2. Usar la versión actual P3_Debug y el perfil externo, BOOT0=0/BOOT1=0. F8 solo para inicializar; luego pausa y p3_status. Las órdenes reanudan por sí mismas.
3. Scan B; asignar 1 solo si corresponde, verificar diez respuestas y después del corte. Mantener A en 0.
4. Probar ambos juntos solo después de verificar individualmente las direcciones.
5. El compañero realiza osciloscopio: TX TP7 y RX TP8 respecto de TP6, sin puentear dominios. Modelo/ajustes y capturas pendientes.
6. Preparar LED/disipador y un firmware con órdenes de iluminación para ON/OFF/dimming. Esa actuación y la aceptación térmica no se hicieron hoy.

No continuar por inercia con UART/B1, integración KNX completa o la rama productiva: son trabajos pendientes independientes. No hay publicación ni cambio de hardware autorizado por la mera existencia de un archivo; el commit/push de este cierre sí fue solicitado explícitamente.

Para cerrar físicamente: driver apagado, fuente DALI apagada, terminar debugger/BAT y retirar alimentación MCU/ST-Link; nunca cambiar cableado energizado. No se ejecutaron estas acciones desde el asistente.


## Resumen para otra sesión

La entrega de este cierre fue publicada en main en 4e90a8bec54a8844ea87366dd75953046e3522bf. El [resumen general para equipo/Codex](../../CONTINUAR.md), actualizado el 12/11/2026, reúne también el contexto KNX anterior, las correcciones, preferencias y la aclaración de los 110 V como máximo especificado en circuito abierto, no como medición del banco.
