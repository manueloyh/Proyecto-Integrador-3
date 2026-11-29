# ADR 0002: KVT v1 como base documental del contrato host

> Actualización157: [ADR0007](0007-ready-error-kvt-pa3.md) cierra READY/ERROR para el perfil KVT sobre PA3; el texto de pendientes siguiente es histórico. Pruebas y límites en bitácora157.

## Actualización tras incorporar las fuentes Python — 2026-10-22

El [ADR 0003](0003-integracion-knxbridge-kvt.md) y la [bitácora activa](../../Software/python/KNXBridge/BITACORA.md) registran la implementación ahora presente en `Software/python/KNXBridge/`: KVT v1, parser incremental, conversores, RX/TX con confirmaciones y enlace de bytes en memoria. Se mantienen UART física, errores locales hacia STM32 y validación experimental del adaptador como pendientes.

El texto siguiente documenta la incorporación anterior de materiales (`68ac692`), cuando las fuentes Python aún no se habían recibido. Se conserva su evidencia, sus vectores y los límites físicos. Los puntos ya implementados en software no se consideran pendientes de reconstrucción; el estado vigente de cada capa se consulta en ADR 0003 y la bitácora activa.

## Registro histórico de la incorporación documental

Estado: diseño recuperado; aceptación operacional e implementación bidireccional pendientes. Actualización: 22/10/2026, segunda incorporación.

La bitácora `resources/archive/import-20261022/bitacora-knx-python.md` documenta una decisión posterior al expediente: Python transforma cEMI en representación KNX TP y la transporta con KVT Host Protocol v1. No emula literalmente NCN5121 ni TP-UART. La versión anterior de esta ADR sólo conocía las alternativas de septiembre y queda superada en ese punto.

Usar KVT v1 documentado como base para retomar el trabajo, conservando campos, servicios reservados y vectores. No equivale a concluir el contrato UART ni a afirmar que se recuperó un puente funcional. Las fuentes Python mencionadas no están en el ZIP; el firmware recibido es idéntico al ya importado.

[Formato, parámetros y evidencia](../protocols/kvt-v1-recuperado.md). STM32 interpreta KNX/DPT y mapea a DALI; PC adapta/transporta. UI de visualización.

## Pendientes de integración

1. Recuperar cinco scripts PC originales o acordar explícitamente una reconstrucción.
2. Payloads TX_CON/ERROR/STATUS, códigos de error, confirmaciones, timeouts, duplicados y reconexión.
3. Máximo operacional de payload, buffers, saturación, recepción parcial y resincronización.
4. Baud/paridad y retorno físico: J7 sólo RX; PA2 sigue como candidato no cableado/aprobado.
5. TP→cEMI, TX_REQ, origen efectivo en tunneling y consumidor de GA de estado.
6. Tramas extendidas, Additional Information y alcance del parser.

No completar por inferencia a partir de LENGTH de dos bytes o ejemplos de nueve bytes TP. Los tests de vectores no acreditan UART, STM32, KNXnet/IP en vivo ni DALI físico.
