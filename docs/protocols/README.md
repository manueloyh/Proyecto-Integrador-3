# Protocolos

El software Python incorporado usa **KVT v1** con TP lógico completo como payload. Ver [ADR 0003](../decisions/0003-integracion-knxbridge-kvt.md), [contexto y vectores](../../Software/python/KNXBridge/SmartHomeBridge_Contexto_Completo.md) y [bitácora](../../Software/python/KNXBridge/BITACORA.md).

El [ADR 0002](../decisions/0002-contrato-host-pendiente.md) conserva el análisis histórico. Siguen pendientes UART física, dimensionamiento embebido, contrato de errores locales hacia STM32 e integración del firmware; el enlace en memoria no demuestra flow control físico.

Mantener separados representación KNX, servicios host y framing. Captura `tests/fixtures/prueba.xml`: dos indicaciones CommonEmi ON/OFF; no son evidencia STM32/DALI ni solicitudes de transmisión. No se acredita compatibilidad NCN5121.

El [formato recuperado y sus vectores](kvt-v1-recuperado.md), las [capturas documentadas](../../tests/fixtures/kvt-v1/documented-vectors.json) y sus pruebas en `tests/unit/` se conservan como evidencia independiente de las pruebas del software activo.
