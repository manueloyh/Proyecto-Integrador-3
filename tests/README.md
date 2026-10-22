# Matriz de verificación

| Requisito | Procedimiento | Evidencia | Resultado |
|---|---|---|---|
| Fuentes coherentes | tools/verify_hardware.py | Reporte inicial | Ejecutado sobre archivos |
| Alimentación/montaje/limitador | T-HW-01 | Capturas y medidas de placa real | Pendiente |
| Digital/ADC/local | T-IN-01 | Señales, ADC y eventos | Pendiente |
| UART/parser/mapeo | T-UART-01 | Vectores PC y log serial | Pendiente |
| DALI TX/RX y jitter | T-DALI-01 | Osciloscopio/analizador y FSM | Pendiente |
| KNX/gear/retorno/concurrencia/reset | T-E2E-01 | KNX/UART/DALI correlacionados | Pendiente |

Los dos vectores XML se preservan como fixtures; no se declara que hayan pasado por un parser aún inexistente. No hay pruebas unitarias del gateway implementadas. Las pruebas HIL requieren hardware y no corren en un runner común.
