# Bitácora de desarrollo — SmartHome Bridge

Registro de avances técnicos, decisiones y verificaciones del proyecto.
Fechas en la zona horaria America/Montevideo. Inicio: **22 de octubre de 2026**.

## Cómo mantener este registro

- Agregar una entrada al finalizar cada incremento significativo, en orden cronológico y con identificador consecutivo.
- Indicar objetivo, archivos afectados, decisiones, pruebas ejecutadas y resultado, limitaciones y próximo paso.
- Diferenciar **implementado**, **verificado por software**, **validado experimentalmente**, **propuesto** y **pendiente**.
- Registrar como **prueba negativa exitosa** una entrada o falla provocada deliberadamente que el software detecta como se esperaba. Distinguirla de una prueba que falla o no completa su ejecución.
- Registrar el comando y directorio de ejecución de las pruebas. No presentar ensayos históricos como pruebas repetidas en la sesión actual.
- Si una entrada necesita corrección, agregar una aclaración referenciada; conservar el historial de decisiones.
- Mantener aquí el avance y en [el contexto maestro](SmartHomeBridge_Contexto_Completo.md) las decisiones generales de arquitectura. Esta bitácora no sustituye ese documento.

## 001 — 2026-10-22 — Auditoría inicial

**Estado:** auditoría completada, sin modificaciones de archivos durante esa etapa.

**Objetivo:** contrastar el código real con el contexto antes de refactorizar.

**Archivos inspeccionados:** los ocho scripts Python existentes, `SmartHomeBridge_AGENTS.md`, `SmartHomeBridge_Contexto_Completo.md` y las partes relevantes del código XKNX instalado.

**Entorno comprobado:** Windows, Python 3.13.15 y XKNX 3.20.0, mediante `.venv/Scripts/python.exe`. La ubicación actual es `Documents/SmartHome Bridge/KNXBridge`; el contexto conserva la ubicación histórica `Documents/KNXBridge`.

**Hallazgos principales:**

- `host_protocol.py` implementa el formato KVT v1 acordado y valida SYNC, versión, longitud y CRC de un frame completo.
- `host_protocol_test.py` prueba una copia del protocolo, en lugar de importar el módulo reutilizable. Esa copia no rechaza versiones desconocidas.
- Hay duplicación de conversores y checksum TP. El conversor RX acepta APDU truncada y enmascara longitudes que exceden el nibble del formato estándar.
- El conversor TX de `knx_bridge_tx_test.py` valida longitud; el de `knx_tx_con_probe.py` no. El probe produce `IndexError` ante TP vacío.
- La confirmación se toma de una cola global sin asociarla al contenido de la solicitud. El SEQ `2A` está escrito como constante.
- El timeout del probe solo imprime un error; no genera `TX_CON(status=02)`.
- La interceptación cEMI se instala globalmente al importar varios scripts y no se retira al cerrar.
- Faltan parser KVT incremental, política de ráfagas, ciclo de vida integrado y pruebas de concurrencia y desconexión.

**Verificación ejecutada:** comprobaciones temporales en memoria mediante Python con `-B`; extracción de funciones puras con AST para evitar instalar los parches globales de los scripts. No se creó una suite persistente durante la auditoría.

**Resultado:** cuatro vectores nominales de conversión y cinco vectores KVT exactos coincidieron con el contexto. El CRC coincidió con `binascii.crc_hqx(..., 0xFFFF)`. Se reprodujeron los defectos de longitudes y TP vacío. Confirmaciones sintéticas positiva y negativa verificaron la máscara `CONFIRM_ERROR`.

**Decisión:** avanzar por incrementos: regresión KVT → conversores puros y validación → adaptador XKNX/RX → TX y confirmación → parser streaming → integración real. Comenzar con pruebas del módulo KVT real.

**Límites de evidencia:** no se enviaron telegramas ni se repitieron ensayos de KNX Virtual, ETS, UART o DALI. El caso nominal histórico de confirmación permanece sustentado por el contexto. `L_Data.con` es una confirmación local/de enlace, no una confirmación funcional DALI.

## 002 — 2026-10-22 — Regresión automatizada KVT v1

**Estado:** implementado y verificado por software.

**Objetivo:** proteger el contrato binario antes de modificar conversores o transporte.

**Archivo agregado:** [tests/test_host_protocol.py](tests/test_host_protocol.py).

**Cambios:** suite `unittest` que importa directamente `host_protocol.py`. Incluye:

- Construcción y parsing independientes de cinco vectores históricos literales: RX ON `0/0/1`, RX ON/OFF `0/0/2`, TX_REQ `seq=2A` y TX_CON positivo `seq=2A`.
- Vector de control CRC `123456789 → 29B1`, CRC vacío y comparación con `binascii.crc_hqx`.
- Alcance del CRC y orden little-endian; corrupción de cabecera, payload y CRC.
- Rechazo de SYNC incorrecto, versión no soportada con CRC válido, truncamiento, longitud inconsistente y bytes sobrantes.
- Preservación de payload opaco, incluidos bytes `A5 5A` y `00`, y longitud multibyte.
- Límites de campos, payload vacío, payload máximo del campo uint16, rechazo de exceso y secuencias `FF/00`.

**Decisiones:** usar la biblioteca estándar, sin agregar dependencias. La prueba de secuencias comprueba preservación; no acredita un asignador ni correlación. El límite de 65535 bytes corresponde al campo del protocolo, no a un tamaño de buffer UART acordado. El parser actual admite un solo frame completo; la concatenación se rechaza en esta API.

**Pruebas ejecutadas:** desde `KNXBridge`:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -v
```

**Resultado:** 16 pruebas ejecutadas, todas correctas (`OK`), en la ejecución del incremento. Los casos parametrizados usan `subTest` dentro de esos 16 métodos.

**Qué se preservó:** implementación de `host_protocol.py`, formato KVT v1, scripts experimentales, dependencias y frontera Python/STM32. No se incorporó lógica de aplicación KNX/DALI.

**No probado:** integración con KNX Virtual, UART, STM32 física o DALI; confirmaciones negativas reales, timeout de extremo a extremo, concurrencia y recuperación de conexión.

**Próximo paso propuesto:** extraer `knx_tp.py`, preservar los vectores nominales y corregir la validación estructural con pruebas específicas. Todavía no implementado.

## 003 — 2026-10-22 — Inicio de la bitácora

**Estado:** documentación incorporada a pedido del usuario.

**Cambios:** creación de `BITACORA.md` con las entradas anteriores, enlace desde el contexto maestro e instrucción de mantenimiento en `SmartHomeBridge_AGENTS.md`.

**Verificación:** revisión de los enlaces relativos y de la correspondencia del registro con las acciones y resultados de esta conversación. No se ejecutaron nuevamente las pruebas Python por este cambio documental.

**Próximo paso:** continuar la etapa de conversores y registrar su resultado cuando se complete.

## 004 — 2026-10-22 — Extracción de KNX TP y validación estructural

**Estado:** implementado y verificado por software; pendiente de repetir los ensayos con KNX Virtual.

**Objetivo:** unificar conversores y checksum, preservar los bytes históricos y rechazar tramas inválidas antes de encapsularlas o enviarlas.

**Archivos agregados:**

- [knx_tp.py](knx_tp.py): funciones puras `knx_tp_checksum`, `validate_tp_frame`, `cemi_to_tp` y `tp_to_cemi`.
- [tests/test_knx_tp.py](tests/test_knx_tp.py): 18 métodos de prueba, con casos parametrizados mediante `subTest`.

**Scripts actualizados:** `knx_cemi_test.py`, `knx_bridge_rx_test.py`, `knx_bridge_tx_test.py` y `knx_tx_con_probe.py` importan los conversores/checksum comunes. Se retiraron sus implementaciones duplicadas, conservando los scripts y sus simuladores STM32.

**Decisiones y cambios de comportamiento:**

- RX admite únicamente `L_Data.ind` estándar, sin Additional Information. TX genera `L_Data.req` con Additional Information Length cero.
- La longitud cEMI debe coincidir exactamente con `10 + data_length`; `data_length` debe estar entre 0 y 15. Ya no se trunca silenciosamente al nibble bajo.
- TP debe tener exactamente `8 + (routing_length & 0x0F)` bytes, incluido el check byte. Se valida antes de indexar campos o producir cEMI; TP vacío genera `ValueError`, no `IndexError`.
- Se rechazan explícitamente el bit de trama extendida y el nibble bajo de ctrl2 cEMI no representable en este formato TP. No se afirma soporte para TP extendido o Additional Information.
- Entradas mal formadas generan `ValueError`; servicios y formatos fuera del alcance generan `NotImplementedError`.
- APDU, direcciones, tipo de dirección, hop count y flags representables se conservan. El módulo no interpreta GA/DPT/APCI ni reemplaza el origen por la dirección del túnel.
- Se admite estructuralmente una APDU de 1 a 16 bytes; las pruebas de esos límites son sintéticas y no acreditan validación funcional de todos los servicios KNX.
- En el observador de diagnóstico `knx_cemi_test.py`, los rechazos controlados se imprimen y el handler original se invoca en `finally`, para que el filtrado de servicios no interrumpa XKNX. La sustitución global de handlers sigue pendiente de encapsular.

**Pruebas ejecutadas:** desde `KNXBridge`:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -v
```

**Resultado:** 34 pruebas, todas correctas (`OK`, 0,419 s): las 16 KVT previas y 18 TP/cEMI nuevas. Cobertura añadida:

