# Firmware STM32 — entrada al desarrollo

El núcleo V1 está implementado en C11 en [App/](App/README.md), con pruebas
ejecutables en PC. Existe un **target V1 integrado y compilado, pendiente de HIL**:
[compilación, configuración y límites](../../docs/firmware/target-v1.md).
`Core/`, `.ioc`, startup, HAL y linker conservan la aplicación PWM recibida.
El build `tools/build_firmware.py` sigue produciendo esa prueba, no V1.

Para V1: `python tools/build_firmware_v1.py`, con ARM_GCC_BIN/PATH configurado.
Produce ELF/HEX/BIN y mapa bajo `build/stm32-v1/`. Por defecto bus inhibido y
canales deshabilitados; el wire READY/ERROR sigue pendiente y KNX no se habilita.

## Empezar

Desde la raíz del repositorio, con Python 3.11+ y GCC/Clang nativo:

```sh
python tools/test_firmware_core.py --cc gcc
```

En Windows también puede usarse un GCC nativo o Zig instalado por el integrante:

```powershell
python tools/test_firmware_core.py --cc C:/herramientas/zig/zig.exe --cc-arg cc
```

No se instala ni descarga ningún compilador automáticamente. `HOST_CC` admite la
ruta de un ejecutable; los argumentos adicionales van en `--cc-arg`. GNU Arm GCC
no produce programas que pueda ejecutar el PC. Para comprobar los módulos C en ARM:

```sh
python tools/test_firmware_core.py --arm --cc arm-none-eabi-gcc
```

Este último comando compila objetos, no enlaza un ELF ni valida memoria total,
FreeRTOS, periféricos o tiempos. Los resultados regenerables quedan en `build/`.

## Seguir trabajando

- [Arquitectura que gobierna V1](../../docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md).
- [Interfaces, responsabilidades y uso del núcleo](App/README.md).
- [Pasos concretos hasta integrar la placa](../../docs/firmware/continuacion-v1.md).
- [Preparación y uso cuando estén los dos esclavos](../../docs/firmware/puesta-en-marcha-dos-esclavos.md).
- [Evidencia y límites de esta entrega](../../docs/reports/nucleo-firmware-v1-20261109.md).
- [Reporte del target integrado](../../docs/reports/target-v1-20261109.md).

No conectar el PWM continuo actual al bus suponiendo que transmite DALI. Nunca
programar una placa automáticamente como parte de las pruebas del núcleo.
