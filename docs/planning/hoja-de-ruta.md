# Hoja de ruta

1. Base local trazable y lectura de esquemas: este repositorio; revisión técnica del equipo pendiente.
2. Reproducir firmware recibido y resolver discrepancia de reloj PA8 mediante medición antes de usarlo como referencia DALI.
3. Recuperar scripts PC descritos en bitácora y completar contrato operacional sobre KVT v1 documentado; resolver retorno físico, mapeo y arbitraje (ADR 0002).
4. Identificar placa/MPN y puesta en marcha eléctrica con procedimiento y límites definidos.
5. FreeRTOS y entradas; comprobar memoria, debounce, filtrado e histéresis.
6. TX/RX DALI, Manchester, consultas y timeouts con gear real e instrumentos.
7. Puente PC/KNX y parser STM32 según contrato aprobado.
8. Integración concurrente, recuperación y demostración repetible con evidencia.

Roles actuales y fecha real de entrega por confirmar. Gantt histórico no acredita avance. La aceptación de cada hito requiere evidencia; no se considera terminado por existir un archivo o haber compilado.

Bloqueos abiertos: MPN de transistores, orientación D3/CPL Q4, borneras/sockets, retorno PA2, contrato UART, curva nivel KNX→DALI y política ON/estado. Ninguno se resolvió mediante cambios automáticos de fabricación.

Actualización 11/11/2026: usuario dispone de dos LCM-40DA y LEDs de 24 W. Se ensayó un LCM con LED desconectado, completando asignación 0→1→0, retención y recuperación; [cierre](../reports/cierre-sesion-20261111.md). A queda en 0; B y coexistencia pendientes. La fuente/PHY funcionales en este banco no acreditan sus límites eléctricos/térmicos ni fabricación. Osciloscopio al compañero; LED y potencia continua pendientes. Precios/stock históricos no son datos actuales.
