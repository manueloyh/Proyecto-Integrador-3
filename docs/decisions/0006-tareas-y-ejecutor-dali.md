# ADR 0006 Cuatro tareas estáticas y ejecutor DALI del banco

Fecha24/11/2026. Implementado y compilado; validación física pendiente. Complementa ADR0004 y0005. [Guía operativa](../firmware/rtos-principal.md).

Se integran Inputs, KNX, Gateway y DALI con FreeRTOS V11.1.0, creación estática y tres colas. Gateway conserva la única copia mutable del dominio. Mailboxes locales y de targets evitan perder la última edición ante saturación; eventos DALI pendientes aplican contrapresión. El snapshot de sesión vigente cierra el host aun con la cola llena.

Se adapta TIM1/DMA y TIM2 CH3 de P3; no se adopta la placa experimental con captura dual, PLL72MHz, ADC/entradas anteriores ni TX PA2. TIM2 CH4 se reserva como compare para armar RX al finalizar TX sin depender del tick. Los semibits continúan generados por hardware. Un solo Task_DALI usa los helpers P3 con esperas que ceden CPU y presupuestos acotados.

Arranque y recuperación exigen OFF observado por canal, perfil leído y fade1 confirmado. Envío rápido y consulta posterior se distinguen de actuación verificada. No se restaura automáticamente una selección después de un fallo. El costo es reservar TIM2 CH4 para el deadline DALI y mantener pendiente la asignación de recursos del enlace bidireccional PA3.

Por el montaje físico, la asignación vigente pasa a J1/PA0→B1 y J2/PA1→A0. Un único encabezado se comparte con Local_Debug. No cambia el direccionamiento KNX/DALI ni el pote. La inversión está probada en software, no aún en el dispositivo armado.

El target Gateway_Debug habilita DALI/local tras su secuencia de arranque, pero mantiene el transporte host offline. No abre READY por timeout ni por recibir bytes. El firmware completo KNX requiere implementar half duplex PA3/ESP32 y cerrar el contrato interoperable READY/ERROR. No se sustituye esa entrega por una UART TX PA2 que no sale de la PCB.
