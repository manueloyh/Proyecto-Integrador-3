# Arquitectura vigente

La especificación de entrega para firmware es [SHBRIDGE V1 — Arquitectura de sistema y contrato de implementación STM32](SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md), revisión A del 2026-11-09. Empezar por ese documento y su tabla de bloqueos antes de implementar.

Consolida dos equipos DALI sobre un bus, cuatro tareas FreeRTOS, arbitraje local/KNX, estado deseado/observado, UART/KVT, configuración, presupuestos y pruebas. [ADR 0004](../decisions/0004-arquitectura-firmware-v1.md) registra las decisiones y su alcance.

La propuesta anterior de un equipo y tareas DaliService/HostLink/Control/Inputs queda superada; se conserva en el historial Git. El firmware presente sigue siendo la prueba PWM PA8. La arquitectura nueva es un contrato de diseño, no una implementación ni una validación física.
