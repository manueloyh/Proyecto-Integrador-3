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

Candidato histórico de banco: LCM-40DA y LED de corriente constante, mencionado en conversacion13_10. Compra, variante real y carga no acreditadas; precios/stock históricos no son datos actuales.