- Cuatro vectores RX históricos (ON/OFF en `0/0/1` y `0/0/2`) y dos TX (feedback ON/OFF en `0/0/3`), comparados con bytes literales.
- Truncamientos, bytes sobrantes, longitudes inconsistentes, longitudes cEMI 16/17/255 y corrupción TP.
- Longitud TP incorrecta con checksum recalculado, para distinguir integridad de estructura.
- Rechazo explícito de servicios distintos de `29`, Additional Information, tramas extendidas y ctrl2 no representable.
- Todas las longitudes estándar del campo, payload opaco con `00`/`A5 5A`, direcciones y campos de control sintéticos.
- Recorridos KVT RX y TX con vectores exactos; un CRC KVT válido no sustituye la validación del checksum TP interno.

**Comprobación adicional ejecutada:** script temporal por entrada estándar con `.venv/Scripts/python.exe -B -u -`. Compiló en memoria los scripts Python de la raíz, importó los cuatro scripts modificados, comprobó que referencian las funciones comunes y restauró los parches de clase. Ejecutó el envío simulado ON/OFF con un enlace falso y serialización cEMI de XKNX 3.20.0: ambos bytes de salida coincidieron con los vectores históricos. Verificó el TP del simulador del probe y el paso al handler original de entradas RX válidas, no soportadas y mal formadas. Resultado: correcto, sin abrir conexión KNX/IP.

**Comprobaciones no completadas:** dos intentos de la comprobación adicional con `asyncio.run()` no finalizaron y fueron interrumpidos. No se determinó su causa. La comprobación exitosa avanzó directamente las corutinas con envío falso de finalización inmediata, sin event loop; no acredita el ciclo de vida asíncrono en Windows.

**Qué se preservó:** KVT v1 y `host_protocol.py`, dependencias, scripts experimentales, vectores nominales y responsabilidad de la STM32 sobre aplicación y DALI.

**No probado / pendiente:** integración real con KNX Virtual y ETS, UART, STM32 física y DALI. Correlación de confirmaciones, emisión de timeout `TX_CON(status=02)`, ráfagas, reconexión y gestión de parches globales siguen pendientes. No se atribuye nueva validación experimental a estos cambios.

**Próximo paso propuesto:** encapsular el adaptador XKNX y la recepción raw con ciclo de vida controlado, antes de integrar la gestión de TX pendientes y confirmaciones. Investigar y verificar el arranque/cierre del event loop en ese incremento.

## 005 — 2026-10-22 — Adaptador XKNX por instancia y recepción RX asíncrona

**Estado:** implementado y verificado por software. Integración de red real pendiente.

**Objetivo:** aislar la recepción raw de XKNX, controlar los recursos durante arranque/cierre y procesar RX sin convertir ni simular la STM32 dentro del callback de captura.

**Archivos agregados:**

- [knx_transceiver.py](knx_transceiver.py): `KnxTransceiver`, observador por instancia y contadores RX.
- [tests/test_knx_transceiver.py](tests/test_knx_transceiver.py): 21 pruebas nuevas, incluidas 17 asíncronas.
- [knx_transceiver_rx_test.py](knx_transceiver_rx_test.py): ensayo manual optativo para KNX Virtual, con recepción STM32 simulada mediante parsing KVT. No ejecutado en esta sesión.

**Decisiones e implementación:**

- El adaptador envuelve `client.cemi_handler` de una sola instancia y delega al handler original, conservando su estado y métodos. No modifica `CEMIHandler.handle_raw_cemi` globalmente; restaura la instancia al cerrar, salvo que otro componente la haya reemplazado entretanto.
- La captura filtra `L_Data.ind (29)` y copia sus bytes a una cola. Una tarea valida cEMI, convierte a TP y entrega KVT RX_IND a un callback async del host. Los demás servicios, incluido `L_Data.con`, siguen su procesamiento normal XKNX; la gestión TX todavía no está integrada.
- Cola configurable de 64 entradas por defecto: valor operativo de software, no tamaño UART acordado. Si está llena se descarta la nueva indicación y se registra la pérdida. No hay garantía de entrega al host.
- Contadores `delivered`, `rejected`, `dropped` y `output_errors`. SEQ módulo 256 y contadores se conservan entre reinicios del mismo objeto. Un intento válido de entrega consume secuencia aunque falle el sink; una indicación rechazada no la consume.
- Arranque/cierre serializados y repetibles. Error o cancelación del arranque activa limpieza. El cierre cancela la tarea RX, contabiliza lo descartado y limita la espera de `client.stop()` (3 s configurable). El callback host debe permitir cancelación y no bloquear el event loop.
- Se usa tunneling sin `threaded` ni `daemon_mode`. Un cliente inyectado debe estar sin arrancar y ser de uso exclusivo. El objeto se usa en un único event loop.
- Los scripts históricos conservan sus implementaciones experimentales de captura. El nuevo ensayo usa el adaptador; no se eliminaron rutas previamente validadas.

**Aclaración aportada por el usuario:** hubo pruebas fallidas intencionalmente para comprobar detección de errores. Se registran como pruebas negativas exitosas cuando el rechazo coincide con lo esperado; no como fallas del producto.

**Investigación de asyncio (aclaración de la entrada 004):**

- Se ejecutó una reproducción mínima con `faulthandler` y un límite temporal. Dentro del sandbox quedó detenida antes de entrar a la corutina, en `socket.accept → _fallback_socketpair → ProactorEventLoop._make_self_pipe`.
- La misma operación básica con el event loop predeterminado de Windows completó fuera del sandbox (`Windows default event loop: PASS`). La evidencia apunta a una restricción del entorno de ejecución sobre los sockets internos; no demuestra un defecto del transceiver o XKNX.
- Las pruebas asíncronas de este incremento se ejecutaron fuera del sandbox con aprobación de la herramienta. No se cambió la política de event loop ni se modificó Python para sortear la restricción.

