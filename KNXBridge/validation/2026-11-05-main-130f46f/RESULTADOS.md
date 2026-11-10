# Ensayo real RX/TX — 2026-11-05

Estado: RX ON/OFF y TX feedback ON/OFF comprobados en KNX Virtual. TX_CON positivo SEQ=2A en los envíos observados; D4 encendió y apagó el feedback según el usuario. Tracer documentado para ON; captura de OFF pendiente. No se advirtieron cambios en D7 según el usuario.

## Base verificada

- Rama local: `main`; commit `130f46f2cec2aebb0b0cb9505930eaf65299f5e7`.
- Python 3.13.15 y XKNX 3.20.0 comprobados con el ejecutable de `.venv` del repositorio.
- Los casos RX y TX ON iniciales se ejecutaron con los scripts de main sin cambios. Para ampliar con TX OFF se modificó localmente el script manual: opción --state off; el adaptador productivo permanece sin cambios.
- Interfaz prevista: tunneling UDP `127.0.0.1:3671`, IA esperada `1.0.255`.
- Topología histórica a confirmar visualmente: D4 CH4, comando `0/0/2`, feedback `0/0/3`; D7 CH2 desvinculado. ETS y otros clientes Python cerrados durante el ensayo.

## Registro de observaciones

| Comprobación | Estado actual | Evidencia |
|---|---|---|
| Entorno y commit | Verificado | Inspección local del asistente |
| KNX Virtual abierto/proyecto cargado; ETS cerrado | Pendiente | Confirmación del usuario |
| RX conecta y muestra IA | Comprobado en 1.0.255; usuario confirma cierre manual con Ctrl+C | `rx-ch4-01.log` y aclaración del usuario |
| RX ON D4 CH4 → TP/KVT | Comprobado; CRC KVT y check TP válidos | `rx-ch4-01.log`, SEQ=00 |
| RX OFF D4 CH4 → TP/KVT | Comprobado; CRC KVT y check TP válidos | `rx-ch4-01.log`, SEQ=01 |
| RX secuencias y repetición | Secuencias consecutivas 00/01 comprobadas; repetición adicional pendiente | `rx-ch4-01.log` |
| RX cierra con Ctrl+C | Usuario confirma cierre manual; contadores/limpieza interna no visibles | Mensaje del usuario y retorno al prompt |
| TX_REQ histórico seq=2A | Comprobado; origen 1.0.255, destino 0/0/3, ON; integridad válida | `tx-feedback-on-01.log` |
| TX_CON seq=2A, status=00 | Comprobado; CRC válido y secuencia coincide con solicitud | `tx-feedback-on-01.log`, accepted=1, ok=1 |
| Tracer recibe feedback 0/0/3 en D4/AL | Comprobado; fila Nr. 1, D4, HC=6, BUS=AL, GA=0/0/3 | `tx-feedback-on-02-tracer.png` |
| Feedback D4 ON | Usuario informa que se encendió en rojo y quedó; captura confirma estado final rojo de CH4 | `tx-feedback-on-d4.png` |
| TX feedback OFF y TX_CON | Comprobado; solicitud OFF y confirmación SEQ=2A/status=00 coinciden con los vectores validados | `tx-feedback-off-01.log`, accepted=1, ok=1, errores=0 |
| Feedback D4 OFF | Usuario informa que D4 se apagó; sin captura visual OFF aportada | Mensaje posterior al ensayo OFF |
| Tracer de TX OFF | Pendiente de evidencia | No se aportó captura para este envío |
| D7 CH2 sigue desvinculado | Configuración ETS sin GA comprobada; usuario no observó cambios en D7 durante repetición; estado previo de CH2 no registrado | Mensaje «No vi nada en d7»; observación visual limitada |
| TX cierra sin errores | Contadores finales y retorno al prompt observados; sin traceback en log | `tx-feedback-on-01.log` |

## Comandos desde KNXBridge

RX (listener; terminar con Ctrl+C antes de iniciar TX):

```powershell
.venv/Scripts/python.exe -B -u knx_transceiver_rx_test.py 2>&1 | Tee-Object -FilePath validation/2026-11-05-main-130f46f/rx.log
```

TX (envía un único feedback ON y finaliza):

