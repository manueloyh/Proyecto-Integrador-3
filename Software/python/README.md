# Software de PC

El puente enlaza KNX Virtual con el firmware STM32 a través de una ESP32. La PC convierte el formato del telegrama y mantiene la sesión. El firmware STM32 realiza el mapping y el control DALI.

| Archivo o módulo | Responsabilidad |
| --- | --- |
| [knx_serial_bridge.py](knx_serial_bridge.py) | Entrada del programa. Abre el puente, espera READY y admite captura de diagnóstico. |
| [esp32_transport.py](esp32_transport.py) | Transporte serie USB, turnos y correlación de respuestas. |
| [esp32_bridge_wire.py](esp32_bridge_wire.py) | Codificación SB v1 compartida con MicroPython. |
| [esp32_bridge_probe.py](esp32_bridge_probe.py) | Verificación separada del USB y del enlace a la STM32. |
| [KNXBridge](KNXBridge/README.md) | Adaptador XKNX, conversión cEMI/TP, KVT, sesión y pruebas Python. |

[Operación y reinstalación](../../docs/firmware/knx-virtual-serial.md) · [Firmware del puente ESP32](../firmware/esp32_bridge/README.md) · [Índice de documentación](../../docs/README.md)