**Pruebas ejecutadas:** desde `KNXBridge`, con Python 3.13.15 y XKNX 3.20.0:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -v
```

**Resultado final:** 55 pruebas correctas (`OK`, 3,804 s): 16 KVT, 18 TP/cEMI y 21 del adaptador. Una ejecución previa de 54 pruebas también pasó antes de agregar la comprobación del handler XKNX real.

**Cobertura nueva:**

- Vectores RX ON/OFF, paso al handler original y filtrado de otros servicios.
- Pruebas negativas exitosas: cEMI inválido/no soportado, configuración no admitida, fallo del observador, fallo del callback host, error de arranque, error de cierre y timeout de cierre provocados deliberadamente.
- Ráfaga sintética de 257 indicaciones en orden y wraparound `FF → 00`; desborde con capacidad 1 y contador de descarte.
- Arranque y cierre repetidos, reinicio sin replay, captura durante arranque, cancelación del arranque y cancelación de una entrega lenta al cerrar.
- Aislamiento entre instancias, restauración del handler y respeto de un reemplazo externo.
- Handler real de XKNX 3.20.0: `KNXIPInterface.cemi_received` procesa una indicación y produce el telegrama esperado, mientras el adaptador produce RX_IND. Solo el arranque/cierre de red se simula en esa prueba.

**Otras comprobaciones:** sintaxis compilada en memoria, sin generar bytecode. La suite usa dobles de clientes; la prueba con handler XKNX real sustituye start/stop. No se abrió conexión con KNX Virtual.

**Ensayo manual disponible, no ejecutado:** cerrar ETS, abrir KNX Virtual y ejecutar desde `KNXBridge`:

```powershell
.venv/Scripts/python.exe -B knx_transceiver_rx_test.py
```

Pulsar D4 CH4 ON/OFF y comparar TP/KVT con los vectores registrados. Comprobar cierre con Ctrl+C y contadores. Es necesario repetirlo antes de atribuir validación experimental al nuevo adaptador.

**Qué se preservó:** KVT v1, conversores puros, dependencias, topología y frontera Python/STM32. No se agregó interpretación funcional KNX/DALI.

**Pendientes:** TX_REQ, asociación y desenlace de confirmaciones, pruebas reales de conexión/reconexión, integración KNX Virtual, parser KVT streaming, UART y hardware. Los tres scripts históricos que instalan parches globales no deben importarse junto con el nuevo adaptador en el mismo proceso.

**Próximo paso propuesto:** integrar TX serializado con el SEQ de la petición y confirmar mediante `L_Data.con`, con pruebas de confirmación inmediata, negativa, ajena, duplicada, timeout y desconexión. Definir explícitamente la recuperación tras timeout y los errores locales, sin inventar payloads para tipos KVT reservados.

## 006 — 2026-10-22 — Integración TX y asociación de L_Data.con

**Estado:** implementado y verificado por software. La integración real del adaptador con KNX Virtual sigue pendiente.

**Objetivo:** completar la ruta KVT TX_REQ → TP → cEMI L_Data.req → L_Data.con → KVT TX_CON, conservando la secuencia de cada petición admitida.

**Archivos:**

- Modificado [knx_transceiver.py](knx_transceiver.py): admisión TX, estado pendiente, captura de confirmaciones, timeouts, seguimiento de conexión, contadores y serialización de salidas host.
- Agregado [tests/test_knx_tx.py](tests/test_knx_tx.py): 30 pruebas nuevas de TX, incluidas pruebas negativas y carreras de ciclo de vida.
- Modificado [tests/test_knx_transceiver.py](tests/test_knx_transceiver.py): el doble de cliente incluye el `ConnectionManager` real de XKNX para registrar y retirar el callback de conexión.
- Agregado [knx_transceiver_tx_test.py](knx_transceiver_tx_test.py): ensayo manual optativo del vector histórico ON/feedback, aislado del código productivo. No ejecutado en esta sesión.
- Actualizados contexto maestro e instrucciones para reflejar el avance.

**API y admisión:**

```python
tx_con = await transceiver.handle_host_frame(raw_kvt_tx_req)
```

Recibe un frame KVT completo. Valida SYNC, versión, longitud y CRC mediante `parse_host_frame`, exige TYPE `02`, valida TP y construye cEMI con los conversores comunes. La representación `CEMIFrame` se obtiene mediante XKNX 3.20.0, sin interpretar la función del telegrama en el transceiver. El TX_CON se entrega una vez al callback `host_sink`; la devolución permite inspeccionarlo y no exige reenviarlo.

**Decisiones de correlación:**

- Máximo una petición activa, incluida su entrega final al host. Una segunda petición simultánea recibe `TxBusyError` sin enviarse ni generar una confirmación ficticia. No se agrega una cola TX ilimitada ni reintentos automáticos.
- Se registra la petición y su future antes de llamar a `send_cemi`. Una confirmación puede llegar antes de que termine ese método.
- La comparación usa la serialización efectiva del cEMI enviado. Se exige igualdad de origen, destino, tipo de dirección, hop count, longitud, APDU y controles, excepto Message Code (`11/2E`) y el bit `CONFIRM_ERROR` de ctrl1.
- Las confirmaciones se validan estructuralmente con el alcance estándar ya implementado. Las mal formadas o no soportadas se cuentan como rechazadas; las ajenas, sin petición o duplicadas después de resolver el future se cuentan como ignoradas.
- El SEQ del TX_CON proviene del TX_REQ admitido, no de una constante ni de cEMI. Se verifica preservación de `FE`, `FF`, `00` y reutilización de `2A` en peticiones sucesivas.
- La captura de `2E` se procesa independientemente de la cola RX; una ráfaga o desborde RX no descarta la confirmación. El handler original de XKNX sigue recibiendo el mensaje.
- Las llamadas al callback host de RX y TX se serializan para evitar entregas concurrentes al futuro enlace de bytes. El callback debe ser cancelable, no bloquear el event loop y no esperar métodos de este mismo transceiver.

**Resultados KVT conservados:**

| Estado | Origen del resultado |
|---|---|
| `00` | L_Data.con coincidente sin CONFIRM_ERROR |
| `01` | L_Data.con coincidente con CONFIRM_ERROR |
| `02` | Ausencia de confirmación coincidente dentro del plazo, después de finalizar el envío KNX/IP |

`send_timeout` y `confirm_timeout` son independientes y configurables (3 s por defecto cada uno). El plazo de confirmación empieza tras finalizar `send_cemi`; las confirmaciones recibidas durante el envío se conservan. El éxito del envío/tunneling por sí solo nunca produce `00`.

**Errores locales y recuperación:**

- `TxUnavailableError`: cliente sin arrancar, cierre fallido previo o recuperación requerida.
- `TxBusyError`: otra solicitud activa; la nueva no fue admitida.
- `TxTransportError`: excepción/timeout durante el envío o pérdida de conexión. No se convierte en confirmación negativa KNX ni en timeout de confirmación.
- `TxStoppedError`: solicitud interrumpida por cierre del transceiver.
- `TxOutputError`: resultado de enlace conocido, pero falló la entrega de TX_CON al host; no se reenvía el telegrama KNX.
- Entrada inválida produce rechazo controlado antes de enviar. Los formatos TP fuera del alcance mantienen su rechazo explícito. No se definieron payloads para `ERROR`/`STATUS` ni nuevos códigos KVT.
- Después de timeout `02`, fallo de transporte, desconexión o cancelación del llamador, se bloquea TX hasta un `stop()` y `start()` exitosos. La reconexión automática de XKNX no desbloquea por sí sola el adaptador. Si el cierre falla o vence su plazo, se exige otro cliente/transceiver; no se reutiliza la sesión incierta.
- El cierre cancela la tarea TX, limpia la petición pendiente y retira el callback de conexión. No se deja una confirmación en una cola para consumirla en el siguiente envío.

**Límite explícito:** cEMI no transporta el SEQ de KVT. Una confirmación duplicada tardía de un telegrama idéntico que llegue durante una nueva petición idéntica es indistinguible a este nivel. La implementación no promete deduplicación universal; requiere uso exclusivo del cliente y validar el comportamiento de la interfaz. El reinicio tras resultados inciertos reduce el riesgo, pero no demuestra por sí solo que cualquier interfaz descarte todo evento obsoleto. El matching estricto también requiere verificar experimentalmente que KNX Virtual conserva esos campos.

**Pruebas ejecutadas:** desde `KNXBridge`, con Python 3.13.15 y XKNX 3.20.0, fuera del sandbox para permitir los sockets internos de asyncio en Windows. El transporte KNX/IP está simulado.

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -v
```

Resultados intermedios: 81 pruebas correctas (7,032 s) y luego 83 correctas (8,261 s), antes de agregar las dos carreras previas al inicio del envío y ajustar los plazos de las pruebas.

Comando final:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -q
```

**Resultado final:** **85 pruebas correctas** (`OK`, 7,104 s): 16 KVT, 18 TP/cEMI, 21 del adaptador y 30 TX. Las pruebas de timeout fuerzan un plazo de 0,01 s; el resto usa plazos de 1 s en los dobles para evitar depender de una ejecución instantánea.

**Cobertura nueva:**

- Ciclo nominal histórico exacto `A5 5A 01 02 2A ... 0B 2B` → `11 00 BC E0 10 FF 00 03 01 00 81` → `2E ...` → `A5 5A 01 03 2A 01 00 00 B7 CD`.
- Confirmación inmediata, negativa, duplicada, ajena y anterior de otro telegrama; no se considera resuelto el caso indistinguible de copias tardías idénticas.
- Pruebas negativas exitosas de CRC KVT/checksum TP, tipo inesperado, confirmaciones inválidas/no soportadas, fallo de envío, ausencia de confirmación, timeout de envío, fallo posterior a confirmación y fallo de entrega al host.
- Peticiones simultáneas, SEQ preservado, RX concurrente, desborde RX y exclusión mutua del callback host.
- Desconexión durante envío/espera, cancelación del llamador, cierre pendiente, cierre fallido, recuperación stop/start y retiro de callbacks.
- Carreras de cierre y desconexión antes de ejecutar la tarea TX: no se envía ningún telegrama ni se produce éxito.
- Handler real de XKNX: confirmaciones positiva y negativa pasan por `KNXIPInterface.cemi_received` y el handler original, con únicamente start/stop y envío de red simulados.

**Otras comprobaciones:** compilación de sintaxis en memoria, sin bytecode. No se abrió conexión a KNX Virtual ni se enviaron telegramas reales.

**Ensayo manual disponible, no ejecutado:** abrir KNX Virtual, cerrar ETS y ejecutar desde `KNXBridge`:

```powershell
.venv/Scripts/python.exe -B knx_transceiver_tx_test.py
```

El script exige la IA histórica `1.0.255`, simula un TX_REQ ON de feedback a `0/0/3` y muestra el resultado local. Verificar por separado Tracer/D4 CH4 y conservar D7 CH2 desvinculado. `L_Data.con` no acredita actuación DALI.

**Qué se preservó:** KVT v1, dependencias, scripts experimentales y simuladores existentes, topología, conversores puros y responsabilidad exclusiva de STM32 sobre GA/DPT/mapping/DALI.

**Pendientes:** validar el adaptador RX/TX con KNX Virtual real; confirmación negativa y timeout de extremo a extremo; política de respuestas de errores locales sobre el futuro enlace host; parser KVT streaming y transporte de bytes; UART y hardware. La suite no demuestra integración física ni deduplicación universal.

**Próximo paso propuesto:** parser KVT incremental con límite de buffer, fragmentación, concatenación y resincronización en memoria. Antes de atribuir validación experimental a RX/TX nuevos, ejecutar los ensayos manuales contra KNX Virtual y registrar sus trazas.

## 007 — 2026-10-22 — Parser KVT incremental y resincronización

**Estado:** implementado y verificado por software, incluido un recorrido bidireccional en memoria con el transceiver. UART física e integración real KNX Virtual pendientes.

**Objetivo:** recuperar frames KVT completos desde lecturas parciales o concatenadas, limitar los bytes retenidos y recuperar alineación tras ruido, corrupción y tramas incompletas.

**Archivos:**

- Modificado [host_protocol.py](host_protocol.py): agregados `HostStreamParser` y `StreamCounters`. Se mantienen las funciones y firmas previas de construcción, parsing de un solo frame, CRC y representación KVT.
- Agregado [tests/test_host_stream.py](tests/test_host_stream.py): 35 pruebas nuevas del parser puro.
- Modificado [tests/test_knx_tx.py](tests/test_knx_tx.py): una prueba adicional de stream bidireccional en memoria; ahora contiene 31 pruebas.
- Actualizados contexto maestro e instrucciones de continuidad.

**API y configuración:**

```python
parser = HostStreamParser(
    max_payload_length=64,
    max_buffer_size=73,
    frame_timeout=1.0,
)
frames = parser.feed(fragmento_de_bytes)
frames_por_expiracion = parser.poll()
# Al cerrar/cambiar de sesión:
parser.reset()
```

Los valores del ejemplo son ilustrativos de software; no establecen tamaño operativo, baudrate ni timing UART. `max_payload_length` y `frame_timeout` son obligatorios. El tamaño máximo de payload es configurable entre 0 y 65535. `max_buffer_size` es opcional: por defecto vale `9 + max_payload_length` y debe poder contener el frame máximo configurado.

`feed()` devuelve cero, uno o varios **frames binarios completos**, que ya pasaron `parse_host_frame()` y pueden entregarse a `handle_host_frame()`. No se requiere reconstruirlos desde campos. El parser no importa XKNX ni hace IO, asignación de SEQ, interpretación de TP o mapping KNX/DALI.

**Decisiones de framing y memoria:**

- Busca `A5 5A` y preserva un `A5` final cuando SYNC queda dividido entre lecturas; contempla candidatos solapados.
- Comprueba versión tan pronto dispone de 3 bytes y límite de longitud al completar la cabecera de 7 bytes, antes de esperar el payload.
- Con una cabecera admitida, espera `9 + LENGTH` bytes. No utiliza SYNC ni `00` del payload como separadores.
- Un frame con versión, longitud y CRC válidos se consume entero, aunque contenga otro frame completo en su payload.
- Ante cabecera/CRC inválidos descarta un byte y vuelve a buscar SYNC; no descarta ciegamente toda la longitud corrupta, para conservar candidatos posteriores o solapados.
- Consume incluso un input grande en porciones que caben en el buffer. No pierde tramas válidas solo porque el tamaño de la lectura exceda el buffer.
- El límite corresponde a los bytes retenidos, observables mediante `buffered_bytes` y `stats.peak_buffer_size`. No limita la memoria del input del llamador ni la lista de resultados; la futura capa de transporte deberá usar lecturas acotadas si necesita ese límite adicional.
- Los TYPE desconocidos o reservados se conservan como en `parse_host_frame()`: no se inventa semántica para `ERROR`/`STATUS`. Corresponde al despacho validar tipos y sentido, y al transceiver validar TP.

**Longitudes corruptas dentro del límite y timeout:**

Una longitud plausible puede retener un frame posterior como parte del candidato incompleto. Buscar inmediatamente un SYNC interno rompería payloads válidos. Por eso se agrega un plazo desde la primera observación del candidato incompleto, con reloj monotónico inyectable para tests. No se renueva con cada fragmento.

Al vencer, se descarta un byte y se intenta resincronizar; puede recuperarse un frame ya retenido. `feed()` evalúa el vencimiento antes de añadir nuevos bytes. Sin tráfico no hay ejecución autónoma: el dueño del transporte debe llamar `poll()` periódicamente y procesar también sus resultados. Las pruebas usan un reloj simulado, sin sleeps ni dependencia de tiempos reales.

`reset()` descarta el fragmento de una sesión anterior y conserva estadísticas. El parser no decide por sí solo cuándo se cierra una conexión.

**Diagnóstico:** `stats` registra frames extraídos, bytes descartados, errores de versión, longitudes fuera del límite, errores CRC, expiraciones y pico de bytes retenidos. Una prueba negativa que provoca y verifica esos rechazos es exitosa.

**Pruebas ejecutadas:** desde `KNXBridge`, con Python 3.13.15:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -p test_host_stream.py -v
```

