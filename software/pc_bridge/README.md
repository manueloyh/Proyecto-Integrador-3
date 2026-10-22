# Puente de PC

La implementación activa está en [KNXBridge](../../KNXBridge/README.md). Incluye KVT v1, parser incremental, conversores cEMI/TP, transceiver XKNX RX/TX y enlace host en memoria. Ver [ADR 0003](../../docs/decisions/0003-integracion-knxbridge-kvt.md), que actualiza el estado anterior del ADR 0002 para el software Python.

El mapeo funcional KNX↔DALI permanece en STM32. UART física, retorno MCU→PC, contrato de errores locales con el firmware e integración real siguen pendientes. Las fuentes se mantienen en una sola ubicación; esta carpeta enlaza a ellas.

La incorporación documental previa registró que faltaban cinco scripts; esa limitación de recepción queda superada al incorporar las fuentes actuales. Se conserva la [bitácora recuperada](../../resources/archive/import-20261022/bitacora-knx-python.md) y la [evidencia KVT](../../docs/protocols/kvt-v1-recuperado.md), sin presentar las pruebas documentales como ensayos reales del adaptador.
