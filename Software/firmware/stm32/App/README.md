# Firmware principal

Gateway_Debug integra cuatro tareas estáticas: Inputs, KNX, Gateway y DALI. Domain/Protocol y los servicios portables conservan las decisiones de selección/progresivo/KNX relativo; Platform/STM32F103 contiene el backend ADC/TIM1/DMA/TIM2. FreeRTOS y su licencia están fijados en Middlewares/FreeRTOS/UPSTREAM.json.

Gateway tiene un único dueño. Se intercambian mensajes y snapshots; no se transmiten structs C por el enlace. Envío y observación DALI son estados diferentes. Las GAs son A2/14/3 y B6/7/8 bajo0/0. El transporte PA3/ESP32 y READY/ERROR están pendientes; el puerto físico host permanece offline.

Asignación vigente141: J1/PA0 selecciona B1, J2/PA1 selecciona A0; J3/PA4 es el pote común. No intercambiar GAs ni direcciones DALI. Local_Debug comparte la misma asignación.

[Guía RTOS y ensayo pendiente](../../../../docs/firmware/rtos-principal.md), [núcleo portable](../../../../docs/firmware/nucleo-principal.md), [ADR0005](../../../../docs/decisions/0005-control-local-por-seleccion.md), [ADR0006](../../../../docs/decisions/0006-tareas-y-ejecutor-dali.md).

Compilado con ARM GCC y CubeIDE; lógica y backend probados con dobles. Esto no acredita el nuevo target en placa ni la integración KNX física. P3_Debug y Local_Debug permanecen como referencias.