Resultado inicial: 33 pruebas específicas correctas (`OK`, 0,231 s), dentro del sandbox, antes de agregar las pruebas de longitud multibyte/máxima y recuperación según límites de fragmentos.

Verificación completa final, fuera del sandbox para los sockets internos de asyncio requeridos por las pruebas del transceiver; transporte KNX/IP simulado, XKNX 3.20.0:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -q
```

**Resultado final:** **121 pruebas correctas** (`OK`, 9,039 s): 16 KVT de frame completo, 35 de stream, 18 TP/cEMI, 21 del adaptador y 31 TX. Sintaxis compilada adicionalmente en memoria, sin generar bytecode.

**Cobertura nueva:**

- Vectores históricos RX, TX_REQ y TX_CON conservados byte por byte; todos los cortes simples, todos los pares de cortes del TX_REQ y lectura byte a byte.
- Concatenación con todos los tamaños de fragmento del stream de prueba; cola parcial, SYNC dividido y prefijos solapados.
- Payload opaco con `00`, `A5 5A` y un frame KVT completo; SYNC junto a bytes CRC.
- Payload vacío, máximo configurado inclusivo, longitudes multibyte y máximo del campo uint16 (65535), sin atribuirles un tamaño UART operativo.
- Entrada de 3000 frames con buffer de 18 bytes y 100000 bytes de ruido con buffer de 73; pico retenido dentro del límite y recuperación posterior.
- CRC inválido, versión incorrecta, longitud excesiva, bytes insertados/perdidos, longitud corrupta menor y longitud plausible que expira.
- Recuperación de una mezcla de errores independiente del tamaño de fragmento, con conservación de bytes: frames + descartados + retenidos = input.
- Timeout de cabecera/payload, deadline no renovable, vencimiento antes de datos nuevos, polling sin datos y reset de sesión.
- Input mutable copiado sin retener sus vistas, tipos reservados/desconocidos y fragmentación pseudoaleatoria reproducible de 300 frames.
- Recorrido en memoria: stream de entrada fragmentado con ruido, un TX_REQ corrupto y dos válidos (`SEQ=FF/00`); solo se envían los dos válidos. Salidas RX y TX_CON también fragmentadas, recuperadas por otro parser, preservando tipos, payloads y secuencias. Las solicitudes recuperadas se entregan secuencialmente al transceiver, manteniendo una TX activa.

**Límites:** el framing no permite distinguir una secuencia corrupta que casualmente tenga cabecera/CRC válidos de un frame real; no se promete recuperación inequívoca ante toda corrupción. El parser es síncrono y no implementa temporizador, puerto, scheduler ni despacho de errores locales al host. No sustituye la validación TP.

**Qué se preservó:** formato KVT v1, dependencias, APIs previas, scripts experimentales, separación Python/STM32 y ausencia de lógica funcional DALI en Python. No se configuró ni abrió UART, ni se enviaron telegramas a KNX Virtual.

**Pendientes:** integrar un dueño del enlace de bytes que gestione lecturas acotadas, polling, reset por sesión y despacho/backpressure con TX ocupado; definir la representación host de errores locales sin inventar formatos KVT reservados; repetir ensayos RX/TX reales con KNX Virtual; UART y hardware.

**Próximo paso propuesto:** componer el enlace host en memoria con ciclo de vida, polling y política explícita de admisión TX, antes de elegir el driver UART físico. Mantener separados los tests automatizados y la validación experimental del adaptador.

## 008 — 2026-10-22 — Enlace host en memoria y admisión TX acotada

**Estado:** implementado y verificado por software, sin UART ni conexión real a KNX Virtual.

**Objetivo:** componer el parser y el transceiver con lecturas acotadas, polling autónomo durante la sesión, reset y manejo explícito de solicitudes mientras TX está ocupado.

**Archivos:**

- Agregado [host_link.py](host_link.py): par de extremos de bytes acotados, `MemoryHostLink`, eventos locales y contadores.
- Agregado [tests/test_host_link.py](tests/test_host_link.py): 33 pruebas nuevas (8 del par de bytes y 25 de la sesión/enlace), reutilizando el doble KNX/IP de las pruebas TX.
- Actualizados contexto maestro e instrucciones de continuidad. No se modificaron los formatos KVT, el parser ni la lógica de confirmación del transceiver.

**Composición y configuración:**

`MemoryHostLink` posee su `KnxTransceiver` y es su único llamador TX. `start()` inicia el transceiver y devuelve el extremo de bytes para la STM32 simulada. `stop()` aborta y limpia la sesión. No se debe iniciar el transceiver por separado ni usar su API TX desde otro llamador mientras el enlace lo posee.

Ejemplo de configuración de software (ilustrativo, no define buffers ni tiempos UART):

```python
link = MemoryHostLink(
    max_payload_length=64,
    frame_timeout=1.0,
    read_size=5,
    stream_capacity=128,
    tx_queue_capacity=4,
    poll_interval=0.005,
    event_capacity=8,
    client=cliente_xknx_o_doble,
)
host = await link.start()
# Productor y consumidor host trabajan concurrentemente si hay presión de buffers:
# await host.write(bytes_kvt)
# fragmento = await host.read(tamano_maximo)
# Al cerrar:
await link.stop()
```

El lado KNX de las pruebas usa un doble de cliente. La implementación normal conserva la posibilidad de usar XKNX real; no se conecta a KNX/IP hasta `start()`. El enlace en memoria no simula por sí solo KNX Virtual, STM32 física ni DALI.

**Extremos de bytes y límites:**

- `memory_pair(capacity)` crea dos buffers independientes, uno por sentido. `read(n)` devuelve como máximo n bytes y `b''` al cerrar.
- `write(bytes)` espera espacio cuando el buffer remoto se llena; serializa escritores para no intercalar sus bytes. Los datos son bytes inmutables.
- La capacidad limita los bytes retenidos por cada extremo; el input del llamador permanece fuera de ese límite. Hay contadores de lectura, escritura, descarte, pico retenido y mayor lectura.
- El reader del enlace solicita únicamente `read_size` bytes por lectura. La lista transitoria devuelta por el parser queda así ligada a una lectura acotada y a su buffer limitado.
- El host debe consumir las salidas: si no lee, RX/TX_CON aplican presión sobre el sink y las siguientes solicitudes pueden llenar la cola. No se agregan buffers ilimitados para ocultar esa condición.

**Polling:**

- Hay una tarea de lectura independiente del despacho TX; valida y encola frames sin esperar la confirmación KNX.
- El reader conserva **una lectura pendiente** mientras espera hasta `poll_interval`. Si no hay datos, llama `parser.poll()` y despacha también los frames recuperados por expiración.
- No cancela/recrea el read en cada tick, evitando perder una lectura que termine junto al vencimiento del polling.
- Con datos nuevos, `parser.feed()` también evalúa el plazo. El polling continúa aunque TX espere una confirmación o el consumidor de salidas sea lento.

**TX ocupado, FIFO y diagnósticos:**

- Solo admite TYPE TX_REQ y TP estructuralmente válido a la cola. Los errores CRC/versionado/framing permanecen en los contadores del parser; no se confía en un SEQ de una trama que no pasó la validación KVT.
- `tx_queue_capacity` limita los frames **en espera**, además del que procesa el worker. El worker llama secuencialmente a `handle_host_frame()`, manteniendo una sola transmisión KNX activa.
- Si se llena la cola se rechaza la nueva solicitud, con `HostLinkEvent(session, sequence, "queue_full")` cuando hay lugar en la cola de eventos. Los frames ya admitidos conservan su orden FIFO.
- Un `TxBusyError` inesperado de otro llamador se registra localmente sin reintento. No se reenvían telegramas para ocultar ocupación o errores de transporte.
- Tras timeout o resultado incierto, se conserva el bloqueo del transceiver; las solicitudes posteriores producen eventos `TxUnavailableError`, sin confirmaciones ficticias. La recuperación requiere cerrar y abrir otra sesión con cierre KNX exitoso.
- `events` es una cola Python acotada: no representa paquetes `ERROR`/`STATUS` sobre KVT. Si se llena, aumenta `events_dropped`; los contadores siguen siendo observables. Cada evento lleva identificador de sesión.
- `rejected` cuenta rechazos de entrada (tipo/TP o cola llena); `tx_errors` cuenta excepciones de despacho; `completed` cuenta resultados TX entregados, incluido status `02`, no éxito funcional. `discarded` cuenta solicitudes en espera/activas abortadas al cerrar. También se registran lecturas, polls, encolados y pico de cola TX.

**Reset y cierre de sesión:**

- Cerrar cualquiera de los extremos aborta ambos, descarta sus buffers y despierta lecturas/escrituras bloqueadas. Una escritura cancelada también aborta el par para no continuar una trama parcialmente enviada.
- El enlace detecta EOF y programa su limpieza sin esperar `stop()` desde la propia tarea que debe cancelar. `await link.wait_closed()` permite esperar esa limpieza y observar un fallo inesperado de lectura/cierre.
- Se cancelan operaciones pendientes, se vacía la cola TX con diagnóstico de sus SEQ y se hace `parser.reset()`. El cierre no promete drenar/entregar solicitudes pendientes.
- Una nueva sesión obtiene extremos nuevos e incrementa `session`; los extremos viejos siguen cerrados. Fragmentos, solicitudes en espera y respuestas sin consumir no pasan de una sesión a otra.
- Los eventos anteriores están disponibles después del cierre y se limpian al siguiente `start()`, contabilizando lo descartado. Los contadores del enlace y del parser se conservan.
- Arranque/cierre repetidos son idempotentes. La limpieza se protege frente a cancelación del llamador de `stop()` y se completa antes de propagar esa cancelación. Un cierre fallido queda observable y no permite reutilizar la sesión KNX incierta.
- Un fallo inesperado del reader/worker cierra la sesión y se expone por `wait_closed()`; no deja el enlace aparentemente activo con una tarea muerta.

**Pruebas ejecutadas:** desde `KNXBridge`, Python 3.13.15 y XKNX 3.20.0, fuera del sandbox por los sockets internos de asyncio en Windows. KNX/IP está simulado.

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -p test_host_link.py -v
```

