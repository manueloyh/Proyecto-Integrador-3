# Arquitectura prevista

`KNX Virtual ↔ KNXnet/IP ↔ PC/Python ↔ UART ↔ STM32 ↔ PHY DALI ↔ gear DALI`, más `entradas locales → STM32 → DALI`.

PC gestiona transporte, adaptación de representación, conexión serial, registros y UI de estados. STM32 interpreta KNX, mapea, arbitra local/remoto, controla transacciones y produce estados. Una orden enviada no es un estado confirmado.

Estado Python incorporado: `KNXBridge/` implementa KVT v1, parser incremental, conversión TP/cEMI, RX/TX y enlace host en memoria; ver [ADR 0003](../decisions/0003-integracion-knxbridge-kvt.md). No prueba UART física ni firmware integrado.

Módulos previstos de firmware: board, inputs, host_transport/parser, knx, mapping/control, dali_service/phy, state y diagnostics. Son módulos planificados; el código existente sigue siendo la prueba PA8.

Cuatro tareas de aplicación propuestas: DaliService (prioridad relativa 4, stack 1536 B), HostLink (3, 1536 B), Control (2, 1536 B), Inputs (2, 768 B), más Idle (512 B). Un único propietario del bus; colas acotadas, buffers con dueño definido, rechazo explícito ante saturación y coalescencia controlada de niveles pendientes. Presupuesto inicial 14272 B RAM, no una medición. C8: 64 KiB Flash/20 KiB SRAM.

PA8/TIM1_CH1 para generación temporal; PB10/EXTI con timestamps o TIM2_CH3 remapeado para captura. Evaluar DMA, clocks, ventanas y recursos antes de fijar implementación. ISR corta, notificaciones `FromISR` sólo a prioridades permitidas; nunca semibits mediante tick o `vTaskDelay`. Medir jitter bajo carga.

Control conserva estado deseado, enviado, confirmado/desconocido. Arbitraje candidato: FIFO por evento estable, último valor absoluto admitido por destino y toma de control analógica para evitar que un reóstato anule continuamente órdenes remotas. El detalle se acuerda antes de implementar.

MVP: un gear direccionado, ON/OFF, nivel, entradas, retorno de estado y recuperación. Grupos/escenas/commissioning/persistencia son ampliaciones. Consultar diagnóstico y ADR para presupuesto, límites y decisiones abiertas.

## Evidencia incorporada

La incorporación documental de `68ac692` recuperó descripción KVT y vectores sin las fuentes Python. Esa evidencia se conserva; la incorporación posterior de `KNXBridge/` agrega las fuentes y su regresión de software (ADR 0003 y bitácora activa). Los ensayos históricos KNX Virtual→XKNX→cEMI→TP→KVT no prueban UART física ni sustituyen la validación experimental del adaptador actual; retorno y contrato operacional embebido siguen pendientes.
