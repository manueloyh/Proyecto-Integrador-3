# STM32F103

Importar esta carpeta como proyecto existente en STM32CubeIDE. La guía
de [puesta en marcha](../../../docs/firmware/knx-virtual-serial.md) explica
cómo generar el ELF y cargarlo con OpenOCD.

| Carpeta | Contenido |
| --- | --- |
| [App/](App/README.md) | Lógica del gateway, protocolos, servicios y tareas. |
| [Platform/STM32F103/](Platform/STM32F103/) | Reloj, interrupciones, periféricos, UART PA3 y configuración FreeRTOS. |
| [Core/](Core/) | Arranque y fuentes del proyecto CubeIDE. |
| [Drivers/](Drivers/) | CMSIS y HAL de STMicroelectronics. |
| [Middlewares/FreeRTOS/](Middlewares/FreeRTOS/README.md) | Kernel FreeRTOS y registro de procedencia. |
| [../bench/p3/](../bench/p3/) | Fuentes enlazadas de los perfiles de banco y componentes DALI compartidos. |

Gateway_Debug integra el prototipo. Local_Debug prueba los mandos y DALI sin PC. P3_Debug permite verificar y comisionar los drivers en banco.