Resultado inicial: 28 pruebas correctas (`OK`, 13,694 s), antes de agregar las comprobaciones adicionales de cancelación, presión bidireccional y configuración.

**Resultados intermedios y correcciones de pruebas:**

- La primera regresión de 154 pruebas tuvo un timeout del lector de resultados de un ensayo de diez transmisiones con buffers de 8 bytes, y una expectativa demasiado estricta sobre la cancelación de read al cerrar. No se registran como pruebas negativas exitosas: fueron problemas encontrados durante la verificación.
- El ensayo de buffers pasó aislado en 1,638 s, cerca de su guardia original de 2 s. Se amplió **solo esa guardia de prueba** a 10 s para no convertirlo en un benchmark de latencia Windows/debug; no se cambiaron los timeouts del transceiver.
- Se agregó sincronización explícita para comprobar una lectura pendiente al cerrar. La siguiente regresión dejó únicamente la expectativa de cancelación: el read podía terminar correctamente por EOF porque `close()` lo despierta antes de cancelar el reader.
- La comprobación final exige que el read pendiente termine exactamente una vez, por EOF o cancelación, y verifica que los ticks de polling no lo cancelan durante la sesión. No se cambió la política de cierre para satisfacer la prueba.

Verificación completa final:

```powershell
.venv/Scripts/python.exe -B -m unittest discover -s tests -q
```

**Resultado final:** **154 pruebas correctas** (`OK`, 19,980 s): las 121 previas y 33 nuevas del enlace. Sintaxis compilada adicionalmente en memoria, sin generar bytecode.

**Cobertura nueva:**

- Comunicación bidireccional, lecturas acotadas, presión de buffer, escritores serializados y límites de configuración.
- Lectura cancelada sin consumo de datos; escritura parcial cancelada que aborta el par; cierre que despierta lectura/escritura y descarta bytes.
- TX_REQ fragmentado, solicitudes concatenadas, FIFO, SEQ `FF/00`, CRC inválido y tipos/TP rechazados localmente.
- Polling sin tráfico y durante TX pendiente, rescate de un frame retenido detrás de una longitud plausible, y read persistente sin cancelación por tick.
- Cola TX llena con rechazo de la nueva solicitud y SEQ identificado; ocupación inesperada sin reintentos; timeout con bloqueo de las peticiones siguientes; RX durante espera TX.
- Eventos acotados y conteo de pérdidas; presión en ambos sentidos con diez transacciones, buffers de 8 bytes y lecturas de 3 bytes en el enlace.
- Reset parcial y extremos nuevos, cancelación de TX activa/cola sin replay, ausencia de respuestas viejas y cierre con salida bloqueada.
- Arranque/cierre repetidos, cancelación de start/stop, ausencia de tareas propias tras cierre, fallos simulados de lectura/despacho/arranque/cierre y prohibición de reutilizar el cliente tras cierre fallido.

**Qué se preservó:** KVT v1 y sus estados, dependencias, scripts experimentales, separación Python/STM32, validación TP y confirmaciones de enlace. No se incorporaron UART física ni interpretación de GA/DPT/mapping/DALI.

**Pendientes:** validación experimental del adaptador con KNX Virtual real; definición del protocolo de errores locales hacia STM32 (los eventos actuales son solo Python); selección/configuración de UART y hardware. El backpressure de este par de memoria no demuestra flow control UART ni dimensionamiento de buffers en STM32. Se mantienen los límites de correlación de duplicados tardíos idénticos y de resincronización por CRC.

**Próximo paso propuesto:** ejecutar y registrar los ensayos manuales RX/TX del adaptador con KNX Virtual antes de elegir el transporte físico. Preparar una entrada de composición y documentación de ejecución reproducible con los límites y políticas actuales; decidir por separado cómo representar errores locales sobre el enlace host.


## 009 — 2026-10-22 — Incorporación al repositorio Git del proyecto

**Estado:** integración local preparada en la rama `software/import-knxbridge`; sin commit, push ni fusión remota.

**Objetivo:** incorporar los avances Python al repositorio existente de hardware/firmware, preservando historial, arquitectura y copia original.

**Estado encontrado:** `KNXBridge/` ya estaba copiada dentro del repositorio indicado por el usuario. Sus 22 archivos de código, pruebas y documentación coincidían byte por byte (SHA-256) con la copia de desarrollo. No se sobrescribieron ni duplicaron esas fuentes. Git mostraba únicamente esa carpeta nueva sobre `main`; no había cambios previos en los archivos versionados.

**Cambios de integración:**

- Creada la rama local `software/import-knxbridge`.
- Agregados `KNXBridge/README.md`, `KNXBridge/requirements.txt` y `KNXBridge/AGENTS.md`. La dependencia queda fijada en `xknx==3.20.0`, sin actualización ni instalación durante la integración.
- El README explica entorno, recreación de `.venv`, pruebas y ensayos manuales; distingue pruebas negativas exitosas, dobles de KNX/IP y validación física pendiente.
- El `.gitignore` raíz ya excluía `.venv/`, `__pycache__` y bytecode. Se verificó con `git check-ignore`; no fue necesario modificarlo. Las copias locales de esos directorios no forman parte de la importación versionable.
- Actualizados README e instrucciones raíz, arquitectura, catálogo de protocolos y `software/pc_bridge/README.md` para enlazar a la única implementación activa en `KNXBridge/`.
- Agregado ADR 0003 sobre la incorporación de KVT v1. El ADR 0002 conserva su texto como histórico y señala qué parte queda superada para Python; UART física, retorno MCU→PC y errores hacia firmware continúan abiertos.
- Actualizados esta bitácora y la nota inicial del contexto maestro. El código y las pruebas existentes se conservaron; los cambios posteriores a la comparación de hashes afectan documentación de integración.

**Diferencia documental resuelta:** el repositorio anterior decía que no existía puente Python importado y estudiaba alternativas de framing/NCN5121. Se incorporó la decisión explícita del usuario y la implementación KVT v1 verificada, sin atribuir compatibilidad NCN5121 ni convertir resultados Python en evidencia de UART/STM32/DALI. No se modificaron fuentes de hardware o firmware, liberaciones de fabricación, licencias ni CI.

**Verificaciones ejecutadas:**

