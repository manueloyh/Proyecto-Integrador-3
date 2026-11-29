# Software de SmartHome Bridge

| Carpeta | Contenido |
| --- | --- |
| [firmware/](firmware/README.md) | STM32, ESP32 y fuentes compartidas con los ensayos DALI. |
| [python/](python/README.md) | Puente de PC, transporte serie y adaptador KNX. |

La STM32 interpreta los grupos KNX y controla el bus DALI. La ESP32 enlaza el USB de la PC con la UART de un hilo de la placa. El software Python se conecta a KNX Virtual y transporta los mensajes de aplicación.

[Guía de puesta en marcha](../docs/firmware/knx-virtual-serial.md) · [Pruebas](../tests/README.md) · [Herramientas de compilación y depuración](../tools/README.md)
