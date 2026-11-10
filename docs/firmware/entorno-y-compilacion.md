# Entorno, compilación y depuración

> Para implementar el gateway, usar la [arquitectura V1](../architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md). Este documento describe el build de la prueba PWM recibida; agregar FreeRTOS y fuentes nuevas requiere actualizar y verificar el build portable.

Desde el 09/11/2026 existe además un [núcleo V1 portable](../../firmware/stm32/README.md)
con pruebas nativas (`python tools/test_firmware_core.py --cc gcc`) y compilación
aislada ARM (`--arm --cc arm-none-eabi-gcc`). No está enlazado a este build PWM.
Continuación e integración: [plan de trabajo](continuacion-v1.md).

También existe el [target V1 CMSIS/FreeRTOS](target-v1.md), con build propio
`python tools/build_firmware_v1.py`, separado del `.ioc`/HAL/PWM de este documento.

## Fuente recibida

`firmware/stm32` conserva Core, Drivers, `.ioc`, linker y metadatos CubeIDE. CubeMX 6.15.0 y STM32Cube FW_F1 V1.8.7 figuran en el `.ioc`. No se regeneró código ni se agregaron tareas FreeRTOS. Los makefiles Debug originales tienen rutas personales y quedan en los materiales históricos excluidos, no en el build compartido.

La aplicación usa HSI 8 MHz sin PLL, TIM1 PSC=59/ARR=999, PA8 PWM 50 % continuo por defecto. El comentario de 1200 Hz contradice los 133,33 Hz nominales calculados. No se corrigió comportamiento por inferencia. Antes de conectarlo al PHY, revisar régimen de ensayo y medir reloj/salida con el procedimiento acordado.

## Build portable

Requisitos: Python 3.11+ (sin paquetes adicionales) y GNU Arm Embedded GCC; se verificó con GNU Tools for STM32 13.3.1. Resolver el directorio que contiene `arm-none-eabi-gcc`, `size` y `objcopy` desde la instalación local. Definir `ARM_GCC_BIN` con ese directorio o añadirlo a PATH; no guardar la ruta personal en archivos del repo.

```powershell
# ARM_GCC_BIN se establece en el entorno local de cada integrante.
python tools/build_firmware.py
python tools/verify_hardware.py
```

Genera ELF/HEX/BIN/mapa, uso de memoria y `build-report.json` bajo `build/stm32/`, ignorado por Git. Es un build Debug `-O0` con linker C8 (64 KiB Flash, 20 KiB RAM) y las fuentes compiladas por el proyecto recibido. No promete igualdad binaria con el ELF histórico.

También se puede importar `firmware/stm32` en STM32CubeIDE como proyecto existente, comprobando las rutas/versión del toolchain antes de compilar. No aceptar migración/regeneración automática sin revisar su diff.

## VS Code

Abrir la raíz `Proyecto Integrador 3`. Seleccionar intérprete Python 3.11+ (la tarea usa `python.defaultInterpreterPath`) y configurar ARM_GCC_BIN en el entorno que hereda VS Code. Extensiones recomendadas en `.vscode/extensions.json`; las tareas permiten verificar y compilar. No se fija un `launch.json` hasta comprobar la conexión real de ST-Link y alimentación. La depuración de esta aplicación se hace por SWD en el módulo Bluepill; J5 no sirve como enlace de programación/datos.

## Banco pendiente

Programar por ST-Link/SWD exige coordinar alimentación/JP7, identificar MCU real y usar el procedimiento de banco. Esta etapa sólo compiló: no conectó/programó una placa ni verificó su frecuencia eléctricamente. No se ejecutan esas acciones desde CI.