- Comparación SHA-256 de los 22 archivos recibidos, antes de agregar la entrada y actualizar el contexto: idénticos.
- `git status --short`: carpeta Python nueva y cambios documentales de integración; rama local confirmada.
- `git check-ignore KNXBridge/.venv/pyvenv.cfg KNXBridge/__pycache__/host_protocol.cpython-313.pyc`: ambas rutas ignoradas.
- `git diff --check`: sin errores de espacios en los cambios versionados.
- Suite ejecutada con Python 3.13.15/XKNX 3.20.0 del entorno preexistente, seleccionando explícitamente su ejecutable, y **directorio de ejecución en el KNXBridge del repositorio nuevo**. No se dependió de activar el entorno copiado ni se instalaron dependencias.

Invocación de pruebas (el ejecutable local se seleccionó con ruta explícita):

```powershell
& $pythonExistente -B -m unittest discover -s tests -q
```

**Resultado:** **154 pruebas correctas** (`OK`, 24,084 s) sobre las fuentes del repositorio nuevo. Ejecución fuera del sandbox para los sockets internos de asyncio; KNX/IP simulado, sin UART. La variable ilustrativa `pythonExistente` representa el intérprete utilizado, no una configuración compartida del repo. Para recrear el entorno y repetir las pruebas, seguir `KNXBridge/README.md`.

**Preservado:** copia original intacta como respaldo, KVT v1, frontera Python/STM32, scripts experimentales y estado de hardware/firmware. No se crearon commits ni se publicaron cambios. Los requisitos fijan XKNX, pero no son todavía un lock de todas las dependencias transitivas.

**Pendientes:** revisar el diff y crear el commit de integración cuando corresponda; repetir los ensayos RX/TX con KNX Virtual real; decidir errores locales hacia STM32 y UART física. La CI existente no se amplió en esta incorporación.

**Continuidad:** usar el repositorio nuevo como carpeta activa de trabajo; mantener la copia original como respaldo. Registrar los siguientes incrementos en esta bitácora del repositorio.


## 010 — 2026-10-22 — Integración en main y conciliación documental

**Solicitud:** el usuario pidió integrar la rama en `main` y publicar allí los avances.

**Estado registrado antes del commit de merge:** contenido integrado, conflictos resueltos y comprobaciones aprobadas. El identificador y resultado de publicación se verifican en el historial Git y el remoto.

**Historia preservada:** el commit Python `1cf0825` y el nuevo commit de main `68ac692` descienden de `d12c7be`. Se actualizó main al remoto y se integró la rama sin reescribir ninguno de esos commits. No se usó force-push.

**Resolución:** cinco conflictos en AGENTS, README, ADR 0002, catálogo de protocolos y referencia al puente PC. La documentación remota indicaba que faltaban fuentes Python; la integración aporta esas fuentes. Se conservó la evidencia anterior como histórica, se enlazó ADR 0003 y se dejó explícito qué está implementado en software y qué sigue pendiente en UART/STM32/DALI. Se aclaró la misma diferencia en arquitectura y en la descripción KVT recuperada. Los nuevos archivos de archivo, fixtures, tests y herramientas de main se conservan.

**Verificación previa al commit:** Python 3.13.15/XKNX 3.20.0 del entorno existente; fuentes del repositorio integrado. Ejecución fuera del sandbox por los sockets internos de asyncio; sin KNX/IP real ni UART.

- Desde `KNXBridge`: `python -B -m unittest discover -s tests -q`: **154 pruebas correctas**, 8,586 s.
- Desde la raíz: `python -B -m unittest discover -s tests/unit -p "test_*.py" -v`: **6 pruebas correctas**, 0,001 s.
- Desde la raíz: `python -B tools/verify_hardware.py --check-import`: correcto; 55 componentes, 135 pads conectados, 4 hojas y **90 fuentes preservadas**, permitiendo normalización LF. Es comprobación de archivos, no ERC/DRC actual, mediciones ni prueba en placa.
- Conflictos Git resueltos; revisión de espacios preservando los saltos de línea Markdown históricos de dos espacios.

**Límites:** no se modificó la implementación Python ni las fuentes hardware/firmware para resolver el merge. Las pruebas documentales y los archivos de materiales incorporados no sustituyen la validación real KNX Virtual/UART/DALI. Publicación de main autorizada expresamente por el usuario; no se cambia el alcance del protocolo ni se acredita compatibilidad NCN5121.


## 011 — 2026-10-22 — Preparación de validación real KNX Virtual sobre main

**Estado:** en curso; RX/TX pendientes de ejecución y observación del usuario.

**Base:** `main` en `130f46f2cec2aebb0b0cb9505930eaf65299f5e7`, sin cambios locales al iniciar el pedido. Python 3.13.15 y XKNX 3.20.0 comprobados con el ejecutable de `.venv` del repositorio. No se reinstalaron dependencias ni se modificaron scripts.

**Preparación:** [hoja de resultados](validation/2026-10-22-main-130f46f/RESULTADOS.md) con pasos, rutas de captura, criterios y estado pendiente por caso. Se ejecutará primero `knx_transceiver_rx_test.py` con acciones ON/OFF en D4 CH4 y después `knx_transceiver_tx_test.py`, que emite un único feedback ON con `SEQ=2A`.

**Por registrar:** conexión e IA, TP/KVT ON/OFF, secuencias, cierre RX, TX_REQ/TX_CON, contadores, Tracer/D4 y estado de D7 CH2. Las salidas esperadas de la hoja no son resultados medidos. RX y TX no se ejecutaron por el asistente en esta preparación.

**Límites:** no UART/STM32/DALI físicos; `L_Data.con` es confirmación local de enlace. Se conservarán advertencias y fallos y se distinguirán resultados de consola de observaciones visuales del usuario. Los logs quedarán locales para revisión; este pedido no ejecuta commit/push de resultados.


## 012 ? 2026-11-05 ? Retoma de validaci?n real KNX Virtual

**Estado:** en curso; conexi?n RX y ensayos ON/OFF/TX pendientes de observaci?n.

**Base revisada:** main local `130f46f`, Python 3.13.15 y XKNX 3.20.0 disponibles con el ejecutable del entorno del repositorio. Los ?nicos cambios locales previos corresponden a documentaci?n de la validaci?n pendiente. No se modific? c?digo ni se ejecutaron scripts KNX en esta preparaci?n.

**Registro nuevo:** [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md). La hoja de octubre se conserva; no contiene logs RX/TX ni evidencia de una ejecuci?n completada. Los logs nuevos usar?n la carpeta de noviembre.

**Secuencia:** abrir KNX Virtual con la topolog?a acordada, cerrar ETS y otros clientes, iniciar RX y comprobar conexi?n/IA antes de pulsar D4 CH4. Luego observar ON/OFF y cierre; reci?n despu?s probar TX de feedback ON a 0/0/3. Registrar salidas y observaciones del usuario sin atribuir UART/STM32/DALI f?sicos.

## 013 — 2026-11-05 — Recuperación de D4 en KNX Virtual

**Estado:** dirección y aplicación de D4 recuperadas según capturas del usuario. Validación RX/TX de main todavía pendiente.

**Incidencia:** descargas fallidas; en un intento apareció el aviso BCU/BAU. Se consultó el workaround oficial de KNX Virtual y se guio una reinicialización con respaldo del estado local, seguida de descarga de dirección y aplicación de D4. No se afirma que el asistente ejecutó el procedimiento ni se diagnosticó una contraseña real.

**Resultado observado:** D4 KliX, SN 00FA-00250400, en 1.0.1, ProgVersion v1.0 y Status Loaded. D20 permanece Loaded en 1.0.255. D7 aún aparece Unloaded en 15.15.255. La recuperación no valida los enlaces de grupo, el transceiver Python ni DALI.

**Evidencia y secuencia:** [registro de recuperación](validation/2026-11-05-main-130f46f/RECUPERACION_KNX_VIRTUAL.md) y captura final conservada en esa carpeta.

**Próximo paso:** comprobar objetos 31/33 de D4 CH4 para 0/0/2 y 0/0/3; recuperar D7 por separado manteniendo CH2 desvinculado. Después retomar el ensayo RX/TX con capturas de consola y Tracer. No se modificó código ni se ejecutaron nuevas pruebas automatizadas en este registro documental.

## 014 — 2026-11-05 — Recuperación del banco y comprobación de grupos ETS

**Estado:** según capturas del usuario, D4, D7, D0 y D2 están Loaded v1.0 con IA 1.0.1, 1.0.2, 1.0.3 y 1.0.4 respectivamente. D20 está Loaded v1.0 en 1.0.255. Este resultado actualiza el estado de D7 registrado en la entrada 013.

**Configuración observada en ETS:** D4 CH4 objeto 31 en 0/0/2 y objeto 33 en 0/0/3, ambos de 1 bit. D7 conserva CH1 en 0/0/1 y CH2, objetos 11/12, sin direcciones de grupo. El usuario informó una descarga completa a los dispositivos del proyecto; el asistente no la ejecutó.

**Evidencia:** tres capturas adicionales conservadas y descritas en el [registro de recuperación](validation/2026-11-05-main-130f46f/RECUPERACION_KNX_VIRTUAL.md).

**Pendiente:** cerrar ETS para iniciar RX, comprobar conexión/IA, observar ON/OFF de D4 CH4 y luego TX de feedback con su confirmación y respuesta visual. La configuración visible no valida tráfico, ausencia de actuación de D7 durante el ensayo ni UART/STM32/DALI físicos. No se modificó código ni se ejecutaron pruebas automatizadas; cambios documentales locales, sin commit/push.

