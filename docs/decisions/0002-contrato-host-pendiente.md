# ADR 0002: contrato KNX, interfaz host y framing UART

## Actualización de integración — 2026-10-22

Ver [ADR 0003](0003-integracion-knxbridge-kvt.md): el software Python incorporado ya usa KVT v1 y TP lógico completo. Este ADR queda parcialmente superado para esa capa; UART física, contrato de errores hacia firmware e integración embebida siguen pendientes. El texto original se conserva a continuación como registro histórico.

## Texto original (histórico)

Estado: pendiente de decisión con el equipo. No hay protocolo definitivo implementado.

Separar representación KNX, servicios de interfaz host y delimitación/integridad UART. Comparar cEMI, representación de telegrama KNX con servicios propios acotados y un subconjunto documentado de interfaz NCN5121. La preferencia histórica posterior a la guía es estudiar NCN5121; no existe evidencia de un emulador compatible.

La decisión debe cerrar campos/endianness, receive/send/confirm/error, longitudes, versión, IDs, ACK/duplicados, errores, reconexión, baud/paridad, framing/escape, algoritmo de integridad completo y vectores. COBS/SLIP son opciones a comparar, no decisiones tomadas.

Vectores existentes: ON `2900BCE010010001010081`, OFF `2900BCE010010001010080`. Ambos son `L_Data.ind` recibidos. No se reutilizan literalmente como solicitudes de envío.

Dependencia física: J7 sólo RX. Estudiar PA2/USART2_TX y adaptador de 3,3 V; no cablear ni considerar aprobado el retorno por el hecho de tener ese pin libre.
