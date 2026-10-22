# Interfaz KNX de PC

La bitácora documenta desarrollo previo en otra máquina: KNX Virtual/XKNX, captura raw cEMI, conversión a KNX TP y encapsulado KVT v1. Hay avance documentado, pero **los cinco archivos Python de esa implementación no fueron recuperados**.

Archivos a recuperar: knx_test.py, knx_cemi_test.py, host_protocol_test.py, host_protocol.py y knx_bridge_rx_test.py. No se sustituyeron por código nuevo bajo sus nombres. Python 3.13.15 y xknx 3.20.0 son versiones mencionadas por la fuente, no instalaciones verificadas aquí.

Ver `docs/protocols/kvt-v1-recuperado.md`, ADR 0002 y fixtures KVT. Tests verifican aritmética/coherencia documental, no el puente original ni conexión KNXnet/IP actual.

PC transporta KNXnet/IP, adapta cEMI↔TP y KVT, futura UART, reconexión y logs. STM32 interpreta y mapea a DALI. Camino inverso, confirmaciones, topología y contrato UART operacional pendientes.