## 015 — 2026-11-05 — Conexión RX inicial y terminación sin causa determinada

**Resultado parcial:** el listener ejecutado por el usuario mostró conexión con IA 1.0.255. Se conservó rx-recuperacion.log y se actualizó la [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md).

**Incidencia:** PowerShell presentó el INFO de XKNX como NativeCommandError al combinar stderr con Tee-Object; luego la consola compartida volvió al prompt. La consulta posterior no encontró python.exe activo. No hay traceback ni mensajes de cierre en el log; la causa de terminación permanece sin determinar. No se atribuye este resultado a un defecto del adaptador ni se valida cierre controlado.

**Pendiente:** repetir con ejecución directa y Start-Transcript; comprobar permanencia del listener antes de ON/OFF. No se recibieron tramas KVT ni se ejecutó TX. Sin cambios de código, nuevas pruebas automatizadas ni commit/push.

## 016 — 2026-11-05 — RX real ON/OFF a 0/0/1

**Resultado:** el usuario repitió el listener original y recibió dos KVT RX_IND (TYPE=01), SEQ 00 y 01, origen 1.0.1, destino 0/0/1, APDU 00 81 y 00 80. Se copió el log actual a rx-ga001-on-off.log. El comando reutilizó el nombre del primer intento, cuyo archivo quedó reemplazado; su observación histórica permanece en la entrada 015.

**Comprobación offline:** parse_host_frame y validate_tp_frame aceptaron ambas tramas; CRC KVT, longitud TP de 9 bytes y check TP válidos. Dos secuencias consecutivas observadas. No se abrió una conexión KNX desde el asistente ni se cambió código.

**Interpretación del ensayo:** recepción real y entrega KVT al host simulado observadas para 0/0/1 (asociada a D4 CH1 en ETS). No valida aún D4 CH4, cuyo comando esperado es 0/0/2. El retorno al prompt sin contadores ni mensajes finales no permite validar cierre ordenado ni atribuir una causa.

**Siguiente paso:** repetir ON/OFF de D4 CH4 usando un nombre nuevo para el log; comprobar 0/0/2 antes de TX. Detalle y bytes en la [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md). TX, Tracer, UART/STM32/DALI siguen pendientes. Sin commit/push.

## 017 — 2026-11-05 — RX D4 CH4 validado y cierre manual confirmado

**Resultado real:** rx-ch4-01.log contiene ON y OFF de origen 1.0.1 a 0/0/2, RX_IND TYPE=01, secuencias 00/01. Payload TP: BC 10 01 00 02 E1 00 81 30 y BC 10 01 00 02 E1 00 80 31.

**Validación offline:** parse_host_frame y validate_tp_frame aceptaron ambos frames KVT, verificando CRC, longitud TP de 9 bytes y check TP. Coinciden con el banco D4 CH4 esperado. No se modificó código ni se abrió otra conexión desde el asistente.

**Cierre:** el usuario confirmó que terminó con Ctrl+C. Se registra cierre manual y se descarta inferir una terminación espontánea por el solo retorno al prompt. El log no muestra contadores finales ni limpieza interna; ese detalle no queda verificado.

**Siguiente paso:** TX de feedback ON a 0/0/3 con SEQ=2A, confirmación local y observación de Tracer/D4/D7. Detalle en la [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md). TX y UART/STM32/DALI físicos pendientes. Sin commit/push.

## 018 — 2026-11-05 — TX feedback ON confirmado y observado en D4

**Resultado real:** el script TX emitió la solicitud histórica a 0/0/3 desde 1.0.255, SEQ=2A, y recibió TX_CON TYPE=03, misma SEQ=2A, payload 00. Validación offline: CRC KVT de ambos frames y estructura/check TP de la solicitud válidos.

**Contadores:** TX accepted=1, ok=1; confirm_errors, timeouts, ignored_confirmations, rejected_confirmations, local_errors y output_errors en cero. RX de esta instancia: delivered/rejected/dropped/output_errors en cero. Log con contadores finales y retorno al prompt, sin traceback registrado.

**Observación visual:** el usuario informó que se encendieron en rojo y quedaron. La captura de D4 muestra la fila CH4 con etiquetas 0 y 1 rojas. El script solo envía ON, sin OFF posterior. Se conservó tx-feedback-on-d4.png junto al log tx-feedback-on-01.log y se actualizó la [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md).

**Alcance y pendientes:** RX ON/OFF, TX ON y asociación de confirmación KVT comprobados para este banco virtual. Falta Tracer y observación de D7 CH2; no se valida UART/STM32/DALI ni READY. Sin cambios de código, nueva emisión desde el asistente ni commit/push.

**Aclaración posterior de la entrada 018:** el usuario no observó D7 CH2 durante TX. Se registra expresamente como no observado. Se prepara repetición dirigida con observación de estado previo/posterior y Tracer, usando tx-feedback-on-02.log; todavía pendiente. El resultado positivo de la solicitud/confirmación y feedback de D4 no cambia.

## 019 — 2026-11-05 — TX repetido, recepción en Tracer y observación de D7

**Resultado:** segunda ejecución manual del script TX, log tx-feedback-on-02.log. Mismos TX_REQ/TX_CON históricos con SEQ=2A y status=00; accepted=1, ok=1, sin errores ni timeouts en contadores. Son dos sesiones separadas con una solicitud cada una, no concurrencia ni reintento automático.

**Tracer:** la captura del usuario muestra Nr. 1, D4, HC=6, BUS=AL, AES=-, GA=0/0/3. Se guardó tx-feedback-on-02-tracer.png. Esto verifica recepción por la aplicación virtual de D4 además de la confirmación local.

**D7:** el usuario informó «No vi nada en d7». Se registra ausencia de cambios visuales advertidos durante esta repetición, con la limitación de no contar con estado previo explícito de CH2 ni captura completa de D7. No se convierte esa observación en prueba de ausencia absoluta de procesamiento; la configuración ETS de CH2 sin GA ya estaba documentada.

**Balance:** RX ON/OFF y TX feedback ON con confirmación asociada comprobados en el banco virtual de main 130f46f. La [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md) conserva evidencia y límites. Ampliaciones: TX OFF, más ciclos RX y contadores de cierre RX. UART/STM32/DALI, READY y carga pendientes. Cambios documentales, sin nueva emisión desde el asistente, cambios de código ni commit/push.

## 020 — 2026-11-05 — Ensayo TX OFF preparado con regresión

**Cambio:** knx_transceiver_tx_test.py incorpora --state on/off (on por defecto), conserva el vector ON histórico y añade el vector OFF literal a 0/0/3 con SEQ=2A. Un envío y cierre por ejecución; sin cambios al transceiver productivo, KVT v1 ni frontera Python/STM32. README y nota inicial del contexto maestro actualizados; registro experimental ampliado con el procedimiento OFF pendiente.

**Pruebas:** tests/test_knx_tx.py añade ciclo OFF completo y confirmación ON que no completa una solicitud OFF. Comando desde KNXBridge: .venv/Scripts/python.exe -B -m unittest discover -s tests -q; 156 pruebas en 6.218 s, OK. Aviso asyncio de tarea de 0.100 s conservado como diagnóstico, sin fallos. Comprobación offline adicional del script con adaptador simulado: selección ON por defecto y OFF, cierre y rechazo de CLI inválida antes de conectar, OK. git diff --check sin errores de whitespace; Git avisa normalización CRLF/LF.

**Vector OFF previsto:** TX_REQ A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 80 CE 1B 08. CRC y check TP comprobados offline. Confirmación positiva esperada igual a la del ON para mismo SEQ/status; no se atribuye resultado real hasta ejecutarlo.

**Pendiente:** usuario ejecutará --state off, guardando tx-feedback-off-01.log y observando D4 CH4, D7 y Tracer. No se emitió OFF real desde el asistente. UART, STM32/DALI físicos y READY pendientes. Cambios locales sin commit/push.

## 021 — 2026-11-05 — TX feedback OFF confirmado y apagado de D4 observado

**Resultado real:** el usuario ejecutó --state off. tx-feedback-off-01.log coincide con el TX_REQ OFF comprobado y contiene TX_CON TYPE=03, SEQ=2A, payload=00. TX accepted=1, ok=1; todos los contadores de error, timeout y confirmaciones ignoradas/rechazadas en cero. RX de esta instancia en cero. Contadores finales y retorno al prompt observados, sin traceback registrado.

**Observación:** el usuario informó «El d4 se apagó pero no vi nada en d7». Se registra apagado del feedback de D4 y ausencia de cambios advertidos en D7 con alcance visual limitado. No se recibió captura de D4 ni del Tracer de este OFF; la evidencia de Tracer disponible corresponde a ON.

**Balance:** banco virtual con RX ON/OFF y TX feedback ON/OFF confirmados; detalle en la [hoja de resultados](validation/2026-11-05-main-130f46f/RESULTADOS.md), contexto actualizado. No se modificó código ni se repitió la suite; últimas 156 pruebas aprobadas en la entrada 020. Pendientes adicionales: más ciclos RX, contadores de cierre RX, captura Tracer OFF. UART/STM32/DALI físicos y READY pendientes. Sin commit/push.

## 022 — 2026-11-09 — Retoma y preparación de RX repetido con cierre

**Base revisada:** main 130f46f, con cambios locales de la sesión anterior; no se hicieron commit/push. Los casos básicos RX y TX ON/OFF permanecen documentados como observados el 2026-11-05. Última suite: 156 pruebas aprobadas; no se repitió sin cambios nuevos de código.