```powershell
.venv/Scripts/python.exe -B -u knx_transceiver_tx_test.py 2>&1 | Tee-Object -FilePath validation/2026-11-05-main-130f46f/tx.log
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

Resultado favorable de los casos básicos del banco virtual: RX ON/OFF de CH4, TX feedback ON con confirmación SEQ=2A y recepción D4/AL en Tracer. El usuario no observó cambios en D7 durante la repetición. Permanecen las limitaciones y comprobaciones adicionales indicadas abajo; no se valida hardware físico.

## Primer intento RX después de la recuperación

El usuario ejecutó el listener con redirección 2>&1 hacia Tee-Object. El archivo rx-recuperacion.log conserva el mensaje INFO de inicio de XKNX 3.20.0, presentado por PowerShell como NativeCommandError, seguido de «Conectado. Dirección KNX: 1.0.255» (con caracteres mal decodificados) y el aviso de espera de D4 CH4. El nivel INFO no informa por sí mismo un fallo de conexión.

La consola compartida volvió al prompt y una consulta posterior de procesos no encontró python.exe activo. El log no contiene tramas KVT, traceback, contadores finales ni «Programa finalizado». No permite establecer la causa de la terminación ni validar cierre ordenado, estabilidad o recepción. No se abrió otra conexión desde el asistente.

Para el siguiente intento se indica ejecutar Python directamente en consola y capturar la sesión con Start-Transcript, usando rx-recuperacion-02.txt sin sobrescribir el primer log. Primero comprobar que el listener permanece esperando; después accionar D4 CH4. Este segundo intento sigue pendiente de ejecución por el usuario.

## Segundo intento RX — dos tramas recibidas a 0/0/1

El usuario repitió el comando original con Tee-Object y recibió dos indicaciones. El log actual se copió a rx-ga001-on-off.log para conservar esta evidencia. Al reutilizar rx-recuperacion.log se reemplazó el archivo del primer intento; su observación inicial sigue descrita arriba y en la entrada 015 de la bitácora.

| Campo | Primera trama | Segunda trama |
|---|---|---|
| KVT | A5 5A 01 01 00 09 00 BC 10 01 00 01 E1 00 81 33 4C E0 | A5 5A 01 01 01 09 00 BC 10 01 00 01 E1 00 80 32 29 C0 |
| TYPE / SEQ | 01 / 00 | 01 / 01 |
| Origen / destino | 1.0.1 / 0/0/1 | 1.0.1 / 0/0/1 |
| APDU | 00 81 (ON del banco) | 00 80 (OFF del banco) |
| Longitud TP / check TP | 9 bytes / válido | 9 bytes / válido |
| CRC KVT | Válido | Válido |

Validación offline ejecutada con parse_host_frame y validate_tp_frame del repositorio: ambas aceptadas, TYPE=01, secuencias consecutivas 00/01. Esto aporta evidencia real de recepción por el adaptador y entrega KVT al host simulado. La decodificación para este registro no introduce interpretación GA/DPT en el adaptador.

El destino es 0/0/1, asociado a CH1 de D4 en la captura ETS; no es el comando 0/0/2 de CH4. No se afirma qué botón pulsó el usuario. RX CH4 permanece pendiente. La consola volvió al prompt sin mensajes de cierre en la evidencia aportada: no se valida cierre ordenado ni se determina su causa. TX, Tracer y UART/STM32/DALI físicos siguen sin validar.

Próximo ensayo: iniciar de nuevo el listener con un archivo nuevo rx-ch4-01.log, accionar ON/OFF del canal rotulado 4 de D4 y comprobar destino 0/0/2 antes de avanzar a TX.

## RX D4 CH4 — ON/OFF a 0/0/2 y cierre manual

Evidencia: rx-ch4-01.log y consola aportada por el usuario. Conexión con IA 1.0.255.

- ON: A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E.
- OFF: A5 5A 01 01 01 09 00 BC 10 01 00 02 E1 00 80 31 98 1E.

Comprobación offline con parse_host_frame y validate_tp_frame: ambas válidas, TYPE=01, SEQ=00/01, origen 1.0.1, destino 0/0/2, payload TP de 9 bytes, APDU 00 81 / 00 80, CRC KVT y check TP correctos. Coinciden con los vectores TP esperados para CH4. Esto valida la recepción y adaptación KVT del banco virtual al host simulado para estas dos indicaciones; no es una prueba del parser incremental ni de UART/STM32/DALI físicos.

El usuario aclaró: «Si lo cerre yo con ctrl+c». Se registra terminación manual, sin atribuir salida espontánea al script. Esta aclaración resuelve la duda planteada en la conversación sobre el retorno al prompt. El log compartido no contiene contadores finales ni mensajes de stop, por lo que no se acredita limpieza interna o cierre protocolar a partir de esa captura.

Próximo paso: TX del script existente, que envía un único feedback ON a 0/0/3 con SEQ=2A. Mantener ETS cerrado, KNX Virtual abierto y ningún listener RX activo. Registrar estado previo y posterior del feedback de D4 CH4, Tracer y estado de D7 CH2. TX_CON positivo acredita confirmación local de enlace; no actuación DALI. TX todavía no ejecutado en esta actualización.

## TX feedback ON — confirmación positiva y estado visual de D4

Fuente: tx-feedback-on-01.log, consola y captura del usuario. El usuario informó: «Se me prendieron los botones en rojo y quedaron». La captura muestra la fila de D4 CH4 con etiquetas 0 y 1 rojas; se conserva como tx-feedback-on-d4.png. La transición se registra como observación del usuario; la captura muestra el estado final.

- TX_REQ: A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B.
- TX_CON: A5 5A 01 03 2A 01 00 00 B7 CD.
- Verificación offline con parse_host_frame y validate_tp_frame: CRC KVT de solicitud y confirmación válidos, TP de solicitud válido, origen 1.0.255, GA 0/0/3, APDU 00 81; TYPE=03, SEQ=2A y status=00 en la confirmación. La secuencia coincide con la solicitud.
- Contadores TX: accepted=1, ok=1; confirm_errors=0, timeouts=0, ignored_confirmations=0, rejected_confirmations=0, local_errors=0, output_errors=0.
- Contadores RX de esta ejecución TX: delivered=0, rejected=0, dropped=0, output_errors=0. Son de una instancia nueva y no reemplazan los RX observados en el ensayo anterior.
- El script imprimió sus contadores finales después de await transceiver.stop() y volvió al prompt sin traceback registrado. El mensaje inicial INFO sigue presentado por PowerShell como NativeCommandError; no cambia el resultado positivo del protocolo.

El script envía un único ON, sin OFF posterior: la persistencia visual informada es compatible con ese ensayo y no indica envíos repetidos. Se comprobó el enlace virtual y se observó feedback en D4; no se validó actuación DALI. Falta evidencia de Tracer y del comportamiento de D7 CH2 durante el envío; no se infieren de la captura de D4 ni de TX_CON. UART/STM32/DALI físicos y READY siguen fuera del alcance de este ensayo.

![Feedback de D4 CH4 después de TX ON](tx-feedback-on-d4.png)

### Aclaración de observación de D7

Al consultar por D7 CH2 durante TX, el usuario respondió «No me fijé». Se conserva como no observado, sin inferir ausencia de actuación. La confirmación TX y el feedback observado de D4 mantienen su resultado positivo. Se propone una repetición dirigida con el mismo script, log nuevo tx-feedback-on-02.log, estado previo/posterior de D7 CH2 y captura del Telegram Tracer (0/0/3 en AL de D4). Esa repetición aún no se ejecutó. Si D7 CH2 ya está ON antes de enviar ON, su permanencia no basta para descartar respuesta al telegrama.

## Repetición dirigida de TX ON — Tracer y observación de D7

Fuente: tx-feedback-on-02.log, captura del Telegram Tracer y mensaje del usuario «No vi nada en d7».

- La solicitud y confirmación coinciden byte a byte con las de la primera ejecución TX: TX_REQ TYPE=02, SEQ=2A, destino 0/0/3, ON; TX_CON TYPE=03, SEQ=2A, payload 00. Se reutiliza SEQ=2A porque cada ejecución crea una sesión nueva con el vector literal del script. No es una prueba de solicitudes concurrentes ni un reintento automático del adaptador.
- Contadores de esta segunda instancia: accepted=1, ok=1 y todos los contadores TX de error, timeout o confirmaciones ignoradas/rechazadas en cero. RX delivered/rejected/dropped/output_errors en cero. Contadores finales y retorno al prompt observados.
- Tracer: fila Nr. 1, Device D4, HC 6, BUS AL, AES -, GA 0/0/3. La captura aporta evidencia de llegada a la aplicación virtual de D4, independiente del TX_CON local.
- El usuario no observó cambios en D7 durante el envío. No se aportó estado previo explícito de CH2 ni una captura completa de D7, por lo que se conserva como observación visual limitada; no demuestra por sí sola que ningún objeto de D7 procesó tráfico. La captura ETS anterior sí muestra CH2 sin GA asignada.

![Tracer de la segunda ejecución TX ON](tx-feedback-on-02-tracer.png)

Balance: los casos básicos RX ON/OFF y TX feedback ON con asociación TX_REQ/TX_CON quedan comprobados para main 130f46f en este banco KNX Virtual. Se mantiene separada la observación del usuario sobre D7. Como ampliaciones quedan feedback OFF, más ciclos RX y evidencia de contadores de cierre RX. UART/STM32/DALI físicos, contrato READY y comportamiento bajo carga no fueron probados aquí. No se modificó código ni se ejecutó una tercera emisión desde el asistente.

## Preparación del ensayo TX OFF — pendiente de ejecución real

Cambio local sobre main 130f46f: knx_transceiver_tx_test.py admite --state on/off, predeterminado on. Conserva el vector ON histórico, usa un vector OFF literal, y envía una única solicitud por sesión con SEQ=2A. No se añadió lógica de aplicación al adaptador productivo.

Vector OFF previsto (no resultado medido):

- TP: BC 10 FF 00 03 E1 00 80 CE.
- TX_REQ: A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 80 CE 1B 08.
- cEMI L_Data.req: 11 00 BC E0 10 FF 00 03 01 00 80.
- TX_CON positivo esperado: A5 5A 01 03 2A 01 00 00 B7 CD.

Verificación de software ejecutada: .venv/Scripts/python.exe -B -m unittest discover -s tests -q; 156 pruebas, OK. Dos casos nuevos cubren el ciclo OFF y una confirmación ON ajena que no debe completar OFF. Se emitió un aviso de duración de una tarea asyncio de 0.100 s, sin fallo de pruebas. Comprobación adicional offline con adaptador simulado: ON por defecto conserva bytes, OFF selecciona bytes correctos, stop esperado y CLI inválida rechazada antes de conectar. Estas comprobaciones no envían tráfico a KNX Virtual.

Procedimiento real pendiente: ETS cerrado, KNX Virtual abierto, sin listener RX activo. Observar estado previo rojo de D4 CH4 y estado de D7 CH2; limpiar Tracer y ejecutar:

```powershell
.\.venv\Scripts\python.exe -B -u knx_transceiver_tx_test.py --state off 2>&1 |
    Tee-Object -FilePath "validation\2026-11-05-main-130f46f\tx-feedback-off-01.log"
