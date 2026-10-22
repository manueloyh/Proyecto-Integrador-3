# Matriz de verificación

| Requisito | Procedimiento | Evidencia | Resultado |
|---|---|---|---|
| Fuentes coherentes | tools/verify_hardware.py | Reporte inicial | Ejecutado sobre archivos |
| Vectores KVT documentados | tests/unit/test_kvt_documented_vectors.py | Tres frames, checks KNX, CRC y corrupción | 6 tests offline correctos |
| Alimentación/montaje/limitador | T-HW-01 | Capturas y medidas de placa real | Pendiente |
| Digital/ADC/local | T-IN-01 | Señales, ADC y eventos | Pendiente |
| UART/parser/mapeo | T-UART-01 | Vectores PC y log serial | Pendiente |
| DALI TX/RX y jitter | T-DALI-01 | Osciloscopio/analizador y FSM | Pendiente |
| KNX/gear/retorno/concurrencia/reset | T-E2E-01 | KNX/UART/DALI correlacionados | Pendiente |

Los vectores XML y KVT se preservan con procedencia. Los seis tests añadidos verifican aritmética y campos de ejemplos documentados; no se declara que hayan pasado por el parser original, cuyas fuentes no se recuperaron. No hay pruebas del gateway completo. Las pruebas HIL requieren hardware y no corren en un runner común.
