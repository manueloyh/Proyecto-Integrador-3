# Entrega del núcleo C V1 — 09/11/2026

Base: `b805659` (arquitectura V1). Implementación de capas portables, sin cambios
en esquemas, PCB, fuentes originales Core/HAL, `.ioc`, linker ni Python KNXBridge.

## Implementado

Diez módulos C11: brillo, entradas, Gateway, DALIProtocol, KVT, TP KNX, mapping,
pendientes DALI, sesión lógica e ingreso host con compuerta. Configuración de
ejemplo deliberadamente deshabilitada, runner nativo, fixtures y paso CI GCC.
Guías de API, continuación y preparación para dos esclavos.

Esto entrega partes de F2/F3 y piezas de F5/F6. No equivale a completar esas fases:
la aceptación integral del manager, publicador y transporte sigue pendiente.
No se añadió kernel FreeRTOS ni se creó un ELF operativo del gateway.

## Comprobado localmente

| Comprobación | Resultado observado |
|---|---|
| Suite C nativa, Zig 0.13.0 / Clang 18.1.6, Windows x64, optimización O2 | 50750 checks, sin fallos |
| Compilación de diez módulos, ARM GCC 13.3.1, Cortex-M3/Thumb | OK, warnings tratados como errores |
| Seis tests Python de vectores KVT documentados | OK |
| Verificación documental hardware | 55 componentes, 135 pads, cuatro hojas, exportaciones vigentes |
| Build de referencia PWM, ARM GCC 13.3.1 | OK; text 8044 B, data 12 B, bss 1644 B |
| Ejecución en MCU, esclavos, medición de reloj/jitter y RTOS | No realizadas |
| Workflow remoto de CI | No ejecutado en esta entrega local |

El número de checks incluye 50000 comprobaciones de límite del parser durante
una secuencia de basura determinista; no son 50750 casos de uso independientes.
La cadena de dos equipos usa observaciones inyectadas y direcciones sintéticas,
no equipos reales. El build PWM sigue siendo PWM, no utiliza los módulos App.

## Reproducibilidad

La comprobación final detectó una comparación redundante de enum (`b < LOW`) que
Clang aceptaba pero ARM GCC rechazaba con `-Werror=type-limits`. Se corrigió la
validación a un único límite superior tras conversión unsigned, que también
rechaza valores negativos. Se repitieron las suites nativa y ARM después del cambio.

Comandos y requisitos en [README firmware](../../firmware/stm32/README.md) y
[tests C](../../tests/firmware/README.md). El runner no instala herramientas ni
programa hardware. Genera ejecutable y reporte con hashes en `build/firmware-core/`.
Se usó un compilador nativo aislado en la carpeta de trabajo, sin incorporarlo al
repositorio ni modificar el entorno global del sistema.

## Límites y siguiente entrega

`dali_pending` no implementa el ejecutor físico, guardas, fade, init o reintentos;
`host_session` no define wire READY/ERROR. La codificación de semibits DALI es
offline: no hay decoder backward ni temporización de GPIO. Falta integrar Tasks,
colas/créditos, drivers, publicación/confirmación KNX y configuración real.

Seguir [continuación V1](../firmware/continuacion-v1.md). B1–B6 permanecen abiertos;
ningún test de PC los cierra. Para campaña con esclavos usar
[puesta en marcha](../firmware/puesta-en-marcha-dos-esclavos.md).
