# Ensayo real RX/TX — 2026-10-22

Estado: preparación; RX y TX todavía no ejecutados en esta sesión.

## Base verificada

- Rama local: `main`; commit `130f46f2cec2aebb0b0cb9505930eaf65299f5e7`.
- Python 3.13.15 y XKNX 3.20.0 comprobados con el ejecutable de `.venv` del repositorio.
- Los scripts y módulos Python de main no se modifican para este ensayo.
- Interfaz prevista: tunneling UDP `127.0.0.1:3671`, IA esperada `1.0.255`.
- Topología histórica a confirmar visualmente: D4 CH4, comando `0/0/2`, feedback `0/0/3`; D7 CH2 desvinculado. ETS y otros clientes Python cerrados durante el ensayo.

## Registro de observaciones

| Comprobación | Estado actual | Evidencia |
|---|---|---|
| Entorno y commit | Verificado | Inspección local del asistente |
| KNX Virtual abierto/proyecto cargado; ETS cerrado | Pendiente | Confirmación del usuario |
| RX conecta y muestra IA | Pendiente | `rx.log` |
| RX ON D4 CH4 → TP/KVT | Pendiente | `rx.log` y acción del usuario |
| RX OFF D4 CH4 → TP/KVT | Pendiente | `rx.log` y acción del usuario |
| RX secuencias y repetición | Pendiente | `rx.log` |
| RX cierra con Ctrl+C | Pendiente | Consola, contadores y fin del proceso |
| TX_REQ histórico seq=2A | Pendiente | `tx.log` |
| TX_CON seq=2A, status=00 | Pendiente | `tx.log` y contadores |
| Tracer recibe feedback 0/0/3 en D4/AL | Pendiente | Observación del usuario |
| Feedback D4 ON | Pendiente | Estado inicial/final observado por el usuario |
| D7 CH2 sigue desvinculado | Pendiente | Observación del usuario; no se infiere de Python |
| TX cierra sin errores | Pendiente | Consola, contadores y fin del proceso |

## Comandos desde KNXBridge

RX (listener; terminar con Ctrl+C antes de iniciar TX):

```powershell
.venv/Scripts/python.exe -B -u knx_transceiver_rx_test.py 2>&1 | Tee-Object -FilePath validation/2026-10-22-main-130f46f/rx.log
```

TX (envía un único feedback ON y finaliza):

```powershell
.venv/Scripts/python.exe -B -u knx_transceiver_tx_test.py 2>&1 | Tee-Object -FilePath validation/2026-10-22-main-130f46f/tx.log
```

Los nombres se reservan para la primera ejecución; si se repite un ensayo, conservar su log anterior y usar un sufijo nuevo. `-u` evita buffering de consola. Los logs incluyen stderr y stdout; advertencias/excepciones se conservan.

## Criterios esperados, no resultados observados

RX ON de D4 CH4: `TYPE=01`, payload TP `BC 10 01 00 02 E1 00 81 30`.
RX OFF: `TYPE=01`, payload TP `BC 10 01 00 02 E1 00 80 31`.
El SEQ RX aumenta módulo 256 para las indicaciones válidas, incluidas otras que pudieran circular. No exigir que ON use SEQ=00 si antes llegaron otros telegramas.

TX_REQ histórico: `A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B`.
TX_CON positivo esperado: `A5 5A 01 03 2A 01 00 00 B7 CD`.

El script TX actual solo cubre ON. Si el feedback ya está ON antes de ejecutarlo, registrar que se mantiene y comprobar la recepción en Tracer; no atribuir una transición que no se observó. Una prueba OFF del adaptador se planifica aparte si se necesita.

Si hay fallo o timeout, conservar el log y detener la secuencia para diagnosticar. `01`/`02` no son éxito nominal. Una prueba negativa solo será exitosa si se provocó deliberadamente y se verificó el rechazo esperado.

## Alcance

Una coincidencia en consola verifica la ruta correspondiente y la confirmación local de enlace; Tracer y D4 aportan evidencia de recepción/estado virtual por separado. No se prueba UART física, STM32 real, DALI ni flujo eléctrico TP1. Este ensayo directo del transceiver tampoco valida el enlace de bytes en memoria en vivo.

## Resultados y conclusión

Pendientes de ejecución y de observaciones del usuario. No se atribuye una nueva validación experimental hasta completar este registro.
