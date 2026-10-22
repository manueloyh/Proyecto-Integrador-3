# Arquitectura prevista

`KNX Virtual ↔ KNXnet/IP ↔ PC/Python ↔ UART ↔ STM32 ↔ PHY DALI ↔ gear DALI`, más `entradas locales → STM32 → DALI`.

PC gestiona transporte, adaptación de representación, conexión serial, registros y UI de estados. STM32 interpreta KNX, mapea, arbitra local/remoto, controla transacciones y produce estados. Una orden enviada no es un estado confirmado.

Módulos previstos de firmware: board, inputs, host_transport/parser, knx, mapping/control, dali_service/phy, state y diagnostics. Son módulos planificados; el código existente sigue siendo la prueba PA8.

Cuatro tareas de aplicación propuestas: DaliService (prioridad relativa 4, stack 1536 B), HostLink (3, 1536 B), Control (2, 1536 B), Inputs (2, 768 B), más Idle (512 B). Un único propietario del bus; colas acotadas, buffers con dueño definido, rechazo explícito ante saturación y coalescencia controlada de niveles pendientes. Presupuesto inicial 14272 B RAM, no una medición. C8: 64 KiB Flash/20 KiB SRAM.

PA8/TIM1_CH1 para generación temporal; PB10/EXTI con timestamps o TIM2_CH3 remapeado para captura. Evaluar DMA, clocks, ventanas y recursos antes de fijar implementación. ISR corta, notificaciones `FromISR` sólo a prioridades permitidas; nunca semibits mediante tick o `vTaskDelay`. Medir jitter bajo carga.

Control conserva estado deseado, enviado, confirmado/desconocido. Arbitraje candidato: FIFO por evento estable, último valor absoluto admitido por destino y toma de control analógica para evitar que un reóstato anule continuamente órdenes remotas. El detalle se acuerda antes de implementar.

MVP: un gear direccionado, ON/OFF, nivel, entradas, retorno de estado y recuperación. Grupos/escenas/commissioning/persistencia son ampliaciones. Consultar diagnóstico y ADR para presupuesto, límites y decisiones abiertas.

## Evidencia incorporada

Bitácora reporta KNX Virtual→XKNX→cEMI→TP→KVT probado en PC, sin UART física. Se recupera descripción KVT y se recalculan vectores, pero faltan scripts originales. Adaptación PC tiene base documental concreta; retorno y contrato operacional pendientes. Ver ADR 0002 y protocolo KVT.
