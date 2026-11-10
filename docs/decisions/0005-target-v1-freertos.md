# ADR 0005 — Target V1 separado y backend CMSIS

Fecha: 2026-11-09. Estado: implementado, compilado; pendiente de HIL.

El usuario autorizó continuar toda la implementación no controvertida y mantener
el contrato READY/ERROR pendiente. Se preserva la aplicación PWM y su build como
referencia. Se agrega un target V1 independiente con FreeRTOS Kernel V11.1.0,
port GCC Cortex-M3, memoria estática, cuatro tareas y tres colas de arquitectura V1.

La capa de placa usa CMSIS/registros, sin enlazar HAL. Mantiene la asignación de
pines/timers/DMA y no regenera `.ioc`; TIM4 se reserva, sin tick HAL porque este
target no usa HAL. FreeRTOS posee SysTick. Esto evita mezclar callbacks/handlers
de la prueba PWM con los del gateway nuevo. No modifica esquemas ni cableado.

El build verifica procedencia del kernel, crea un linker derivado (heap 0, MSP
1536 B), exige margen de RAM y no programa hardware. Los defaults inhiben bus y
canales sin datos de banco. Un segundo build habilita fixtures ficticios solo
para comprobar enlace/memoria, sin generar HEX/BIN y prohibido para programación.

Se implementan manager DALI asíncrono, parser backward, perfil temporal explícito,
publicación KNX y TX_CON. El puerto lógico C se concilia con HostSession Python
de `5444b9c`; no se asigna payload a KVT 04/05 ni se abre la compuerta en el target.

Las capturas/temporización/DMA y la orquestación RTOS no están probadas en MCU.
Las pruebas del núcleo usan reloj y bus inyectados. Ver [target V1](../firmware/target-v1.md)
y [reporte de esta etapa](../reports/target-v1-20261109.md). Esta decisión no cierra
B1–B6 ni certifica DALI/KNX o seguridad eléctrica.