```

Registrar salida completa, contadores, Tracer D4/AL en 0/0/3 y cambio de D4 CH4 de rojo a su estado sin feedback ON. Si no estaba rojo antes, registrar únicamente el estado final; no atribuir transición. Observar D7 sin accionar sus controles. TX OFF y las observaciones visuales aún no ejecutados por el asistente.

## Resultado real TX OFF — confirmación positiva y feedback apagado

El usuario ejecutó --state off y aportó tx-feedback-off-01.log. La solicitud y la confirmación del log coinciden exactamente con los vectores validados en la preparación:

- TX_REQ: A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 80 CE 1B 08.
- TX_CON: A5 5A 01 03 2A 01 00 00 B7 CD.
- Resultado local 00, SEQ=2A asociado a la solicitud OFF. La confirmación tiene el mismo contenido que en ON porque contiene secuencia/status, no el estado ON/OFF de aplicación.
- TX accepted=1, ok=1; confirm_errors=0, timeouts=0, ignored_confirmations=0, rejected_confirmations=0, local_errors=0, output_errors=0.
- RX de esta instancia: delivered=0, rejected=0, dropped=0, output_errors=0. Contadores finales y retorno al prompt sin traceback registrado.

Observación del usuario: «El d4 se apagó pero no vi nada en d7». Se registra apagado del feedback virtual de D4 tras OFF y ausencia de cambios advertidos en D7, sin atribuir estado inicial explícito o procesamiento interno de D7. No se aportó captura de D4/Tracer para OFF; Tracer ya está documentado para ON.

Balance actualizado: RX ON/OFF y TX feedback ON/OFF con confirmación asociada quedan comprobados en el banco virtual, con observación de transición de D4 por el usuario. Las pruebas no acreditan UART/STM32/DALI físicos ni READY. Como ampliaciones siguen más ciclos RX, contadores de cierre RX y captura de Tracer OFF. No hubo cambios de código en este registro ni se repitió la suite de 156 pruebas, que pasó en la preparación anterior.
