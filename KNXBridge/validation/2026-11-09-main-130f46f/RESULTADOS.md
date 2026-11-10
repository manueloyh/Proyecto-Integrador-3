# Ensayo RX repetido y cierre — 2026-11-09

Estado: captura real validada de cuatro ciclos RX ON/OFF, ocho frames con SEQ 00–07 y cierre con contadores finales; intervalos no medidos. El procedimiento previsto de cinco ciclos a dos segundos no se siguió exactamente.

## Base

- main local: 130f46f2cec2aebb0b0cb9505930eaf65299f5e7, con cambios locales anteriores en documentación, script TX ON/OFF y dos regresiones TX.
- Última suite ejecutada el 2026-11-05: 156 pruebas, OK; no se repitió al preparar esta sesión sin cambios de código.
- RX ON/OFF y TX feedback ON/OFF ya observados el 2026-11-05; ver registro anterior. El listener RX permanece sin cambios.
- Objetivo actual: cinco ciclos manuales ON/OFF de D4 CH4, continuidad de secuencias y evidencia de contadores al cerrar.

## Procedimiento previsto antes del ensayo

Mantener KNX Virtual abierto, ETS cerrado y sin otros clientes KNX. Desde KNXBridge:

```powershell
Start-Transcript -Path "validation\2026-11-09-main-130f46f\rx-ciclos-01.txt" -NoClobber
.\.venv\Scripts\python.exe -B -u knx_transceiver_rx_test.py
```

Comprobar conexión con IA 1.0.255 y que el listener permanece esperando. En D4 CH4 accionar ON, OFF, ON, OFF, ON, OFF, ON, OFF, ON, OFF, con dos segundos entre acciones. No accionar otros canales. No se usa pipeline Tee-Object en este intento para observar directamente el cierre en consola.

Pulsar Ctrl+C una sola vez, esperar al cierre y al prompt; después:

```powershell
Stop-Transcript
```

Compartir salida de consola y contadores RX. Si aparece un error o el cierre no termina, conservar la salida y no asumir éxito.

## Criterios esperados, no resultados medidos

- Diez indicaciones del canal objetivo: origen 1.0.1, destino 0/0/2, APDU 00 81 / 00 80 alternadas.
- CRC KVT, longitud y check TP válidos en cada frame.
- SEQ consecutivo módulo 256 entre todas las indicaciones entregadas; si no hay otro tráfico, se espera 00 a 09. Otros telegramas se identifican antes de atribuir huecos al canal objetivo.
- Sin otro tráfico, RX delivered=10; rejected=0, dropped=0 y output_errors=0. Contar y explicar cualquier tráfico adicional o discrepancia; no presuponer pérdida por el único hecho de un total distinto.
- Contadores finales y Programa finalizado visibles tras Ctrl+C. El mensaje de cierre no prueba por sí solo todos los recursos internos, pero aporta evidencia faltante en el ensayo anterior.

No es una prueba bajo carga ni de UART, STM32, READY o DALI físicos. Tracer OFF sigue pendiente de captura en el registro anterior. No se inició un cliente KNX desde el asistente.

## Resultado observado — cuatro ciclos con intervalos no medidos

El usuario indicó que hizo varias mediciones y no respetó los intervalos de dos segundos. La salida aportada documenta una ejecución con ocho frames: cuatro ON y cuatro OFF alternados de D4 CH4. No se extrapolan resultados a otras ejecuciones no aportadas.

- Origen 1.0.1, destino 0/0/2, TYPE=01, SEQ 00–07 consecutivos.
- ON TP BC 10 01 00 02 E1 00 81 30; OFF TP BC 10 01 00 02 E1 00 80 31.
- parse_host_frame y validate_tp_frame ejecutados offline sobre los ocho frames: 8/8 aceptados, CRC KVT, longitud y check TP válidos; alternancia y secuencias comprobadas.
- Contadores compartidos: delivered=8, rejected=0, dropped=0, output_errors=0. Coinciden las ocho entregas contadas con las ocho líneas KVT de la captura.
- Al final aparecen RX: RxCounters(...) y Programa finalizado., seguidos del prompt. Es evidencia del cierre del listener por la ruta observada de cancelación/stop; no prueba exhaustiva de ausencia de recursos residuales.

Evidencia preservada: rx-salida-compartida-extracto.txt (extracto identificado de la consola aportada por el usuario, no log automático completo) y rx-validacion-offline.json (resultado de validación). El archivo rx-ciclos-01.txt de Start-Transcript no contiene la salida de Python: conserva encabezado, comando, avisos The pipeline has been stopped. y cierre de transcript. Se mantiene íntegro; esos avisos no sustituyen la evidencia del cierre aportada en consola.

La diferencia entre los diez eventos previstos y los ocho recibidos no se clasifica como pérdida: no se contó de forma independiente el total de pulsaciones emitidas ni se siguió exactamente el procedimiento. No hay huecos entre los SEQ locales observados, pero ese contador no detecta por sí solo tráfico perdido antes de llegar al adaptador. Sin timestamps por evento, no se obtiene frecuencia, latencia o rendimiento bajo carga. El ensayo es funcional repetido con cuatro ciclos visibles; no se requiere repetir únicamente por no respetar dos segundos.

Sin cambios de código ni repetición de la suite de 156 pruebas. UART/STM32/DALI físicos y READY siguen pendientes.