**Preparación:** nueva [hoja de resultados](validation/2026-11-09-main-130f46f/RESULTADOS.md) para cinco ciclos RX ON/OFF de D4 CH4 a 0/0/2 y contadores al cerrar. Se indica ejecución directa del listener con Start-Transcript, Ctrl+C una vez y Stop-Transcript posterior, conservando los registros anteriores.

**Estado:** ensayo aún no ejecutado por el usuario en esta sesión; no se abrió conexión KNX desde el asistente. Se registrarán los bytes, continuidad de secuencias, cantidad, contadores y cierre antes de afirmar éxito. No es una prueba bajo carga. UART/STM32/DALI, READY y captura Tracer OFF siguen pendientes. Sin cambios nuevos de código.

## 023 — 2026-11-09 — Cuatro ciclos RX válidos y cierre con contadores

**Evidencia:** salida de consola aportada por el usuario, ocho KVT RX_IND de D4 CH4 a 0/0/2, cuatro ON/OFF alternados y SEQ 00–07. El usuario informó intervalos distintos a dos segundos y varias mediciones; solo se registra la ejecución visible, sin imponer el total de diez eventos del procedimiento inicial.

**Validación:** parse_host_frame y validate_tp_frame aceptaron los ocho frames; CRC KVT, longitud y check TP correctos. Contadores delivered=8, rejected=0, dropped=0, output_errors=0, coherentes con las ocho líneas KVT. Contadores finales y Programa finalizado. visibles antes del prompt.

**Captura y límites:** Start-Transcript no guardó salida nativa Python; su archivo se conserva íntegro. Se guardó un extracto identificado del mensaje del usuario y rx-validacion-offline.json junto a la [hoja de resultados](validation/2026-11-09-main-130f46f/RESULTADOS.md). No se midieron intervalos, latencias ni cantidad independiente de pulsaciones emitidas: no se atribuye pérdida ni rendimiento bajo carga. No hace falta repetir solo por el ritmo irregular.

**Estado:** funcionalidad RX repetida y cierre observados, sin cambios de código ni nueva suite. UART/STM32/DALI físicos, READY y captura Tracer OFF pendientes. Sin commit/push.

## 024 — 2026-11-09 — Arquitectura consolidada para entrega de firmware

**Pedido:** concretar la arquitectura en un MD, commitear y publicar en main para el compañero que implementará STM32.

**Entrega:** docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md, revisión A; capas, pines, tareas/colas estáticas, ownership, estado deseado/observado, arbitraje, brillo, DALI, UART/KVT, memoria, fases, bloqueos y 28 criterios de aceptación. ADR 0004 registra precedencia y decisiones; README raíz, índice de arquitectura, configuración y build apuntan al documento. La antigua arquitectura de un equipo/otras tareas queda superada.

**Límites:** no se modificó firmware ni hardware. B1 READY/ERROR wire y datos B2–B6 de mapping/direcciones/perfil temporal/calibración/cableado quedan identificados sin inventarlos. Nuevos presupuestos, créditos y política de equivalentes de banda son diseño a verificar, no mediciones.

**Comprobaciones:** seis archivos/25 enlaces locales, fences y Unicode; cinco KVT y dos cEMI válidos; sumas de memoria y colas coherentes; seis tests documentales KVT aprobados; diff --check sin errores. Publicación documental autorizada en main, sin incluir implícitamente los cambios locales previos de código/logs de validación. Este registro local conserva esa separación; el ADR acompaña al commit documental.

**Publicación verificada de la entrada 024:** commit b8056595454e00fc63b30d4675e6ff2b1ab4cd39, «docs: consolidar arquitectura V1 para firmware STM32», enviado a origin/main el 2026-11-09. git ls-remote confirmó exactamente el mismo SHA en refs/heads/main. Se publicaron seis archivos documentales; los cambios previos de KNXBridge y sus registros locales permanecen sin commit.

## 025 — 2026-11-09 — Modelo lógico de sesión host y compuerta READY

**Incremento KNX/PC:** host_session.py agrega OFFLINE/SYNCHRONIZING/WAIT_READY/ACTIVE/RECOVERING, consultas/snapshots inmutables y correlación local por contexto. Deadline absoluto inyectable, sin renovación por consultas o INITIALIZING. READY con fallos de intentos puede habilitar con configuración completa; no se interpreta como apagado DALI verificado. Invalidación por desconexión/reset/TX incierto/fallo, cierre y contadores acumulativos.

**Admisión:** validación estructural de RX_IND/TX_REQ y autorización solo en ACTIVE, sin guardar bytes para replay ni interpretar GA/DPT. API no entrega por sí sola ni se instala automáticamente en MemoryHostLink/KnxTransceiver. TX_CON/control tienen ruta separada. El adaptador de control futuro debe respetar correlación/epoch reales y conectar ambas direcciones y el ciclo de vida.

**Pruebas:** tests/test_host_session.py añade 24 casos. Comando .venv/Scripts/python.exe -B -m unittest discover -s tests -q: 180 pruebas en 2.036 s, OK. Correlaciones antiguas, contexto nuevo, timeout sin tráfico, no renovación del plazo, READY degradado, config incompleta, reset, descarte sin replay, frames inválidos y límites de la API comprobados sin red/MCU. No se cambió el adaptador productivo ni se abrió KNX Virtual desde el asistente.

**Documentación:** HOST_SESSION.md, README y nota del contexto actualizados. B1 sigue abierto: sin payloads STATUS/ERROR inventados, heartbeat ni codec wire. Pendientes: ADR compartido y composición integrada con transporte, luego UART/STM32. Cambios locales sin commit/push.

## 026 — 2026-11-09 — Sesión READY integrada al enlace host en memoria

**Cambio:** MemoryHostLink acepta session_guard optativo, exige ACTIVE antes de start y fija session_context. Comprobaciones antes de despacho/ejecución TX, salida RX/TX_CON y polling; cierre síncrono de extremos ante invalidación/contexto nuevo antes de ceder CPU. Descarte de parser, bytes/colas/salidas antiguas y tareas, sin reactivar un canal viejo aunque el modelo nuevo ya sea ACTIVE. HostSession expone su contexto lógico de solo lectura.

**Fallos y ciclo de vida:** peer cerrado, reset, desconexión KNX/IP y errores de lectura/salida/TX incierto cierran el canal protegido. TX ocupado y confirmación negativa se distinguen de incertidumbre. Stop normal cierra su contexto; recuperación conserva causa y limpieza vieja no borra un contexto nuevo. Suscripciones de conexión retiradas al terminar. El cierre aborta y puede descartar TX_CON todavía no consumido; B1 debe resolver el informe binario de incertidumbre.

**Pruebas:** tests/test_host_link_session.py añade 25 casos integrados con dobles KNX/control. Incluye READY inicial/config incompleta, RX/TX fragmentado, fallos de init, colas/fragmentos/confirmaciones antiguas, nuevo ACTIVE antes de limpieza, carrera de cierre de peer con TX en cola, backpressure RX, desconexión, timeout y errores de arranque/envío/lectura provocados, callbacks y cierre explícito. Comando .venv/Scripts/python.exe -B -m unittest discover -s tests -q: 205 pruebas en 2.286 s, OK. Los fallos simulados son negativos intencionales comprobados. diff --check sin errores de whitespace.

**Documentación y límites:** HOST_SESSION.md, README y nota inicial del contexto actualizados. Control READY tipado fuera de banda en este banco; no se inventaron payloads STATUS/ERROR ni se modificó firmware. Modo sin guard y scripts KNX directos conservan el comportamiento previo. No hubo nueva conexión real KNX/UART/MCU. B1 y ensayo físico siguen pendientes. Cambios locales sin commit/push.

## 027 — 2026-11-09 — Publicación conjunta de cambios KNX pendientes

**Autorización:** el usuario pidió subir todos los cambios realizados. Se publican en main los cambios de código, pruebas, documentación y evidencia KNX que habían quedado locales, después de b805659.

**Contenido:** TX de feedback ON/OFF; HostSession y su compuerta/correlación/deadline; composición optativa con MemoryHostLink, ciclo de vida y descarte entre contextos; 24 pruebas de modelo y 25 de integración, además de dos regresiones OFF. Guía, README/contexto, bitácora y registros de recuperación/validación del 22 de octubre, 5 y 9 de noviembre, con logs/capturas y límites de observación preservados. Arquitectura/ADR 0004 actualizados en su estado de software, sin modificar contratos ni hardware.

**Verificación previa:** main sin divergencia respecto de origin/main b805659. Suite KNXBridge: 205 pruebas en 2.429 s, OK. Suite documental raíz: 6 pruebas, OK. Los fallos simulados forman parte de negativos intencionales. Se revisaron integridad KVT de logs, JSON, enlaces Markdown y ausencia de patrones de claves en logs. No se abrieron KNX/IP, UART o MCU reales durante estos checks. Se conserva la evidencia original incluso cuando PowerShell no capturó salida nativa.

**Alcance:** B1 de READY/ERROR binarios sigue abierto; guard optativo en memoria no acredita UART/firmware. No se incluyen entornos virtuales, cachés o builds ignorados. Publicación por commit normal y push a origin/main, sin force-push; el SHA remoto se verificará tras el envío. Esta entrada forma parte del commit para dejar el árbol limpio.

**Preservación de evidencia:** se añadieron atributos Git -text/-whitespace para logs/transcripts de validation, conservando codificación, CRLF y espacios originales. El transcript de PowerShell contiene un espacio final en Configuration Name vacío; se conserva sin editar en vez de tratarlo como error del código. La revisión de whitespace sigue activa en fuentes/documentación. Se comprobará igualdad de bytes entre evidencia de trabajo e índice antes de commitear.
