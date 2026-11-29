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

## 028 — 2026-11-11 — Material físico y propuesta de banco LCM-40DA

**Datos del usuario:** dos LED Edison EPSXHRBF/EPSX-HRBF, comercialmente 24 W/700 mA/~35 V con descripción contradictoria de 35 W/CCT/CRI; dos drivers etiquetados LCM-40DA; direcciones cortas desconocidas. Fuente 24 V para dominio DALI, dos chapas de 20×20 cm de 3,1 y 3,6 mm, pasta térmica y propuesta de separación 2 mm de una tabla. Instrumentos confirmados: multímetro, osciloscopio y pistola IR; no termocupla confirmada.

**Análisis:** PDF aportado de ocho páginas, revisión impresa 2026-02-09, extraído y revisado visualmente en tablas DIP/especificación/dimming. Compatibilidad nominal a 700 mA y ~35 V, sin validar el LED exacto. No se aprueba térmicamente la chapa por dimensiones ni el hueco de 2 mm; IR sobre aluminio brillante no demuestra temperatura de COB. Se requiere direccionamiento comprobado antes de dos equipos y no usar la fuente de 24 V directa en DA/LED/LCM.

**Entrega local:** tests/procedures/T-LED-LCM40DA-01.md, plan P0–P7 con fuentes, límites, corriente inicial reducida propuesta, estados de firmware y mediciones. Se revisaron documentos de la rama firmware/v1-integracion-banco, que conserva B1 y banco inhibido. No se fusionó la rama ni se modificó/programó firmware, no se energizó hardware y no se ejecutaron pruebas físicas. Sin commit/push en esta preparación.

## 029 — 2026-11-11 — Campaña física detallada y commissioning desde STM32

**Correcciones del usuario:** LED confirmado de 24 W; separación chapa/tabla 25 mm, no 2 mm. Se actualiza el plan vigente; la entrada 028 conserva los datos iniciales ahora corregidos. Modelos de osciloscopio/IR no proporcionados; termocupla no confirmada. No se da por medida Ts del LED con IR de chapa.

**Alcance de banco:** el usuario indicó que la intención era asignar direcciones desde nuestra placa. Se incluye una utilidad STM32 separada de commissioning, deliberada y con un driver físicamente conectado por vez; objetivos A→0/B→1 solo se considerarán reales tras programación/lectura y persistencia verificadas. No se implementó aún y no se añade comisionado automático al arranque normal V1.

**Plan concretado:** T-LED-LCM40DA-01 revisión B, P0–P7 con entradas, repeticiones, mediciones, aceptación/parada y hoja de registro. P1: tres encendidos/cinco resets. P2: cinco pulsos de 1 ms sin drivers. P3: commissioning y diez consultas por dirección. P4: diez pares de consultas OFF y nueve encendidos de 2 s por conjunto a 350 mA, con OFF ≥10 s. P5: escalones térmicos solo con Ts/ficha y margen; criterio interno de estabilización definido. P6: independencia, entradas y fallo controlado; P7 condicionado a B1/UART/ETS.

**Límites:** 25 mm mejora el punto de partida pero no aprueba térmica por dimensiones. Umbrales internos no son límites del fabricante ni certificación IEC. Se contrastaron ficha Mean Well, referencias Microchip y medición IR de Fluke. Sin cambios/programación de firmware, sin ensayo físico, sin fusión de rama ni commit/push. La utilidad de banco será el próximo desarrollo una vez preparada la base de señales.

## 030 — 2026-11-11 — Alimentación propuesta para pruebas MCU/SWD

**Consulta del usuario:** alimentar STM32 desde ST-Link o USB. Se recomienda una única fuente USB de 5 V y ST-Link para SWD, condicionado al conector y JP7 reales. El esquema del carrier documenta J5 como Micro-USB, no USB-C. J5 alimentando módulo requiere JP7 en su ruta; USB del módulo Bluepill requiere abrir JP7 según expediente y no unir fuentes de 5 V.

**ST-Link pendiente de identificar:** VAPP/VTref de un programador original es entrada de referencia, no fuente; una eventual salida de potencia del modelo debe verificarse antes de usarla o unirla a un target alimentado por USB. Modelo/pinout y elección final del usuario todavía no confirmados. Plan T-LED-LCM40DA-01 actualizado; sin conexiones/mediciones/programación ejecutadas, sin cambios de firmware ni commit/push.

## 031 — 2026-11-11 — Preparación P0 con placa completa y ST-Link mini

**Datos aportados:** usuario confirma placa completa armada y fuente disponible. Foto del ST-Link con etiqueta mini de diez pines: SWDIO=2, SWCLK=6, GND=3/4, 3,3 V=7/8 y 5 V=9/10. No se verificaron internamente el adaptador, capacidad de corriente, función de RST ni cables completos. Se recomienda USB como única alimentación MCU y salidas de potencia del ST-Link desconectadas.

**Preparación documentada:** T-LED-LCM40DA-01 revisión C amplía P0 con conexiones J4/J6/SWD/LED, J5+JP7 propuestos, DIP todos OFF a 350 mA, separación de masas, revisión de montaje y evidencia requerida. Drivers separados del bus al cerrar P0 y durante P1/P2; commissioning posterior de uno por vez. Fuente, USB y red permanecen sin energía en esta inspección. No se declara 0/1 como direcciones existentes.

**Estado:** repaso documental, sin inspección física aprobada, mediciones, encendido ni programación de MCU. Firmware de banco P1/P2 todavía pendiente; no usar PWM de main o ELF sintético. No se modificó código/hardware ni se ejecutó la suite de software por estos cambios documentales. Sin commit/push.
## 032 — 2026-11-11 — Paso a P3 por pruebas P1/P2 informadas

**Indicación del usuario:** ir directamente a P3 porque ya realizaron pruebas P1 y P2. Se acepta avanzar sin solicitar repetición rutinaria. No se atribuyen resultados numéricos, conteos, firmware o capturas no aportados; el informe del usuario se distingue de una aceptación contrastada con este procedimiento.

**Revisión:** git fetch origin completado. La rama origin/firmware/v1-integracion-banco permanece en 0249502; documentación y fuentes de aplicación consultadas no incluyen commissioning, y su guía de dos esclavos lo excluye expresamente de V1. La utilidad separada prevista para P3 todavía no está implementada en las referencias revisadas. Se solicitó identificar el firmware actualmente cargado para continuar sobre la base real, sin fusionar ni reemplazar firmware por inferencia.

**Preparación:** plan revisión D actualiza estados P1/P2 y entrada de P3. Objetivo A→0 y B→1, de uno por vez; sin asignación ejecutada. Sin nuevas mediciones, energía de hardware, programación, cambios de código ni suite de software. Cambios documentales locales; sin commit/push.
**Aclaración posterior:** el usuario informa firmware de otro proyecto actualmente en la STM32. No se supone que implemente DALI ni reposo seguro de PA8; drivers y fuente del bus permanecen sin energía para preparar una imagen de banco. Modelo exacto de MCU e identificación/respaldo de la imagen anterior pendientes antes de grabar.

## 033 — 2026-11-11 — Fotos de banco y preparación de identificación/respaldo SWD

**Observación visual:** módulo con USB-C/familia STM32F103 y cristal rotulado 8.000, sufijo no confirmado; permanece en protoboard con conexiones ajenas. Carrier V1.0 armada pero sockets sin módulo en la foto; J4 sin cables y J6 con dos conductores. JP7 aparenta abierto, pendiente de comprobación física. LCM-40DA S/N RB37195483 con Vmax=110 V; DIP parcialmente visible, sin posición aprobada. No se certifica montaje, aislamiento ni desconexión de red mediante las fotos.

**Herramienta:** localizada STM32CubeProgrammer 2.20.0 dentro de CubeIDE instalado. Consulta de enumeración -l st-link devuelve No ST-Link detected!; no hubo conexión target, identificación de memoria, lectura de firmware, borrado ni grabación. Se revisó ayuda local y el uso de -u para respaldo. No se actualizó firmware del programador ni se alteró protección de lectura.

**Entrega:** tests/procedures/P3-PREPARACION-SWD.md con alimentación según módulo fuera/dentro de carrier, SWD por etiqueta, identificación/Flash size, respaldo de C8 condicionado a confirmación, hashes y límites del backup. Protecciones RDP no se retiran automáticamente. Preparación documental; utilidad STM32 de commissioning sigue pendiente y ninguna dirección fue asignada. Sin commit/push ni fusión de rama.
## 034 — 2026-11-11 — Firmware independiente de prueba P3 y herramientas SWD

**Pedido:** preparar el firmware de la prueba para sustituir, después de identificar y respaldar el MCU, el programa de otro proyecto. No se borró ni programó hardware. Target compilado para STM32F103C8/64 KiB Flash/20 KiB RAM con HSE 8 MHz; sufijo real del chip y reloj medido todavía pendientes.

**Implementación:** firmware/bench/p3 contiene núcleo C, protocolo, target CMSIS, runtime mínimo y linker separado. Arranque WAITING, PA8 HIGH, sin tráfico automático. Órdenes explícitas scan/assign0/assign1/verify0/verify1 por mailbox SWD; run_id por ejecución, sin cola/replay. Scan previo, OFF, INITIALISE/RANDOMISE en pares, búsqueda binaria de 24 bits, preflight por WITHDRAW para detectar otro participante antes de PROGRAM, VERIFY/QUERY_SHORT_ADDRESS, TERMINATE y diez consultas individuales. Un solo driver físico sigue siendo obligatorio; coincidencias de dirección aleatoria o silencios no prueban unicidad. new_short registra escritura intentada, no éxito por sí solo.

**Transporte:** TIM1_UP y DMA1_CH5, 38 transferencias normales a GPIOA_BSRR con semibit configurado 417 us; termina HIGH. TIM2 CH3/CH4 captura ambos flancos de PB10 invertido. HSE directo sin PLL, sin FreeRTOS/UART/KNX/entradas. SysTick solo lleva tiempos de sesión. SWD se conserva explícitamente al escribir SWJ_CFG. Perfil RX amplio de banco documentado, sin atribuir conformidad IEC ni márgenes eléctricos medidos. Deadline lógico 120 s, salida acotada y diagnóstico de errores; corte físico independiente sigue requerido.

**Herramientas/guía:** tools/build_p3.py genera HEX/BIN/ELF/mapa y hashes; tools/test_p3.py ejecuta pruebas nativas. tools/p3_bench.py lee mailbox o solicita una operación deliberada por SWD HOTPLUG y comprueba acuse por run_id; no graba Flash, no modifica Option Bytes ni retira RDP. docs/firmware/banco-p3.md explica alimentación por USB-C del módulo/JP7 abierto, respaldo, carga por ST-Link y operación. README y procedimientos enlazan la entrega. La carga de Flash se deja como comando explícito para el operador después de confirmar MCU/respaldo, sin ejecutarlo desde el asistente.

**Validación de software:** ARM GCC 13.3.1, build final sin warnings: text=3196, data=92, bss=2316 bytes (incluye reserva de stack 2048); carga Flash 3288 bytes y RAM reservada 2408 bytes, sin atribuir máximos medidos. Vectores válidos y mailbox fijo 0x20000000/88 bytes comprobados, ABI protegida por static_assert. Nativas con Zig portable oficial 0.14.1 (descarga temporal y SHA-256 verificado): 3008 comprobaciones, los 256 valores backward con variación temporal/wrap, límites de dirección aleatoria, equipos sin dirección/con dirección/ausente/múltiples, verificación y deadline; 200 posiciones de inyección para error de transporte, trama corrupta y YES numérico inválido. Pruebas Python raíz: 18 aprobadas (12 nuevas de herramienta y 6 KVT existentes). verify_hardware.py: 55 componentes, 135 pads, cuatro hojas, OK; sin nuevo ERC/DRC ni ensayo físico. Evidencia reproducible en tests/results/p3-software-20261111.json.

**Diagnósticos de desarrollo conservados:** primera compilación nativa encontró parámetro usado solo por assert eliminado por optimización; fixture corregido con validación explícita. Primer build ARM avisó stubs de syscalls arrastrados por CRT; se separó runtime C mínimo/nostartfiles, sin suprimir advertencias. Primera prueba Python tuvo expectativa No/no ST-Link con mayúscula distinta, corregida. Los fallos de transporte/corrupción inyectados son negativos deliberados y aprobados; no confundirlos con aquellos diagnósticos iniciales.

**Límites y próximo paso:** identificar MCU por SWD y contrastar inscripción/Flash, resguardar firmware anterior, cargar HEX revisado sin potencia de bus/LCM, comprobar WAITING/reposo y luego ejecutar P3 con un único LCM y bornes protegidos. Falta HIL de tiempos/respuestas y persistencia tras ciclo de energía. No se asignaron direcciones reales, no se fusionó la rama V1 ni se alteraron firmware/vendor/.ioc/esquemas originales. No se ejecutó la suite KNXBridge por no cambiar ese software; seis vectores raíz sí se ejecutaron. Cambios locales sin commit/push.
## 035 — 2026-11-11 — P3 integrado en el proyecto CubeIDE existente y OpenOCD

**Corrección de entrega solicitada:** el usuario usa STM32CubeIDE/OpenOCD y pidió trabajar sobre el proyecto ya presente en SmartHomeBridge-repo/firmware/stm32. Se reutiliza smarthouse_bridge; no se creó otro proyecto. La entrega anterior de HEX/CLI queda como alternativa, no como flujo principal.

**Revisión e integración:** .project enlaza P3_Bench (fuentes canónicas de firmware/bench/p3) y P3_Common (startup/system originales). .cproject incorpora P3_Debug con C11/-Og/-g3, símbolos STM32F103xB/HSE 8 MHz, linker del banco y runtime sin CRT. Source entries limitados al banco y las dos unidades comunes; el main/IRQ/HAL del PWM no se enlaza a P3. Debug/Release originales comparados estructuralmente con HEAD y sin cambios; Core/Src/main.c, .ioc y fuentes/vendor/hardware no se modificaron. No se fusionó la rama V1.

**Depuración y operación:** perfil compartido smarthouse_bridge P3 OpenOCD.launch selecciona explícitamente configuración/ELF P3, ST-Link/OpenOCD y script P3_OpenOCD.cfg. SWD 1000 kHz, driver nativo ST-Link DAP, reset de sistema por software sin exigir NRST; script no altera protección ni IDs esperados. p3.gdb agrega p3_status, p3_scan, p3_assign0/1 y p3_verify0/1, con guardas de firma/reloj/reposo y reanudación explícita. Estado/resultado se observa en g_p3 desde Live Expressions. No requiere Python/CubeProgrammer para cargar u operar desde el IDE.

**Validación:** tools/check_p3_cubeide.py importó y compiló el proyecto mediante STM32CubeIDE 1.19.0 en workspace temporal: 0 errores, 0 advertencias; comprobó exactamente seis objetos previstos. ELF P3_Debug: text=3764, data=92, bss=2316 bytes (reserva stack 2048 incluida), carga Flash 3856 y RAM reservada 2408 bytes; no son máximos medidos. OpenOCD 0.12 leyó el cfg y salió antes de init, sin USB/target. ARM GDB cargó ELF/macros sin target y rechazó una orden con reloj no inicializado. El BOOT leído en esa validación es contenido del ELF, no observación de MCU. Fuentes C/headers/linker del núcleo coinciden con los hashes de la prueba nativa anterior de 3008 comprobaciones; no se repitió esa suite sin cambios C. Evidencia con hashes en tests/results/p3-cubeide-20261111.json.

**Diagnósticos corregidos:** la primera importación detectó IDs nuevos con sufijo .p3 no reconocido por CubeIDE; se sustituyeron por IDs numéricos compatibles. El primer parseo OpenOCD reveló recursión entre el script HLA legado y la versión instalada; se usó el driver DAP compatible (ST-Link V2J24 o posterior según script del proveedor), sin parchear recursos instalados. Ambos checks finales pasaron. No se actualizó el adaptador ni se conectó una placa.

**Documentación:** banco-p3.md reescrito alrededor de Import/Set Active P3_Debug/Build/Debug OpenOCD y comandos GDB; entorno-y-compilacion, README y procedimiento revisión F actualizados. .gitignore excluye P3_Debug generado. Operación de un solo driver, separación de dominios y corte físico siguen aplicando. Pendiente confirmar MCU/probe, cargar desde CubeIDE y medir/registrar P3 real y persistencia; ningún firmware ni dirección DALI fue grabado por el asistente. Sin commit/push.
## 036 — 2026-11-11 — Captura de pausa en 0x0 y configuraciones de depuración mezcladas

**Evidencia del usuario:** captura codex-clipboard-c8267a74-d96f-40d7-822c-f0222fd29fe9.png. La sesión seleccionada se llama Obligatorio OpenOCD local y figura como GDB Hardware Debugging, con símbolos smarthouse_bridge_p3.elf. La consola visible corresponde a una compilación Debug de smarthouse_bridge.elf, text=8044/data=12/bss=1644, coherente con el ensayo PWM anterior. Pausa manual SIGINT y frame 0x0, mensaje Source not found. Live Expressions muestra Feature not available. No se ve la traza de carga/arranque ni la imagen realmente grabada; no se atribuye el origen de PC=0 a un fallo del núcleo P3 solo por esta captura.

**Contraste:** el perfil compartido preparado en el repo es smarthouse_bridge P3 OpenOCD, tipo STM32 Cortex-M C/C++ Application, configuración P3_Debug y ELF P3_Debug/smarthouse_bridge_p3.elf, con carga de imagen/símbolos y reset habilitados. Se indica terminar la sesión actual, seleccionar/build P3_Debug y lanzar el perfil P3 correcto antes de repetir observación. Si el perfil genérico no ofrece Live Expressions, inspeccionar Expressions con el núcleo pausado; no interpretar esa limitación de UI como resultado de firmware.

**Estado:** pendiente captura de build P3 y consola de carga/OpenOCD/GDB. Driver y 24 V deben permanecer sin energía durante este diagnóstico. Sin nuevas transmisiones, lectura real de g_p3, asignaciones DALI ni aceptación de P3. No se modificó firmware ni configuración del usuario; se preservan los cambios de preferencias generados por su IDE. Sin suite repetida, commit ni push.
## 037 — 2026-11-11 — Referencia Obligatorio y perfil GDB Hardware Debugging con OpenOCD externo

**Incidencia y preferencia:** captura codex-clipboard-2b12ffd2-5b70-463d-8fb4-cc0f47b43305.png muestra fallo al iniciar GDB server, Code 0x10b con ruta OpenOCD sin resolver; el servidor no llegó a conectar con MCU en ese intento. El usuario pidió perfil GDB Hardware Debugging y aportó C:\Dev\Obligatorio para revisar tools. Se consultaron instrucciones/contexto, scripts, plantilla, perfil local y registros de depuración de ese repo, sin modificarlo ni ejecutar sus scripts de hardware. Su estado Git conserva los cambios previos de preferencias/probar_uart.

**Flujo de referencia:** find_cubeide_tools.bat detecta ejecutables/scripts y guarda rutas locales; start_openocd.bat inicia un servidor independiente con ST-Link DAP. CubeIDE conecta como cliente genérico a 127.0.0.1:3333, usa el mismo ELF para imagen/símbolos, reset halt antes/después y compara .isr_vector/.text. El repo de referencia documenta conflicto anterior localhost/IPv6 con otro servicio; es antecedente relevante, no prueba de la causa del PC=0 actual de SmartHome Bridge.

**Adaptación al repo SmartHomeBridge:** tools/openocd incorpora finder/start/session, plantilla SmartHomeBridge_P3.launch.example y configure_profile.ps1. Se genera perfil LOCAL smarthouse_bridge P3 OpenOCD.launch de tipo org.eclipse.cdt.debug.gdbjtag.launchConfigurationType, con GDB real de esta instalación, ID de P3_Debug leído desde .cproject, ELF P3 y conexión IPv4. El perfil ST previo se respaldó en build/p3-debug-profile-backups antes de sustituirlo. Perfil y tool_paths.txt ignorados por Git; plantilla sin rutas personales. No se inicia un servidor desde la preparación automática ni se conservan macros de ejecutable sin resolver en el perfil genérico.

**Operación en debugger:** p3_target.c agrega p3_operation_finished, hook sin efectos de aplicación llamado tras liberar DMA/publicar DONE o FAILED. p3.gdb coloca un breakpoint temporal de hardware allí antes de cada orden y reanuda. Permite lectura en Expressions al terminar, sin depender de Live Expressions ni pausar BUSY. No cambia el algoritmo de commissioning. Startup genérico queda detenido después del reset, por lo que requiere F8 antes de interpretar el mailbox.

**Verificaciones realizadas:** finder /nopause detectó las tres rutas y generó XML válido. Perfil inspeccionado: tipo genérico, IPv4, GDB existente, sin atributos ST de servidor, PC no forzado y mismo ELF para imagen/símbolos. OpenOCD leyó configuración base y salió antes de init; se comprobó el include relativo del wrapper, sin ejecutar session.cfg. GDB cargó ELF/macros sin target, encontró el hook y rechazó petición con reloj no inicializado. CubeIDE P3_Debug compiló con 0 errores/advertencias y seis objetos esperados. Build portable también OK; pruebas nativas 3008 comprobaciones y Python raíz18, todas aprobadas. Evidencia/hashes/tamaños en tests/results/p3-openocd-local-20261111.json. Los informes anteriores se conservan como historia de aquellas entregas.

**Documentación/estado:** tools/openocd/README y guía de banco actualizados al flujo familiar del usuario; procedimiento revisión G. Se corrigió además una codificación accidental de la palabra histórico en .gitignore, sin cambiar las reglas originales. No se ejecutó start_openocd contra hardware, no se reseteó/grabó ninguna MCU ni se asignó dirección DALI. Pendiente que el usuario arranque su servidor, conecte el perfil genérico y confirme matched/arranque/P3. Sin commit/push ni cambios en Obligatorio.
## 038 — 2026-11-11 — ST-Link detectado; falla de conexión con target

**Salida real aportada por el usuario:** OpenOCD 0.12.0+dev-00623 detecta STLINK V2J46S7/API v2, VID:PID 0483:3748; informa Target voltage 3.241039 V y termina con init mode failed (unable to connect to the target). La consola del BAT llegó al ejecutable correcto y al adaptador, pero no estableció acceso a MCU. No acredita lectura de Flash, carga del ELF ni actuación P3; la tensión reportada por el adaptador no sustituye comprobar 3V3/GND de la placa.

**Preparación de diagnóstico:** se contrastó session.cfg con la referencia Obligatorio: ambos usan stlink-dap/dapdirect_swd y stm32f1x. P3 conserva reset sin NRST físico y configuración de reloj del MCU sin cambios. Se baja CLOCK_FREQ de depuración de 1000 a 100 kHz en P3_OpenOCD.cfg para el próximo intento; no modifica temporización DALI ni firmware. Sintaxis validada con salida antes de init, sin acceso a hardware. Pendiente que el usuario retire potencia externa, compruebe SWDIO→PA13, SWCLK→PA14 y GND común por etiquetas, alimentación única y ausencia de accesorios del otro proyecto, y repita el BAT con una sola sesión.

**Límites:** no se atribuye la falla a daño, protección, reloj o firmware que deshabilita SWD sin evidencia. Si persiste tras cableado/frecuencia, revisar reset/arranque con el modelo y conexiones reales antes de aplicar recuperación; no borrar Flash ni modificar RDP/IDs/firmware del programador. No se ejecutó nuevo intento de conexión desde el asistente ni se programó hardware. Sin suite de firmware repetida por este ajuste de depuración; sin commit/push.
**Check de sintaxis del ajuste:** el primer intento offline detectó un comentario Tcl al final de set sin separador (wrong # args); se movió a una línea propia. Segundo parseo aprobado con P3_SWD_100_CONFIG_PARSED y shutdown antes de init. No hubo intento de conexión física en ninguno de los dos checks.

## 039 — 2026-11-11 — Alimentación real y firmware cargado sin identificar

**Corrección de contexto:** el usuario no dispone de cable USB-C y alimenta el módulo exclusivamente desde la salida rotulada 3,3 V de su ST-Link mini, junto con GND/SWDIO/SWCLK. Se conserva ese conductor; la recomendación previa de retirarlo suponía otra alimentación y no aplicaba a este montaje. No se propone unir fuentes ni conectar 5 V a 3V3. La capacidad de corriente del adaptador no fue medida ni se extiende esta configuración a cargas externas.

**Estado informado:** el usuario primero indicó que pudo haber cargado su software anterior por error y luego aclaró que no está seguro de qué código quedó, porque el comportamiento tampoco coincide con el anterior. La imagen cargada se considera desconocida; no se confirma ejecución de P3 ni se atribuye a ese firmware la falla. También informa que ahora falla el BAT de referencia Obligatorio. La comprobación local previa de procesos/puerto no encontró OpenOCD/GDB ni escucha en 3333 en ese momento; no prueba la causa del fallo.

**Próximo diagnóstico propuesto:** con drivers/red y fuente DALI desconectados, cerrar sesiones, quitar USB del ST-Link y seleccionar BOOT0=1/BOOT1=0 por las etiquetas del módulo; reconectar la única alimentación y probar una sola instancia del BAT de SmartHomeBridge. Se busca arrancar memoria de sistema en lugar de la aplicación desconocida y observar conexión SWD. Cambiar el arranque no borra Flash; no se pide borrar, retirar RDP ni actualizar el programador. Restituir BOOT0=0 con alimentación quitada antes del arranque normal posterior. Configuración contrastada con documentación ST de arranque STM32F103.

**Resultado pendiente:** todavía no se recibió salida de este intento. Sin acceso físico desde el asistente, mediciones nuevas, grabación ni resultado P3. No se modificó firmware ni se repitieron suites por esta aclaración documental. Sin commit/push.
## 040 — 2026-11-11 — Recuperación de conexión informada tras cambio de BOOT

**Resultado aportado:** después de la indicación BOOT0=1/BOOT1=0 y ciclo de alimentación, el usuario informa que ahora funcionó el BAT. No se recibió todavía la salida completa de OpenOCD, por lo que no se atribuyen identificación de MCU, lectura de Flash ni carga/verificación de P3. El resultado es compatible con una interferencia del arranque de la aplicación desconocida; no determina su causa concreta ni identifica la imagen anterior.

**Siguiente paso guiado:** mantener potencia DALI/drivers apagada y servidor único abierto; seleccionar P3_Debug en CubeIDE y el perfil GDB Hardware Debugging smarthouse_bridge P3 OpenOCD, comprobar P3_Debug/smarthouse_bridge_p3.elf y cargar. Solicitar evidencia matched de .isr_vector/.text antes de ejecución. Con BOOT0=1, el reset sigue seleccionando memoria de sistema; no se indica F8 esperando ejecutar P3 en ese estado. Después de verificar la carga se deberá terminar sesión, quitar alimentación y restaurar BOOT0=0/BOOT1=0 antes del arranque normal.

**Estado:** conexión recuperada según informe del usuario; grabación y ejecución P3 pendientes. Sin acceso físico desde el asistente, cambios de firmware, suite repetida, commit ni push.
## 041 — 2026-11-11 — Falla al volver a BOOT0=0 y corrección de reposo P3

**Evidencia del usuario:** informó que cargó y, tras restaurar BOOT0=0, dejó de funcionar el BAT. Reenvió consola con STLINK V2J46S7, tensión reportada 3.241039 V e init mode failed (unable to connect to the target). No aportó líneas matched de la carga anterior. Se conserva la distinción: carga informada, imagen/arranque no contrastados, fallo reproducido según su secuencia. No se concluye daño ni se identifica firmware anterior.

**Hallazgo/corrección:** p3_target.c contenía cuatro WFI: demora, fault, falla de reloj e idle. El perfil ENABLE_LOW_POWER=0 no conserva soporte de depuración en Sleep; RM0008 indica DBG_SLEEP para ese caso. Como P3 es utilidad de banco sin requisito de bajo consumo, se sustituyen esas cuatro instrucciones por NOP/esperas activas. Evita entrar en Sleep incluso tras ciclo de alimentación y no depende de configurar un registro de depuración después de conectar. No cambian el framing, algoritmo de commissioning, TIM1/DMA, captura TIM2 ni los tiempos configurados. Mayor actividad del CPU en reposo, sin consumo medido. La relación causal con el fallo real sigue pendiente de contrastar con el ELF nuevo.

**Validación:** CubeIDE clean build P3_Debug: cero errores/advertencias y seis objetos esperados; text=3772, data=92, bss=2316 bytes. Build portable con Werror también aprobado: text=3204, data=92, bss=2316. Ambos desensamblados revisados sin WFI/WFE; vectores de reset Thumb dentro de Flash configurada, SP=0x20005000 y mailbox=0x20000000. Evidencia y hashes en tests/results/p3-swd-awake-20261111.json. No se repiten pruebas nativas/Python del protocolo, porque esas fuentes no cambiaron. Primer intento de edición se abortó antes de escribir por esperar cinco WFI; se verificó el conteo real de cuatro y se aplicó la corrección acotada.

**Guía y estado:** banco-p3 y README OpenOCD actualizados con alimentación única real desde 3,3 V del ST-Link y recuperación por BOOT0=1 para cargar ELF corregido, exigir matched y recién luego restaurar BOOT0=0 sin energía. No se aconseja ejecutar con F8 en arranque de memoria de sistema. Pendiente nueva carga, verificación, reconexión normal y lectura real g_p3. Drivers/24 V apagados durante el diagnóstico. Sin programación desde el asistente, borrado, cambio RDP, commit ni push.
## 042 — 2026-11-11 — Comparación real de Flash aprobada en sesión de recuperación

**Salida aportada por el usuario:** compare-sections .isr_vector devuelve matched en 0x08000000–0x0800010c; compare-sections .text devuelve matched en 0x0800010c–0x08000e9c. Las dos secciones de Flash comparadas coinciden con el ELF seleccionado en GDB. Es evidencia de verificación de vectores/código en target durante la sesión guiada con BOOT0=1; no acredita ejecución de main, inicialización de RAM, funcionamiento DALI ni reconexión con arranque normal. No se comparó aquí toda la imagen ni se recibió hash del ELF de la sesión.

**Siguiente comprobación:** terminar debugger/BAT, quitar alimentación del ST-Link, devolver BOOT0=0 manteniendo BOOT1=0 y arrancar nuevamente el servidor. Si conecta, iniciar el mismo perfil P3_Debug, comprobar las secciones, F8, esperar un segundo y pausar en reposo sin emitir órdenes. Leer p3_status/g_p3; esperado magic=0x50334431, version=1, state=1, result=0, command=0, clock_hz=8000000, frames=0 y errores=0. Si el BAT vuelve a fallar, detener esa secuencia y conservar la salida; no atribuir recuperación definitiva. Drivers/fuente DALI siguen apagados.

**Estado:** verificación real de las dos secciones aprobada por consola del usuario; arranque, reconexión y mailbox pendientes. Registrado sin nuevas modificaciones de firmware, acceso físico del asistente, suites repetidas, commit ni push.
## 043 — 2026-11-11 — Falla persistente y comparación con código de Obligatorio

**Resultado físico informado:** después de matched en la imagen sin WFI y retorno a BOOT0=0, el usuario aporta nuevamente init mode failed. Adaptador V2J46S7, tensión reportada 3.260226 V. Retirar reposo no resolvió la incidencia observada; no se concluye su causa. El usuario pidió revisar y comparar el código del otro repo.

**Comparación en lectura:** C:\Dev\Obligatorio conserva su estado previo (preferencias IDE modificadas y raspberry/probar_uart.py sin seguimiento). Se revisaron instrucciones/contexto, main/HAL_MspInit, startup/system, linker, configuración de reloj y herramientas/perfiles. Startup y system coinciden normalizando saltos. Ambos usan los mismos ejecutables OpenOCD/GDB y st_scripts, ST-Link DAP/SWD/stm32f1x, perfil genérico IPv4, reset y comparaciones. Obligatorio usa HSI 8 MHz con habilitación explícita; P3 HSE 8 MHz. Su antigua sospecha de HSI físico fue descartada como conclusión por conexiones distintas en su registro; no se traslada aquí.

**Diferencia y ajuste:** Obligatorio escribe full SWJ mediante __HAL_AFIO_REMAP_SWJ_ENABLE. P3 escribía JTAGDISABLE, que conserva SWD según el proveedor. Se elimina esa diferencia innecesaria: P3 escribe SWJ_CFG_RESET (JTAG+SWD). TIM2 partial remap 2 sigue en PB10/PB11, sin conflicto con JTAG PA15/PB3/PB4. No se afirma que antes estuviera todo SWD apagado ni que el cambio pruebe causa. HSE/tiempos/algoritmo se conservan para contrastar un cambio de configuración por vez.

**Verificación:** clean build CubeIDE 0 errores/advertencias, seis objetos; portable con Werror aprobado. Ambos text/data/bss permanecen 3772/92/2316 y 3204/92/2316 respectivamente, pero hashes cambian. Desensamblado board_init: limpia campo SWJ 0x07000000 y remap 0x300, escribe remap 0x200 sin deshabilitar puertos. Ambos ELF sin WFI/WFE, mailbox 0x20000000. Evidencia tests/results/p3-swj-full-20261111.json y reporte docs/firmware/comparacion-arranque-obligatorio.md. No se repiten pruebas portables/Python cuyas fuentes no cambian.

**Pendiente:** cargar/contrastar esta nueva imagen desde recuperación BOOT0=1; reconexión normal, main/mailbox y DALI siguen sin aprobar. Si persiste, observar ejecución bajo debugger antes de board_init y aislar relojes/MAPR, sin otra sustitución especulativa. Sin acciones físicas del asistente, cambios en Obligatorio, borrado/protecciones, commit ni push.
## 044 — 2026-11-11 — Firmware de referencia funciona en la misma placa

**Resultado informado:** el usuario cargó el código de su otro repositorio e informa que funciona todo correctamente. Esto aporta un contraste favorable con Obligatorio en el montaje actual y orienta el diagnóstico hacia el arranque/configuración de P3; no identifica por sí solo una instrucción causante ni constituye medición completa de alimentación/SWD. No se recibió nueva consola de identidad/hash de esa imagen.

**Próximo intento guiado:** cargar la versión actual P3_Debug con full SWJ desde la conexión funcional, manteniendo BOOT0=0/BOOT1=0 para arranque normal, drivers y fuente DALI apagados. Conservar servidor/debugger conectados y detenido después del reset del perfil; comparar .isr_vector y .text del ELF nuevo. Antes de ejecutar, poner thbreak main y continuar: se busca detener al entrar en main, antes de board_init, sin emitir órdenes DALI ni reiniciar/desconectar para probar reconexión todavía. Solicitar salida de parada y p3_status; BOOT/state=0 y clock_hz=0 pueden ser normales en este punto anterior a board_init.

**Estado:** referencia funcional según informe del usuario; nueva imagen P3 full SWJ todavía pendiente de verificación física. No se modificó código ni se repitieron suites por esta actualización. Sin acceso físico del asistente, commit ni push.
## 045 — 2026-11-11 — Funcionamiento P3 informado; lectura inicial pendiente

**Informe del usuario:** después de la indicación de cargar P3 con full SWJ y detener en main, informa que ahora funciona todo y pregunta cómo continuar con P3 cargado. Se registra recuperación/funcionamiento informado, sin atribuir una secuencia específica de reconexión, ejecución de board_init ni valores de mailbox todavía no aportados. La comparación con full SWJ es compatible con mejora, pero no prueba por sí sola causalidad ni valida DALI.

**Siguiente paso:** mantener drivers y fuente DALI apagados. Si está detenido al entrar en main, continuar, esperar un segundo y pausar en reposo; ejecutar p3_status. Verificar firma 0x50334431, version=1, state=1 WAITING, result=0, command=0, clock_hz=8000000, frames=0 y errores=0 antes de conectar/energizar un solo driver y avanzar a scan/commissioning. P3 no transmite automáticamente; no emitir assign con dos equipos ni confundir carga/depuración con aceptación de commissioning.

**Estado:** lectura real del mailbox, enlace DALI y asignación/persistencia siguen pendientes de evidencia. Sin nuevos cambios de código, pruebas de software repetidas, programación desde el asistente, commit ni push.
## 046 — 2026-11-11 — Mailbox inicial real P3 aprobado; módulo todavía suelto

**Datos del usuario:** p3_status devuelve magic=1345537073 (0x50334431), version=1, command=0, state=1 WAITING, result=0, clock_hz=8000000, frames/answers/verified/run_id=0 y dma_errors/rx_errors=0. Todos los demás campos de operación están en cero. Se confirma inicialización de RAM, entrada en espera y ausencia de operaciones registradas en esta lectura. No es todavía resultado de enlace DALI ni medición de reloj. Salida completa preservada en tests/results/p3-mailbox-20261111.json.

**Identificación reportada:** device_id=268502036 (0x10010414; DEV_ID=0x414, REV_ID=0x1001), flash_kib=256. Se conservan como lecturas de registros, sin ampliar el linker de 64 KiB/20 KiB ni dar por confirmado el sufijo/memoria física del MCU. El contraste con la referencia no determina autenticidad ni modelo por sí solo.

**Montaje actual confirmado:** al consultar si el módulo está insertado en la carrier o en la protoboard, el usuario aclara que ahora está al aire. Próximo paso: con debugger/BAT cerrados y toda alimentación retirada, montar módulo orientado/alineado conforme a U1, mantener única alimentación MCU por 3,3 V del ST-Link, J5 sin cable/JP7 abierto y potencia DALI/drivers apagada. Comprobar alimentación y reposo tras instalar antes de conectar/energizar un único driver. No unir dominios de masa ni conectar el driver directamente a GPIO.

**Estado:** arranque/espera de P3 aprobados según lectura del usuario; instalación en carrier, ensayo DALI, asignación y persistencia pendientes. No se infiere una reconexión adicional no informada. Sin cambios de firmware, suites repetidas, acceso físico del asistente, commit ni push.
## 047 — 2026-11-11 — Conexión intermitente al instalar módulo en carrier

**Datos informados:** tras instalar la STM32 en la placa, el usuario indicó que OpenOCD dejó de funcionar y midió 3,3 V entre TP5 y TP6. Antes de recibir la nueva consola exacta y detalle de conexiones, informó que ahora sí funcionó con la placa. No atribuir la recuperación a una modificación de código o maniobra específica no informada. La lectura DC no excluye transitorios, contacto de sockets/cables, reset ni otras condiciones, pero ninguna de esas causas está demostrada.

**Revisión de diseño:** netlist activa exportada mantiene RST/U1.37 sin conexión de carrier; SWD se toma del módulo, sin breakout SWD funcional en el footprint U1. No se identificó en el diseño una carga intencional de carrier sobre PA13/PA14. Esto describe fuentes, no certifica soldadura, orientación o contacto del montaje físico. No se cambiaron KiCad, BOM, firmware ni scripts.

**Estado y siguiente comprobación:** OpenOCD conecta con carrier según informe del usuario. Mantener MCU alimentado únicamente por ST-Link y potencia DALI/drivers apagados; iniciar el perfil P3, continuar startup y pausar en reposo para p3_status ya instalado. Se espera WAITING, firma válida, reloj configurado 8 MHz y cero tramas/errores. Pendiente esa lectura y posterior prueba de un único driver; no asignación DALI ni conexión estable de larga duración aprobadas. Sin suite repetida, acceso físico del asistente, commit ni push.
## 048 — 2026-11-11 — Espera P3 confirmada en carrier; preparación de scan sin LED

**Lectura real del usuario:** p3_status $3 con STM32 instalada: firma 1345537073/0x50334431, version=1, state=1, command/result=0, clock_hz=8000000, frames/answers/run_id=0 y errores DMA/RX=0. Los demás campos de operación continúan en cero; device_id=268502036 y flash_kib=256 como antes. Evidencia completa tests/results/p3-mailbox-carrier-20261111.json, separada de la lectura previa del módulo suelto. Se aprueba inicialización/espera en este montaje, sin atribuir estabilidad prolongada ni medición de frecuencia.

**Carga luminosa confirmada:** usuario informa LED desconectado del primer driver. Se prepara ensayo breve de comunicación, no térmico ni luminoso. Salida V+/V- debe permanecer protegida y sin conductores expuestos; la etiqueta y ficha del LCM-40DA indican hasta 110 V en vacío. No conectar LED ni cambiar DIP con energía. No se garantiza comportamiento de respuesta sin carga ni operación indefinida a partir de las protecciones. Ficha oficial LCM-40DA-SPEC 2026-02-09 consultada: entrada propia de red, DALI separado, 350 mA con DIP todos OFF y salida en vacío; no se sustituye entrada del driver por fuente 24 V.

**Próxima operación guiada:** con todo apagado, fuente aislada 24 V + a J4.2 y - a J4.1; J6.1/DALI_A a DA+ y J6.2/DALI_B a DA- de un solo LCM. Segundo driver físicamente desconectado; no unir GND MCU/GND_DALI/DALI_B, PUSH y SYN sin uso. Reiniciar MCU y comprobar espera, luego energizar bus/entrada protegida del LCM, ejecutar p3_scan desde debugger pausado en reposo y esperar parada automática; p3_status para registrar resultado. Scan consulta 0-63, sin modificar direcciones; silencio puede indicar equipo sin dirección o problema de enlace, no ausencia física. Todavía no se indicó assign.

**Estado:** ningún scan/respuesta/asignación aportado todavía. Sin cambios de código, pruebas de software repetidas, programación del asistente, commit ni push.
## 049 — 2026-11-11 — Aclaración de depuración con potencia y significado de reposo

**Consulta:** usuario pide aclarar si puede mantener ST-Link mientras alimenta bus/driver, qué significa proteger V+/V- y depurador pausado en reposo. Se explica el montaje previsto con dominio MCU separado de GND_DALI/DALI_B, conexión ST-Link exclusiva al MCU y potencia del driver independiente. No se certifica aislamiento físico por el esquema ni se considera Suspend un corte de potencia.

**Guía ampliada:** V+/V- son salida LED, distintos de DA+/DA-. Sin LED, retirar cables libres o terminar cada extremo aisladamente con todo desenergizado y proteger los bornes contra contacto; nunca unir salidas entre sí o a masa. Ficha oficial LCM-40DA consultada para tensión máxima en vacío 110 V; no se infiere autorización de funcionamiento indefinido sin carga. Reposo: aplicación inicializada WAITING/state=1 y command=0, obtenida tras F8 y pausa inicial; no confundir con Reset_Handler o bajo consumo. p3_scan reanuda automáticamente y detiene al finalizar; no pausar BUSY, timers/DMA siguen activos durante debug halt.

**Estado:** solo aclaración y mejora de docs/firmware/banco-p3.md. Sin nueva medición, energización confirmada, scan, trama o asignación aportados. Sin cambios de firmware, suite repetida, acceso físico del asistente, commit ni push.
## 050 — 2026-11-11 — Primer scan físico abortado con BAD_REPLY

**Salida del usuario:** p3_scan coloca breakpoint de hardware en p3_operation_finished y la consola informa SIGINT en ese hook. La lectura posterior da state=4 FAILED, result=3 BAD_REPLY, run_id=1, command=0, last_tx=401/0x0191, last_rx=256/0x100, frames=1, answers=0, rx_errors=1, dma_errors=0 y elapsed_ms=55. present_lo/hi=0; random_address=0x1000000, old_short/new_short=0x100, verified=0. Firma/reloj/identificación sin cambios. Evidencia completa tests/results/p3-scan-01-bad-reply-20261111.json.

**Interpretación acotada:** falló en la primera consulta QUERY CONTROL GEAR PRESENT dirigida a dirección corta 0. No recorrió las 64 direcciones ni recibió un byte válido; last_rx=0x100 es centinela. El contador frames registra solicitudes al transporte, no forma de onda medida. No hay error DMA reportado ni programación de dirección. BAD_REPLY puede proceder de overcapture, primer flanco fuera de ventana o rechazo del decoder; no demuestra por sí mismo que el driver haya contestado ni permite culpar al hardware/parser. El mailbox terminal es coherente con salida manejada, no se infiere origen manual del SIGINT.

**Respuesta inmediata a consulta de apagado:** apagar primero driver y luego fuente DALI 24 V, dejando STM32/ST-Link alimentados y debugger detenido para conservar captura. No reanudar, resetear ni regrabar por ahora. Siguiente lectura sin ejecución: p edge_count, p overrun, p captured. Los datos volátiles de RAM existentes permiten examinar flancos sin nueva exposición del banco. Todavía no se confirmó el apagado ni se recibieron esas variables.

**Revisión:** se inspeccionaron target RX/TX, decoder, commissioning y pruebas actuales. No se encontró evidencia suficiente para un cambio correctivo concreto y no se relajaron tolerancias ni clasificación de errores. Las pruebas portables no simulan el periférico/senal real. Sin modificación de firmware, repetición de suite, nueva transacción del asistente, commit ni push.
## 051 — 2026-11-11 — Captura vacía no explica el BAD_REPLY previo

**Lecturas del usuario:** edge_count=0, overrun=false y captured con los 24 elementos us=0/high=0. Se preservan aparte en tests/results/p3-scan-01-capture-readback-20261111.json, sin reemplazar el mailbox del fallo. Todavía no se confirma si STM32 permaneció alimentada/pausada y en la misma sesión entre ambas lecturas; se consulta explícitamente.

**Contraste con fuentes:** release desactiva collect pero no borra edge_count/captured/overrun. En el exchange actual, los caminos que clasifican CORRUPT requieren flancos registrados o indicador overrun. Por ello no se puede explicar el BAD_REPLY/rx_errors=1 previo a partir de estas variables vacías como si fueran una instantánea contrastada de la misma ejecución. No se concluye que físicamente no hubo flancos ni se culpa al decoder sin evidencia.

**Revisión offline:** ELF CubeIDE conserva SHA-256 aa5fabad192ac55cc34017399c7748717697a97bc883f1ae12a1f313c9a04307, igual al informe full SWJ. Símbolos: g_p3=0x20000000, captured=0x200000f4, overrun=0x20000154, collect=0x20000155, edge_count=0x20000158. Lecturas realizadas sobre archivo, no target. Próximo paso pedir p3_status de nuevo, compare-sections .text e info address de captured/edge_count en la misma sesión, sin ejecutar ni resetear. Driver y fuente DALI deben seguir apagados; conservar MCU/depurador detenidos.

**Estado:** causa pendiente. Sin corrección especulativa, nueva transmisión, cambio de tolerancias, firmware, suite repetida, acceso físico del asistente, commit ni push.
## 052 — 2026-11-11 — Posible desconexión y repetición controlada del scan

**Aclaración del usuario:** cree que se desconectó todo accidentalmente entre las lecturas y pide repetir el ensayo. Esto puede explicar una captura borrada por reinicio, pero no confirma qué alimentación/sesión se perdió. Se conservan tanto el BAD_REPLY del primer scan como las lecturas vacías posteriores; no se consideran una instantánea consistente de la misma ejecución ni se descarta el fallo original.

**Repetición autorizada:** usar la versión actual P3, sin cambios de firmware/tolerancias. Empezar con driver y fuente DALI apagados, un solo LCM y salida LED desconectada/protegida; iniciar MCU/ST-Link y sesión P3, ejecutar startup y comprobar WAITING/state=1 con command=0. Después energizar bus y driver, p3_scan desde pausa de reposo y esperar parada final. Antes de resetear, desconectar, iniciar otra sesión o ejecutar otra operación, copiar juntos p3_status, p edge_count, p overrun y p captured. Conservar STM32 alimentada/pausada mientras se apagan driver y fuente del bus después de la lectura.

**Estado:** repetición guiada todavía pendiente de resultado; no se atribuye número de run_id a una ejecución no recibida ni se presenta como aprobada. Sin nuevas pruebas de software, programación o control físico del asistente, commit ni push.
## 053 — 2026-11-11 — Traza con tiempos duplicados y RX secuencial CH3

**Repetición física del usuario:** mismo FAILED/BAD_REPLY en primera consulta 0x0191, frames=1, answers=0, rx_errors=1, dma_errors=0, elapsed_ms=55 y run_id=1. Esta vez edge_count=18, overrun=false y nueve pares high=1/0 con timestamps idénticos: 49593, 50440, 51292, 52145, 52997, 53850, 54702, 55555, 56407 us; seis elementos restantes cero. Saltos entre pares 847–853 us. Traza completa tests/results/p3-scan-02-duplicate-capture-20261111.json. No se acepta byte/respuesta ni se cambia dirección.

**Diagnóstico:** la traza explica rechazo: primer nivel alto e intervalos de 0 us. Se revisó desensamblado del ISR anterior: lee CCR3 y CCR4 en offsets distintos correctos; al coincidir timestamps, la rama de empate publica primero bus HIGH y luego LOW. No se afirma igualdad física de flancos. Revisión ampliada de Obligatorio encontró antecedente explícito en Proyecto/drivers/us015/Src/port_us015.c: CCR3==CCR4 en esa placa y uso de captura secuencial CH3. Ese detalle no se había incorporado en la comparación previa centrada en arranque; se corrige ahora el diseño de captura de P3 con ese antecedente. Obligatorio permanece sin editar.

**Cambio aplicado:** TIM2 CH3 directo sobre PB10, CH4/CC4IE deshabilitados. ISR lee timestamp CCR3 por hardware, deshabilita captura durante el cambio de CC3P, rearma polaridad contraria y conserva inversión RX. capture_arm limpia flags/pending y elige próximo flanco según nivel físico al iniciar y abrir ventana RX; se evita arrastrar eco TX. Se conservan TIM1/DMA, full SWJ, mailbox, tolerancias y commissioning. No se filtran duplicados ni se inventan semibits para convertirlos en éxito. Latencia de rearme y comportamiento eléctrico quedan por medir.

**Pruebas:** tests/firmware-p3/test_capture.c incluye el ISR real con registros CMSIS simulados y acceso físico desviado; no ejecuta board_init/exchange/DMA. 57996 comprobaciones: todos los 256 bytes, tres semibits, wrap, inversión, polaridad, CCR iguales, flags CH4 residuales, no recolección fuera de ventana, buffer y overcapture. Decoder rechaza además la traza exacta recibida. El banco contra el ISR anterior conservado temporalmente falla deliberadamente en edge_count==i+1; versión corregida aprueba. Se conservó esa regresión negativa como evidencia, no como fallo pendiente. 3008 pruebas portables y 18 Python raíz aprobadas. tools/test_p3.py ahora ejecuta ambos bancos C y registra límites de simulación.

**Builds:** CubeIDE clean P3_Debug 0 errores/advertencias y seis objetos esperados; portable con Werror aprobado. Informes y hashes actualizados en tests/results/p3-capture-sequential-20261111.json. Ambos ELF sin WFI/WFE y con mailbox 0x20000000. Se actualizó guía a captura secuencial, preservando resultados históricos. No se grabó desde el asistente; falta cargar y repetir scan real con un LCM. Sin nueva asignación, cambio de hardware, commit ni push.
## 054 — 2026-11-11 — Primer scan completo exitoso; dirección existente 0

**Resultado del usuario:** después de WAITING inicial, p3_scan se detiene en p3_operation_finished con state=3 DONE/result=1 OK, run_id=1, frames=64, answers=1, present_lo=1/present_hi=0, old_short=0, new_short=0x100, verified=0, elapsed_ms=3520 y dma_errors/rx_errors=0. last_tx=32657/0x7f91 (consulta final a 63), last_rx=0x100. Se confirma una respuesta válida dirigida a 0 en el banco guiado de un LCM. No se ejecutó programación de dirección ni se concluye unicidad física por una máscara. Datos íntegros tests/results/p3-scan-03-ok-20261111.json.

**Captura:** edge_count=0, overrun=false; array conserva 18 registros alternados, de 41485 a 48736, con intervalos 417–435 us y seis elementos cero. Count y last_rx describen la última ventana silenciosa a dirección 63; el array no se borra entre consultas, por lo que su contenido retenido es anterior. Esto es coherente con una respuesta al principio del scan y silencio después, distinto de la inconsistencia del primer intento con posible reset. No se considera el array una captura válida de la última ventana ni medición externa del bus.

**Depurador:** aparece Temporary breakpoint 1 en el hook y No breakpoint number 2. Aplicación publicó éxito y terminó sus 64 consultas. Se registra el mensaje sin confundirlo con error DALI ni atribuir su origen exacto a un comando UI no inspeccionado. No se cambió el perfil por ese texto.

**Regresión positiva:** se añadieron los tiempos retenidos a tests/firmware-p3/test_capture.c; replay con quiet=2600 us supuesto explícitamente, no medido, decodifica 0xff. Suite: 57998 checks ISR/registros y 3008 protocolo/commissioning aprobados. No se recompiló firmware ni repitió Python por cambio exclusivo de fixture; ELF de placa conserva hash 22fd045ee2382797333244b426a11a9f04b5d3d879fbe4ac1a1c889413576977. Informes anteriores conservan sus conteos históricos.

**Siguiente paso:** como ya existe dirección 0, verificar con p3_verify0 (diez consultas) sin reasignar, y después contrastar persistencia tras corte de energía controlado. Un scan exitoso no aprueba estabilidad prolongada, asignación, segundo driver ni iluminación/térmica. Se actualizó guía y evidencia. Sin acceso físico del asistente, commit ni push.
## 055 — 2026-11-11 — Diez consultas a dirección 0 aprobadas

**Resultado del usuario:** p3_status $8 después de p3_verify0: state=3 DONE, result=1 OK, run_id=2, frames=10, answers=10, verified=10, last_tx=401/0x0191, last_rx=255/0xff y elapsed_ms=9550. dma_errors=rx_errors=0; firma, reloj configurado e identificación sin cambios. Datos completos tests/results/p3-verify0-01-ok-20261111.json.

**Interpretación:** diez respuestas válidas QUERY CONTROL GEAR PRESENT a dirección 0. Duración informada coherente con diez intercambios de 55 ms y nueve esperas de 1000 ms; no es cronometraje independiente ni medida de jitter. present_lo/hi=0 y old_short/new_short=0x100 son normales en verify: no hace scan ni programa. La dirección 0 era existente; no se atribuye su asignación a P3.

**Siguiente prueba:** conservar STM32/ST-Link alimentados y debugger pausado; cortar driver y fuente del bus, dejar apagados 30 s sin manipular cableado y reenergizar primero fuente del bus y después driver. Ese intervalo se propone para el ensayo, no garantiza descarga ni autoriza tocar terminales. Repetir p3_verify0 y copiar p3_status para contrastar respuesta después de interrupción de potencia. Solo un driver y salida LED protegida. No seguir con segundo equipo hasta registrar este resultado.

**Estado:** scan y verificación diez-de-diez aprobados en el banco informado; persistencia, asignación a otro equipo y validación luminosa/térmica pendientes. Sin cambios de código, tests repetidos, control físico del asistente, commit ni push.
## 056 — 2026-11-11 — Aclaración: verify0 ya fue después de cortar alimentación

**Aclaración del usuario:** indica que había desconectado alimentación antes de ejecutar el verify0 que produjo diez respuestas válidas. Se actualiza la interpretación del resultado 055: corresponde a verificación posterior al corte/reconexión informado, no solo a continuidad sin corte. No se inventan duración, fuentes exactas desconectadas ni descarga medida; el ciclo adicional de 30 s propuesto después no se presenta como ejecutado ni se exige repetirlo rutinariamente.

**Resultado consolidado del primer LCM:** scan localizó dirección existente 0; verify0 posterior al corte informado terminó DONE/OK con verified=answers=10 y errores RX/DMA=0. Se puede identificar operativamente este equipo como A/dirección 0. No fue asignado por P3 y esta evidencia no equivale a certificación de memoria no volátil ni estabilidad prolongada.

**Continuación guiada:** con todas las alimentaciones retiradas antes de cambiar cables, separar/etiquetar A y conectar solamente el segundo LCM B al mismo bus. Mantener salida LED protegida, segundo equipo fuera del bus y DIP todos OFF. Iniciar MCU/P3 en espera, energizar fuente del bus y luego B, realizar p3_scan y copiar p3_status. No asumir dirección 1: primero detectar estado existente; asignación B a 1 se hará según ese resultado. Sin resultados de B todavía.

**Cambios:** aclaración en evidencia de verify0 y guía. Sin nuevo corte confirmado, scan, asignación, firmware, suite repetida, control físico del asistente, commit ni push.
## 057 — 2026-11-11 — Segundo driver pospuesto; plan de ensayos con A

**Indicación del usuario:** no tiene preparado cableado del segundo driver; lo deja para mañana y solicita qué pruebas puede hacer ahora con el actual. Se mantiene A en dirección 0 y LED desconectado; no se ejecuta cambio de equipo ni asignación por inferencia.

**Revisión y propuesta:** P3 actual soporta scan, verify0/1 y assign0/1. Se documenta en banco-p3.md: (1) negativo p3_verify1 en dirección sin respuesta observada, esperando VERIFY_FAILED/verified=0, y recuperación p3_verify0 diez-de-diez sin reset; (2) osciloscopio TX/RX del lado MCU, TP7/TP8 con referencias exclusivamente TP6, semibit TX configurado 417 us y RX invertido; (3) commissioning temporal 0→1→0 con verificaciones/cortes por etapa, todavía sin ejecutar; (4) rechazo con bus realmente ausente y recuperación, registrando condiciones. No se infiere ausencia de gear por apagar solo su entrada de red.

**Límites:** mediciones del timer aportadas no son osciloscopio ni certifican conformidad; no usar masas de sondas para unir dominios. Ensayos sin carga breves, V+/V- protegidos hasta 110 V en vacío según ficha LCM; no extenderlos a aceptación térmica. ON/dimming/fade no están disponibles como órdenes en P3 actual; para esos ensayos se requiere LED montado e implementación específica. Ficha oficial LCM-40DA consultada; no se agregó código ni comandos inexistentes.

**Estado:** propuestas, no resultados ni nuevas autorizaciones de programación ejecutadas. Se recomienda comenzar por negativo de dirección 1 y recuperación porque no requiere cambiar cableado ni dirección. Scan/verify0 previos siguen aprobados. Sin pruebas nuevas, suites repetidas, acceso físico del asistente, commit ni push.
## 058 — 2026-11-11 — Continuación: negativo de dirección y recuperación

**Aclaración/indicación:** el usuario se refería a órdenes de encender/apagar el LED y decide continuar con las pruebas previstas. La carga sigue desconectada; no se agregan ni ejecutan órdenes de iluminación en esta etapa.

**Próxima operación:** con el mismo único LCM que responde en 0, P3 inicializado y pausado, ejecutar p3_verify1. Según el scan previo sin respuesta en 1, se espera fallo controlado: state=4, result=6 VERIFY_FAILED, frames=1, answers=0, verified=0, last_rx=0x100 y errores RX/DMA=0 si el canal queda silencioso. No es una asignación ni modifica la dirección del equipo. Copiar p3_status antes de otra orden; después se probará recuperación con p3_verify0 sin reiniciar, esperando diez respuestas correctas. Un resultado distinto se registra antes de interpretarlo o continuar.

**Estado:** ensayo negativo y recuperación todavía pendientes. Sin nueva transmisión desde el asistente, cambios de firmware, repetición de suite, commit ni push.
## 059 — 2026-11-11 — Negativo de dirección 1 aprobado

**Resultado del usuario:** p3_status $10: state=4, result=6 VERIFY_FAILED, run_id=3, last_tx=913/0x0391 (consulta dirigida a 1), last_rx=0x100, frames=1, answers=verified=0, elapsed_ms=55 y errores DMA/RX=0. Resto de identidad/firma/reloj sin cambios. Evidencia íntegra tests/results/p3-verify1-negative-20261111.json.

**Clasificación:** prueba negativa deliberada APROBADA: P3 no convirtió el silencio en éxito y abortó la verificación tras la primera consulta sin respuesta válida. No es una regresión ni fallo inesperado del proyecto, tampoco prueba física absoluta de ausencia. No se cambió ninguna dirección ni se interpretó el centinela 0x100 como byte recibido.

**Siguiente paso:** desde la misma parada, con montaje y alimentación conservados, ejecutar p3_verify0 sin reset, reflash ni nuevo corte, y copiar p3_status. Esperado DONE/OK, verified=answers=10, errores=0 y run_id=4 si no hay operaciones intermedias. Recuperación todavía pendiente de esa evidencia; no se presenta como realizada.

**Estado:** negativo aprobado, sin modificaciones de código, suite repetida, acciones físicas del asistente, commit ni push.
## 060 — 2026-11-11 — Recuperación después del negativo aprobada

**Resultado del usuario:** p3_status $12 tras p3_verify0: state=3 DONE/result=1 OK, run_id=4, last_tx=0x0191, last_rx=0xff, frames=answers=verified=10, elapsed_ms=9550 y errores DMA/RX=0. Firma/reloj/identificación conservados. Evidencia íntegra tests/results/p3-verify0-recovery-ok-20261111.json.

**Secuencia contrastada:** run_id=3 VERIFY_FAILED al consultar dirección 1, seguido por run_id=4 con diez respuestas válidas en 0 conforme a la indicación de no resetear ni cortar alimentación. Recuperación de aplicación aprobada en esta secuencia; no se atribuye un nuevo reset ni estabilidad prolongada. No se programó ninguna dirección.

**Continuación:** según plan 057, siguiente medición independiente TX/RX con osciloscopio del lado MCU si está disponible. Se consulta disponibilidad/modelo para concretar ajuste y conexiones; masas solo TP6, señales TP7/TP8, sin unir dominios. No se conectan sondas ni se opera hardware desde el asistente. Alternativa posterior: commissioning 0→1→0 con verificación, todavía no ejecutado.

**Estado:** detección de silencio esperado y recuperación aprobadas; medición externa, asignación y segundo driver pendientes. Sin cambios de firmware, suite repetida, commit ni push.
## 061 — 2026-11-11 — Osciloscopio reservado al compañero; siguiente ensayo de asignación

**Preferencia del usuario:** no desea realizar ahora la medición con osciloscopio y prefiere dejarla a su compañero. Se respeta; no se solicita disponibilidad/modelo otra vez ni se condiciona la continuación funcional a esa medición. La prueba sigue pendiente, no rechazada ni aprobada.

**Finalidad aclarada:** contrastar semibits, flancos y forma de onda con instrumento independiente de los contadores STM32. Scan/verify exitosos validan intercambio funcional en los intentos observados, pero no sustituyen caracterización temporal/eléctrica o conformidad. No se envían mensajes a terceros ni se opera instrumental.

**Continuación del plan autorizado:** probar commissioning con el único driver A presente, pasando temporalmente 0→1 y luego restituyendo 0. Primer paso guiado: montaje actual sin cambiar cableado, bus/driver energizados y P3 pausado; ejecutar p3_assign1, esperar parada automática sin F8/Suspend intermedios y copiar p3_status. Esta operación sí cambia la dirección. Esperado DONE/OK, new_short=1, verified=10 y errores=0. Antes de continuar, verificar resultado; después se prevén consulta en 1 tras corte y retorno a 0, aún no realizados. LED sigue desconectado/protegido, segundo driver fuera del bus.

**Estado:** no se ejecutó assign1 ni se presume resultado. Sin cambios de firmware, suite repetida, control físico del asistente, commit ni push.
## 062 — 2026-11-11 — Asignación real 0→1 aprobada; percepción temporal por contrastar

**Resultado del usuario:** p3_assign1 llega al breakpoint temporal y p3_status $13 devuelve DONE/OK, run_id=5, frames=200, answers=24, old_short=0, new_short=1, random_address=14398947/0xDBB5E3, verified=10, last_tx=913/0x0391, last_rx=0xff, elapsed_ms=20150, errores RX/DMA=0. Evidencia completa tests/results/p3-assign1-01-ok-20261111.json. La utilidad ejecutó ruta de programación/readback y diez consultas correctas en 1 según estos diagnósticos. present_lo=1 conserva scan anterior en 0; no significa que la dirección final siga siendo 0.

**Observación temporal del usuario:** las paradas automáticas le parecen casi instantáneas. Se registra como percepción relevante, sin duración externa aportada; no se descarta como simple UI ni se confirma falla de reloj. La aplicación informa 20150 ms, coherente aritméticamente con 200 intercambios de 55 ms, nueve esperas de 1000 ms y 150 ms tras RANDOMISE; esa coherencia interna no calibra el reloj ni acredita tiempo de pared. Los negativos de 55 ms sí son rápidos por diseño; las diez consultas deberían ocupar unos 9,55 s si la base temporal es correcta.

**Siguiente comprobación:** sin cambiar código ni reloj, conservar A ahora en dirección 1 y cronometrar p3_verify1 con reloj/celular desde Enter hasta la parada terminal; copiar p3_status y tiempo observado. Resolver una discrepancia real si aparece. Después se prevé corte/reconexión para contrastar retención de la dirección recién escrita y retorno a 0; ninguno se presenta todavía como ejecutado. Osciloscopio sigue reservado al compañero.

**Estado:** primera asignación física 0→1 informada con verificación aprobada. Persistencia nueva, restitución a 0 y cronometraje externo pendientes. Sin cambios de firmware, suites repetidas, control físico del asistente, commit ni push.
## 063 — 2026-11-11 — Verify1 aprobado y duración externa aproximada coherente

**Datos del usuario:** informa que verify1 demoró diez segundos. Consola para en p3_operation_finished; p3_status $14: DONE/OK, run_id=6, last_tx=0x0391, last_rx=0xff, frames=answers=verified=10, elapsed_ms=9550 y errores RX/DMA=0. Se preserva salida en tests/results/p3-verify1-timed-ok-20261111.json.

**Interpretación:** verificación de la nueva dirección 1 aprobada; duración externa aproximada compatible con el total de 9,55 s del firmware. La impresión anterior de instantaneidad no se reprodujo en esta medición. No se calcula desvío porcentual ni calibración a partir de diez segundos redondeados; no valida jitter/semibits ni sustituye osciloscopio pendiente para compañero. No se modifica reloj.

**Siguiente prueba:** cortar driver y fuente DALI, dejar ambos apagados 30 s sin manipular cables, conservando STM32/ST-Link alimentados y debugger pausado. Energizar bus y después driver, esperar arranque y repetir p3_verify1; copiar p3_status. Es retención de la dirección recién escrita, distinta de la verificación previa del estado original 0. El intervalo es de ensayo, no garantía de descarga para tocar bornes. Esperado run_id=7 si no hay operación/reset intermedio, DONE/OK y diez respuestas. Restituir después a 0, todavía pendiente.

**Estado:** comunicación en 1 y tiempo total aproximado aprobados; corte para nueva dirección y retorno a 0 sin ejecutar aún. Sin cambios de firmware, suites repetidas, control físico del asistente, commit ni push.
## 064 — 2026-11-11 — Dirección 1 conserva respuesta tras corte ensayado

**Resultado del usuario:** confirma Listo tras secuencia solicitada de corte/reconexión y aporta p3_verify1 con p3_status $15: state=3 DONE, result=1 OK, run_id=7, last_tx=0x0391, last_rx=0xff, frames=answers=verified=10, elapsed_ms=9550 y errores DMA/RX=0. Evidencia íntegra tests/results/p3-verify1-powercycle-ok-20261111.json. Treinta segundos fue intervalo indicado, no medición independiente del asistente.

**Aceptación acotada:** A sigue respondiendo en dirección 1 después del corte informado, sin reasignación en este verify. Se aprueba esta prueba de retención; no implica endurance, matriz de cortes ni certificación formal. El avance run_id 6→7 es coherente con conservar la sesión de MCU.

**Siguiente paso:** restituir A a dirección 0 mediante p3_assign0 desde pausa actual, con único driver y alimentación existente, sin F8 manual. Esperar parada automática y copiar p3_status; se espera old_short=1, new_short=0, verified=10 y DONE/OK, errores=0. Después se verificará 0 tras corte antes de cerrar el ensayo; ambas acciones todavía pendientes. B queda para mañana según usuario.

**Estado:** asignación a 1 y retención funcional aprobadas; retorno a 0 pendiente. Sin cambios de firmware, pruebas de software repetidas, control físico del asistente, commit ni push.
## 065 — 2026-11-11 — Restitución de A de dirección 1 a 0 aprobada

**Resultado del usuario:** p3_assign0 y p3_status $16: state=3 DONE, result=1 OK, run_id=8, old_short=1, new_short=0, verified=10, frames=200, answers=26, present_lo=2/present_hi=0, random_address=10728931, last_tx=0x0191, last_rx=0xff, elapsed_ms=20150 y errores RX/DMA=0. Datos completos tests/results/p3-assign0-restore-ok-20261111.json.

**Interpretación:** programación de retorno a 0 y diez consultas posteriores correctas dentro de la misma sesión. present_lo=2 es máscara del scan previo en 1, no dirección final; número total de respuestas puede variar con búsquedas de dirección aleatoria. A está nuevamente en 0 según readback/verificación; no se afirma todavía retención tras este nuevo PROGRAM.

**Última comprobación prevista:** conservar MCU/ST-Link alimentados y depurador pausado, cortar driver y fuente DALI, mantener apagados 30 s sin manipular cables, reenergizar bus y después driver, repetir p3_verify0 y copiar p3_status. Esperado run_id=9 sin operaciones intermedias, DONE/OK, verified=answers=10 y errores=0. El intervalo no acredita descarga segura para tocar bornes. Cierre de la prueba de asignación/retención queda pendiente de ese resultado.

**Estado:** recorrido funcional 0→1→0 completado con verificación en sesión; retención final de 0 pendiente. Sin cambios de firmware, tests repetidos, control físico del asistente, commit ni push.
## 066 — 2026-11-11 — Retención final de A en 0 aprobada e informe consolidado

**Resultado del usuario:** confirma Listo tras corte final solicitado y aporta p3_verify0/p3_status $17: DONE/OK, run_id=9, last_tx=0x0191, last_rx=0xff, frames=answers=verified=10, elapsed_ms=9550 y errores RX/DMA=0. Datos completos tests/results/p3-verify0-final-powercycle-ok-20261111.json. El intervalo de corte sigue siendo informado, no medido por el asistente.

**Aceptación:** A conserva dirección 0 después del corte ensayado. Cierra la prueba funcional con un LCM: scan, negativo de dirección 1, recuperación, programación 0→1, retención en 1, retorno 1→0 y retención en 0. No implica aceptación del segundo equipo, endurance, forma de onda ni iluminación. No se atribuye a PROGRAM la dirección 0 original; sí se verificaron las dos escrituras posteriores.

**Consolidación documental:** tests/results/P3-UN-DRIVER-20261111.md reúne resultados, archivos de evidencia, fallos históricos y límites; guía P3 actualiza su estado vigente sin perder historia. Procedimiento T-LED-LCM40DA-01 revisión H distingue A verificado/B pendiente y conserva ausencia de aprobación térmica/eléctrica integral.

**Continuación del plan:** queda ensayo funcional de pérdida/recuperación de alimentación del bus. Siguiente operación propuesta con MCU pausado/alimentado y un LCM: apagar únicamente fuente 24 V, sin tocar cables ni masas, comprobar ausencia de tensión en J6 con multímetro y ejecutar verify0; se espera IO_ERROR si el bus realmente queda ausente/PB10 alto, no éxito. Copiar resultado antes de restaurar y verificar recuperación. Esta prueba todavía no se ejecutó. Segundo driver queda para mañana y osciloscopio al compañero según preferencias.

**Estado:** A en 0 con ensayo de asignación/retención aprobado. Sin cambios de firmware, suites repetidas, control físico del asistente, commit ni push.
## 067 — 2026-11-11 — Negativo de bus sin alimentación aprobado

**Resultado del usuario:** tras instrucción de apagar fuente 24 V, p3_verify0 y p3_status $18 muestran state=4 FAILED, result=4 IO_ERROR, run_id=10, last_tx=0x0191, last_rx=0x100, frames=1, answers=verified=0, elapsed_ms=50 y errores RX/DMA=0. Evidencia completa tests/results/p3-bus-off-negative-20261111.json. No se aportó lectura numérica de J6, por lo que no se registra tensión residual medida.

**Interpretación acotada:** resultado esperado de la prueba negativa: venció la guarda de reposo/entrada RX a 50 ms y se rechazó la operación sin éxito inventado. frames=1 cuenta solicitud al transporte, no demuestra emisión física; last_tx es palabra intentada y last_rx es centinela. No hubo programación ni pérdida de dirección observada. Se interpreta en contexto del apagado guiado, sin afirmar medición externa de bus ausente.

**Siguiente comprobación:** con MCU/ST-Link alimentados y depurador en la misma pausa, restaurar únicamente fuente del bus (driver conservando estado/alimentación del montaje), esperar estabilización y ejecutar p3_verify0; copiar p3_status. Esperado DONE/OK, answers=verified=10, errores=0, run_id=11 si no hay otra operación. No reiniciar/regrabar ni pulsar F8 manual. La recuperación todavía no se da por aprobada.

**Estado:** detección negativa de bus no disponible aprobada; recuperación pendiente. Sin cambios de firmware, suites repetidas, control físico del asistente, commit ni push.
## 068 — 2026-11-11 — Recuperación de bus aprobada; cierre de tanda con un driver

**Resultado del usuario:** tras restaurar fuente del bus y ejecutar p3_verify0, p3_status $19 informa state=3 DONE, result=1 OK, run_id=11, last_tx=0x0191, last_rx=0xff, frames=answers=verified=10, elapsed_ms=9550 y dma_errors=rx_errors=0. Evidencia completa tests/results/p3-bus-recovery-ok-20261111.json.

**Secuencia aceptada:** run_id=10 IO_ERROR a 50 ms con fuente de bus apagada según ensayo guiado, seguido de run_id=11 con diez respuestas en 0 al restaurarla, sin reset/reflash indicado. Recuperación funcional aprobada. No se atribuyen tensión residual ni forma de onda no aportadas; el indicador de éxito es el intercambio válido posterior y el avance de sesión.

**Cierre acotado:** tanda prevista con un LCM completada: scan, silencio de dirección incorrecta, recuperación de ese negativo, asignación 0→1→0, retención tras cortes informados y pérdida/recuperación de alimentación del bus. A queda en dirección corta 0. Informe consolidado tests/results/P3-UN-DRIVER-20261111.md y estado de guía actualizados. Se conservan fallos históricos y negativos deliberados con su clasificación correcta.

**Pendientes preservados:** B y coexistencia de dos drivers para cuando el usuario prepare conexiones; osciloscopio a cargo del compañero; LED/ON-OFF/dimming y térmica sin ejecutar. No se anuncia aceptación completa de producto, conformidad, endurance ni estabilidad prolongada. Fin de banco indicado: apagar driver, luego fuente 24 V y por último MCU/ST-Link, terminando antes las sesiones sin cambiar cableado energizado. No hay nuevas pruebas que exigir dentro de esta tanda.

**Estado de archivos:** cambios locales documentados, sin commit/push en esta etapa. Sin cambios de firmware ni suite repetida por registrar el cierre; el asistente no controla hardware.
## 069 — 2026-11-11 — Cierre documental y preparación de publicación solicitada

**Pedido actual:** el usuario finaliza esta sesión y solicita generar documentación, actualizar lo necesario y subir a Git todo lo nuevo. Se trabaja en main del repo SmartHomeBridge-repo, remoto Proyecto-Integrador-3; fetch completado, main/origin/main sin divergencia al revisar. No se crea una rama ni se fusiona la rama ajena de firmware. Autor local ya configurado HenryNelson con el correo indicado anteriormente.

**Documentación vigente:** docs/reports/cierre-sesion-20261111.md deja estado, entrega y próximos pasos; docs/firmware/banco-p3.md se consolida como guía actual de alimentación, CubeIDE/GDB, operaciones, B y diagnóstico. README, contexto maestro, hoja de ruta, entorno, procedimiento y README OpenOCD distinguen la prueba física de A de las preparaciones históricas. Se conserva el informe físico consolidado y cada JSON, fallos e inyecciones negativas. A queda verificado en 0, B y coexistencia pendientes, osciloscopio al compañero, iluminación/térmica y UART/B1 fuera de lo validado. No se presume apagado físico sin confirmación.

**Verificación final:** 205 pruebas KNX y 18 Python raíz aprobadas. Builds CubeIDE P3_Debug y portable ARM aprobados, cero errores/advertencias; originales Debug/Release comparados estructuralmente e idénticos. Los ejecutables C previos se reejecutaron con hashes de todas sus fuentes coincidentes con el último reporte: 3008 checks portables y 57998 del ISR, aprobados. La última recompilación nativa no pudo arrancar por ausencia del ejecutable temporal; se verificó ZIP oficial previo, extracción nueva agotó espacio y se retiró exclusivamente esa carpeta temporal incompleta. No se borraron fuentes, evidencias, ZIP previo ni archivos del usuario. Conectividad: 55 componentes, 135 pads, cuatro hojas, OK; XML/JSON y enlaces de cierre revisados. Evidencia tests/results/p3-cierre-software-20261111.json. CI incorpora el banco C con compilador nativo; su ejecución remota no se presenta todavía como observada.

**Alcance del commit:** fuentes y configuración compartida de P3, herramientas OpenOCD/compilación/operación, pruebas, evidencias y documentación de la sesión. Artefactos build/ELF/HEX/BIN, tool_paths, perfiles locales y SFR prefs quedan fuera por .gitignore. Preferencias personales ya modificadas se conservan sin publicar; language.settings compartido incorpora P3 sin nuevas huellas locales de entorno ni modificar ajustes originales. Sin cambios de KiCad, BOM, vendor, firmware PWM ni código KNX de transporte.

**Publicación:** se prepara commit de cierre y push normal a origin/main según autorización explícita. El hash definitivo y resultado del push se contrastarán con Git y se informarán al usuario; no se usa force-push ni se publican mensajes a terceros. Esta entrada registra la preparación sin atribuir un push anterior a ejecutarlo.
## 070 — 2026-11-12 — Resumen general de continuidad para el Codex de la compañera

**Pedido:** subir un resumen de todo lo hablado/hecho para sincronizar correctamente otra sesión del equipo. Se verificó que el cierre anterior ya fue publicado en main, commit 4e90a8bec54a8844ea87366dd75953046e3522bf, y fetch no encontró divergencia. Preferencias locales del IDE continúan conservadas sin publicar.

**Entrega documental:** CONTINUAR.md en raíz resume arquitectura y responsabilidades PC/STM32, contrato KVT y KNX Virtual, sesión READY lógica/B1 pendiente, proyecto CubeIDE/OpenOCD, montaje real, resultados P3 run_id 1–11, incidentes/correcciones y próximos pasos B/osciloscopio/LED. Incluye LED de 24 W, separación corregida 25 mm, alimentación única ST-Link y límites de lo medido. Registra la aclaración de 110 V como máximo del fabricante en vacío a 350 mA, no medición ni tensión constante. No depende de adjuntos locales ni exige acceso al repo Obligatorio de referencia.

**Descubrimiento:** AGENTS.md y README enlazan el resumen como entrada al retomar; cierre y guía P3 lo referencian. La fuente de contratos V1/ADRs no cambia y la bitácora/evidencias siguen conservadas. A queda documentado en 0, B/ambos y actuación LED/térmica no se presentan como probados. No se afirma apagado físico ni se hereda autorización para acciones futuras ajenas a la tarea vigente.

**Verificación y publicación:** cambios exclusivamente documentales; se revisarán enlaces locales, formato y diff, sin repetir suites/compilar ni acceder a hardware. Se prepara commit y push normal a main según pedido explícito; el resultado se verificará contra el remoto y se comunicará. Sin modificaciones de firmware, KiCad, preferencias ni perfiles locales.
## 071 — 2026-11-12 — Preparación de órdenes LED en P3_Debug

**Pedido y montaje confirmado:** usuario quiere enviar órdenes al LCM y observar el LED. Confirma un solo driver en 0, LED montado con pasta térmica y conectado, DIP 350 mA. Ensayos anteriores del 11/11 fueron sin LED; no se atribuye luz observada a sus queries.

**Implementación:** firmware/bench/p3/p3_commission.c y p3.h agregan OFF a 0 y pulso DAPC de 2000 ms, niveles enteros 1–200. Consulta presencia, mínimo/máximo, comprueba OFF previo, compara ACTUAL LEVEL después del pulso y manda/consulta OFF final. Errores conservan primera causa y ejecutan intento acotado de OFF, también desde fallo. No se reasignan equipos ni escriben escenas/fade/POWER ON/SYSTEM FAILURE. p3.gdb agrega p3_off0, p3_on0 (código 160), p3_level0 y p3_light_status. Diagnóstico separado g_p3_light de 32 bytes mantiene mailbox anterior de 88 bytes/v1 sin romper helper Python. Códigos son DALI logarítmicos, no porcentajes; mínimo informado limita expected. Mínimo mayor que el tope del banco se rechaza.

**Verificación de software:** 4051 checks C portables (200 niveles, límites/clamping, readback cero válido, dirección ausente, lecturas incoherentes, fallas/corrupción en cada posición y limpieza), 57998 checks del ISR real con registros dobles y 18 Python aprobados. Compilador Zig local restaurado parcialmente desde ZIP previo, sin nueva descarga; ARM GCC portable y CubeIDE P3_Debug compilados, cero errores/advertencias. CubeIDE text=4224/data=124/bss=2316. GDB sin target carga macros y rechaza argumento ausente/0/201/1.5; tamaños de símbolos correctos. Evidencia tests/results/p3-led-software-20261112.json; ELF CubeIDE SHA-256 82c0c45950d5914ae8fec5e4f7dedc5aaac2f3a2d2d89ffa0d0aaa76496fc585. No se inició OpenOCD ni se grabó hardware.

**Documentación y límites:** docs/firmware/ensayo-led-p3.md define carga, OFF primero, pulso después y registro separado de readback/observación. Guía P3, campaña y CONTINUAR enlazan el incremento; B/coexistencia, osciloscopio al compañero, térmica y KNX→DALI completo siguen pendientes. El autoapagado depende de CPU/bus: un halt no es corte de seguridad y energizar el LCM puede encender por su configuración anterior. Sin ensayo físico de luz aprobado todavía. Cambios locales preparados; sin commit/push solicitado en este incremento. Preferencias personales del IDE conservadas.

## 072 — 2026-11-12 — Primer OFF con LED: bloqueo previo a transmisión

**Salida del usuario:** p3_off0 para en p3_operation_finished. Mailbox $3: FAILED/IO_ERROR (state=4/result=4), last_tx=0x0100, last_rx=0x100, frames=1, answers=0, elapsed_ms=50, errores DMA/RX=0 y run_id=2. g_p3_light $4: requested=0, off_attempted=1, todos los niveles no observados=0x100. El usuario confirma que el LED no se apagó. p3_lightstatus fue un nombre mal escrito; p3_light_status funcionó. Evidencia completa tests/results/p3-led-off-01-io-error-20261112.json. No se conocen datos del run_id=1 de esta sesión.

**Revisión de código:** coincide con retorno por la guarda previa a TX en exchange: requiere PB10 bajo y 12 ms sin flancos; vence a 50 ms. No llegó al arranque de DMA en este intercambio. frames cuenta solicitudes y last_tx palabra intentada; no acreditan OFF recibido. Esto no demuestra dirección perdida ni rechazo del comando por el LCM. No hay lectura actual de PB10/J6 para distinguir bus no disponible, bajo persistente o actividad. Se conserva el fallo como ensayo físico no aprobado.

**Continuación:** no enviar ON ni repetir grabación/reset por inferencia. Indicar cortar alimentación del driver para no dejar LED encendido durante diagnóstico, conservando MCU y fuente del bus si son independientes. Mantener CPU pausada y obtener nivel PB10 y tensión diferencial J6 con multímetro, sin mover cables ni unir dominios. Driver apagado no implica bus apagado. No se controla hardware desde el asistente; apagado/lecturas aún pendientes de confirmación. Sin cambios de firmware ni nuevas suites por registrar este resultado.

## 073 — 2026-11-12 — Bus en reposo observado después del fallo de OFF

**Datos aportados:** lectura GDB de GPIOB.IDR bit10 devuelve $5=0; usuario informa 18 V entre bornes J6 con multímetro. Son nivel digital y tensión diferencial puntuales, coherentes con bus alto y RX invertido. La instrucción previa era apagar driver conservando fuente 24 V y MCU; el usuario no volvió a explicitar el estado del driver junto a estas lecturas. Se agrega seguimiento a tests/results/p3-led-off-01-io-error-20261112.json.

**Interpretación:** bus disponible al medir, sin atribuir causa al fallo anterior ni demostrar ausencia de flancos por 12 ms. No se da por ejecutado OFF ni aprobado encendido. Siguiente paso guiado: alimentar nuevamente driver si estaba apagado, esperar arranque, leer PB10 y, solo si sigue en 0, repetir OFF y copiar p3_status/p3_light_status más observación visual. Si pasa a 1, conservar estado y medir J6 con driver alimentado antes de intentar otra orden. Sin reset/regrabación/cambio de código ni ensayo ON indicado.

## 074 — 2026-11-12 — RX cambia a alto al alimentar el driver

**Dato del usuario:** al conectar/alimentar el driver siguiendo el paso anterior, GPIOB.IDR bit10 devuelve $6=1. Contrasta con PB10=0 y 18 V en J6 del estado previo. No hay todavía medida de J6 con driver alimentado ni nueva orden OFF informada. Se conserva en el seguimiento de tests/results/p3-led-off-01-io-error-20261112.json.

**Interpretación acotada:** RX dejó de indicar bus alto al muestrear; esta condición es compatible con bloqueo previo a TX, pero una muestra no identifica causa ni confirma caída física de tensión. No se cambia código, polaridad, dirección ni tiempos para forzar transmisión.

**Paso indicado:** no enviar ON/OFF. Medir tensión continua diferencial entre J6.1/J6.2 con driver alimentado, sin mover cables ni unir dominios, y apagar después el driver para no dejar LED encendido durante diagnóstico. Conservar MCU/depurador y fuente independiente del bus. Según esa lectura se distinguirá si revisar carga/cableado del bus o receptor. Medición y apagado aún no informados.

## 075 — 2026-11-12 — Tensión de bus cae a 0 V con driver conectado

**Medición informada:** usuario midió 0 V entre bornes J6 con driver conectado en la condición guiada de alimentación. Junto con PB10=1, confirma ausencia de nivel alto del bus en esa condición; antes informó 18 V y PB10=0. No se aportan corriente, oscilograma ni inspección de conexiones. Evidencia actualizada en tests/results/p3-led-off-01-io-error-20261112.json.

**Diagnóstico alcanzado:** la guarda previa a TX bloqueó coherentemente porque el bus no estaba en reposo alto. No es evidencia de rechazo de OFF ni motivo para reasignar, invertir RX o eliminar la guarda. Causa raíz aún abierta: cableado/corto, carga, fuente/limitador/interfaz o driver no aislados.

**Continuación segura:** apagar driver, fuente 24 V y MCU antes de inspección. Comprobar que el par de J6 termina únicamente en DA+/DA− del LCM y el LED en Vo+/Vo−; PUSH, red y SYN no son bornes DALI. Pedir identificación clara de extremos/foto de borneras. No puentear limitador, DALI_B con GND_DALI ni dominios de masa; no hacer continuidad con alimentación aplicada ni reconectar LED energizado. Sin cambios de firmware ni nuevas órdenes indicadas. Apagado e inspección aún pendientes de confirmación del usuario.

## 076 — 2026-11-12 — Cortocircuito informado; reinicio del ensayo OFF

**Información del usuario:** «Habia un corto, vamos de vuelta». Hallazgo coherente con 18→0 V de bus al conectar driver, PB10=1 e IO_ERROR previo a TX. No se informó ubicación, reparación detallada ni medidas posteriores; no se declara recuperación ni ausencia de daño. Evidencia anterior conserva el fallo y agrega seguimiento, sin reclasificarlo como prueba negativa deliberada.

**Continuación:** corrección/revisión del corto con todo desenergizado, un solo LCM en 0 y DIP 350 mA, LED montado. Con MCU inicializada/pausada, alimentar bus y driver; comprobar PB10=0 y tensión J6 con driver alimentado antes de repetir p3_off0. Leer p3_status/p3_light_status y confirmar apagado visual. Si bus vuelve a bajo, cortar driver sin insistir. No indicar ON hasta OFF aprobado ni reasignar/regrabar por este hallazgo. Sin cambios de firmware ni pruebas físicas ejecutadas por el asistente.

## 077 — 2026-11-12 — OFF tras corto: bus a 18 V, consulta sin respuesta

**Resultado del usuario:** LED no se apagó; bus informado a 18 V. p3_status $3: FAILED/NO_REPLY (state=4/result=2), last_tx=416 (0x01A0), last_rx=0x100, frames=2, answers=0, elapsed_ms=110, errores DMA/RX=0, run_id=1. p3_light_status $4 conserva niveles centinela y off_attempted=1. Evidencia tests/results/p3-led-off-02-no-reply-20261112.json. Se conserva aviso «No breakpoint number 2» tras parada temporal en hook terminal; no se atribuye el silencio DALI a ese aviso.

**Interpretación:** a diferencia del IO_ERROR previo, se superó la guarda y terminaron los dos intercambios software: OFF 0x0100 y QUERY ACTUAL LEVEL 0x01A0 a dirección 0, sin respuesta válida en esta última. OFF por sí mismo no tiene confirmación backward. No se demuestra forma de onda, recepción ni nivel de luz; 18 V es medida continua, no caracterización TX/RX. Causa aún abierta: dirección/identidad actual, conexiones/PHY o equipo no aislados. No reasignar por inferencia ni declarar daño por el corto.

**Próxima comprobación:** p3_scan de solo consulta, seguido de p3_status, para revisar respuestas en 0–63 sin escribir direcciones ni encender. Sin ON, assign, reset/regrabación ni modificación de firmware. Conservar observaciones y apagar driver entre tandas de diagnóstico para no prolongar iluminación sin aceptación térmica. No se ejecutó scan todavía desde este resultado.

## 078 — 2026-11-12 — Scan interrumpido por BAD_REPLY y nueva caída de bus

**Resultado informado:** p3_scan termina en hook, mailbox $5 state=4/result=3 BAD_REPLY, last_tx=23441 (0x5B91: consulta de presencia a 45), last_rx=0x100, frames=46, answers=0, máscaras=0, elapsed_ms=2530, dma_errors=0/rx_errors=1, run_id=2. Usuario informa que el bus volvió a caer, sin valor numérico ni momento exacto. Evidencia íntegra tests/results/p3-led-scan-01-bus-fall-20261112.json.

**Interpretación:** scan no completó 64 direcciones y no detectó respuesta válida; dirección 45 es la consultada al fallar, no equipo encontrado. RX inválido no demuestra respuesta real del LCM ni motivo para relajar decodificador. Caída repetida requiere diagnóstico eléctrico; corto previo informado no acredita su localización ni reparación definitiva, y no se afirma causa raíz, daño o sobretemperatura.

**Detención indicada:** apagar driver y fuente 24 V sin manipular conexiones, conservando MCU alimentada/pausada para guardar edge_count, overrun, captured y PA8 ODR bit8 antes de reset/reflash/otra operación. Luego retirar también alimentación MCU antes de inspección. Solicitar ubicación exacta del corto original y cómo se corrigió. No insistir con scan/OFF/ON ni assign; no puentear limitador/masas ni modificar guardas/temporización por este síntoma. Capturas, apagado e inspección todavía pendientes de información del usuario.

## 079 — 2026-11-12 — Corrección: corto no confirmado; caída asociada al envío

**Aclaración del usuario:** ya no está seguro de que hubiera un corto; comportamiento fue igual antes/después y el bus cae al enviar una orden. **Se retira la suposición de corto localizado/corregido** de la continuación 076–078. Esas entradas conservan cronología del reporte, no una causa demostrada. Tensiones y resultados GDB se conservan, pero el momento causal exacto de las primeras lecturas no está aislado. Los tres JSON de esta tanda agregan esta corrección.

**Revisión de código actual:** exchange/done y main antes de p3_operation_finished llaman release, que deshabilita DIER/CR1 de TIM1, CCR de DMA1 canal5 y escribe PA8 HIGH en BSRR. Eso es intención del programa, no prueba física de liberación. No se identificó una causa suficiente para cambiar fuentes, bajar guardas o relajar el receptor. Las pruebas existentes del ISR no acreditan todos los efectos eléctricos de TX/DMA.

**Diagnóstico solicitado:** distinguir lectura baja durante tráfico (el bus conmuta por diseño) de nivel persistente cerca de cero después de la parada terminal; pregunta pendiente al usuario. Leer PA8 ODR e IDR en la pausa actual antes de reset/reflash, sin repetir órdenes. Mantener driver/fuente bus apagados durante análisis prolongado, MCU alimentada para conservar evidencia. Si ODR y pin están altos, seguir aislamiento de interfaz/driver/fuente sin afirmar que toda temporización firmware quedó validada. Sin prueba nueva ejecutada ni código modificado.

## 080 — 2026-11-12 — PA8 alto después de reinicio, no captura del fallo

**Aclaración y lecturas:** usuario había reiniciado STM32 antes de leer GPIOA. ODR bit8 devuelve $2=1 e IDR bit8 devuelve $3=1. Se guarda tests/results/p3-led-pa8-after-reset-20261112.json. No aportó estado mailbox/clock en este mensaje ni confirmó duración de caída después de parada terminal.

**Alcance:** PA8 alto coincide con reposo después del reset, pero no acredita liberación posterior a OFF/scan anteriores; no se descarta problema de TX/PHY/fuente/driver. La captura previa puede haber sido reiniciada y no debe presentarse como preservada. Sin motivo demostrado para regrabar/cambiar firmware.

**Próximo ensayo acotado:** con P3 inicializado en reposo y bus estable cercano a 18 V con driver alimentado, una sola orden p3_off0. Esperar parada automática y, sin reset/F8/otra orden, leer p3_status, PA8 ODR/IDR y PB10, además de medir J6 después de la parada. Si bus no está alto antes, no enviar. No indicar ON, assign ni scan repetitivo. Apagar driver/fuente después de recoger datos para no prolongar ensayo. Resultado de esta reproducción aún pendiente.

## 081 — 2026-11-12 — OFF sin efecto, bus y pines vuelven a reposo en esta reproducción

**Datos del usuario:** p3_off0 termina FAILED/NO_REPLY, mailbox $4 last_tx=0x01A0, last_rx=0x100, frames=2, answers=0, elapsed_ms=110, errores DMA/RX=0 y run_id=1. LED sigue encendido; J6 quedó en 18 V después del comando. Seguimiento en la misma conversación: PA8 ODR $5=1, PA8 IDR $6=1 y PB10 IDR $7=0, sin nuevo reset informado entre operación y lecturas. Evidencia tests/results/p3-led-off-03-idle-no-reply-20261112.json. Aviso de breakpoint repetido conservado sin atribuirle causalidad.

**Conclusión acotada:** bus alto y PA8 liberado al final de este intento; caída persistente no reproducida aquí. Esto no verifica forma de onda TX ni recepción por el LCM. El problema observable sigue siendo OFF sin efecto visual y consulta ACTUAL LEVEL a 0 sin respuesta. Corto no confirmado; no se da por reparado nada ni por validada toda la capa eléctrica.

**Siguiente prueba:** consulta de presencia p3_verify0, que funcionó el 11/11, con driver y bus alimentados. Capturar p3_status, edge_count, overrun y captured antes de reset/otra operación. Si responde, distinguir presencia de lectura de nivel; si no, continuar diagnóstico de dirección/PHY sin reasignar por inferencia. Sin ON, cambio de firmware o nuevas pruebas ejecutadas por el asistente.

## 082 — 2026-11-12 — Verify0 sin flancos; diagnóstico broadcast de solo lectura

**Resultado físico aportado:** p3_verify0 falla VERIFY_FAILED (state=4/result=6), last_tx=0x0191, last_rx=0x100, frames=1, answers=verified=0, elapsed_ms=55, errores DMA/RX=0 y run_id=2. Captura edge_count=0, overrun=false y 24 entradas cero. Evidencia tests/results/p3-led-verify0-01-silent-20261112.json. Es silencio de esa ventana, no respuesta corrupta ni prueba de ausencia/dirección cambiada. No se confunde con BAD_REPLY del scan anterior.

**Incremento diagnóstico:** p3_commission.c incorpora operación 8, QUERY CONTROL GEAR PRESENT broadcast 0xFF91; p3.gdb agrega p3_probe. Requiere un único equipo físico (confirmado en este banco). Una sola consulta sin iluminación, readdressing, commissioning o escritura persistente. Respuesta 0xFF produce OK, silencio NO_REPLY y corrupción BAD_REPLY. No determina dirección ni cantidad de equipos. Macros nuevas con ELF previo no bastan; requiere recompilar/cargar P3_Debug. Se preservan mailbox de 88 bytes/v1 y temporización/PHY/RX actuales; no se altera una guarda para forzar respuesta.

**Software:** 4316 checks C portables, 57998 del ISR y 18 Python aprobados. Nuevo probe probado en las 64 direcciones y equipo sin dirección, silencio/byte inválido/corrupción/error/deadline; conserva nivel/dirección y no emite OFF/DAPC ni inicialización. ARM portable y CubeIDE P3_Debug compilados sin errores/advertencias. GDB sin target ejecuta p3_probe con p3_request sustituido por impresión y produce exactamente c0de0008. Evidencia tests/results/p3-probe-software-20261112.json. ELF CubeIDE SHA-256: 98cdc74e208c14c09ebd3e613aab00de7a0331fcc065f7ccf6c3d5cb73f3e38c. No se inició OpenOCD ni se grabó MCU desde el asistente.

**Documentación y continuación:** guía LED, tabla P3 y CONTINUAR actualizados. Con driver/fuente apagados, cargar nuevo ELF por flujo CubeIDE/OpenOCD ya establecido; iniciar y pausar en reposo. Después alimentar bus/único driver y enviar solo p3_probe, leer status/captura y tensión posterior antes de reset. Si tampoco responde, revisión física TX/RX con compañero sigue pendiente; no deducir falla de dirección ni reasignar. Validación de iluminación aún no aprobada; sin ON indicado. Cambios locales sin commit/push nuevo solicitado.

## 083 — 2026-11-12 — Probe broadcast silencioso; usuario elige comparación sin LED

**Resultado físico del usuario:** p3_probe transmite consulta intentada 0xFF91 (last_tx=65425) y termina FAILED/NO_REPLY, frames=1, answers=0, last_rx=0x100, elapsed_ms=55, errores DMA/RX=0 y run_id=1. Captura edge_count=0, overrun=false y array de 24 elementos cero. Evidencia tests/results/p3-probe-01-silent-20261112.json. Aviso de breakpoint repetido no se interpreta como causa. No se aportó aquí salida matched ni nueva medición de J6.

**Alcance:** una dirección corta distinta de 0 no explica por sí sola el silencio broadcast. Sigue sin observarse actividad en la ventana RX; eso no acredita emisión física válida, recepción por el LCM, ausencia de respuesta eléctrica o salud de toda la ruta RX. No se afirma driver averiado. Siguiente aislamiento de TX/RX con instrumento puede hacerlo el compañero según preferencia previa; todavía sin captura instrumental.

**Nueva decisión del usuario:** probar sin LED antes de continuar. Se prioriza esta comparación sobre preparar otra prueba de osciloscopio. Desconectar carga únicamente con driver desenergizado y salida descargada; retirar fuente del bus antes de manipular cableado y conservar MCU para diagnóstico si no se modifica su conexión. Vo+/Vo− separados/protegidos, sin cortocircuitar. Mismo firmware, DIP 350 mA, único driver y par DA sin cambios. Repetir solo p3_probe, capturar status/RX y J6, sin ON ni assign. Prueba breve de comunicación sin carga, no operación indefinida o ensayo de luz. Si vuelve respuesta, indica diferencia asociada a carga en esos intentos sin aislar aún EMI/alimentación/cableado u otra causa. Si no, mantener diagnóstico abierto. Desconexión/resultados sin LED aún pendientes.

## 084 — 2026-11-12 — Probe sin LED también silencioso; siguiente aislamiento instrumental

**Resultado del usuario en comparación sin LED:** p3_probe termina FAILED/NO_REPLY (state=4/result=2), last_tx=0xFF91, last_rx=0x100, frames=1, answers=0, elapsed_ms=55, dma_errors=rx_errors=0 y run_id=1. edge_count=0, overrun=false y captured con 24 entradas cero. Evidencia tests/results/p3-probe-02-no-led-silent-20261112.json. No se aporta nueva tensión de J6 ni oscilograma en este mensaje.

**Conclusión:** desconectar el LED no recuperó comunicación en los intentos comparados; no atribuir causa exclusivamente a carga, dirección o supuesto corto. El contador de captura cubre ventana backward; puede haber eco durante TX que el firmware descarta. No prueba emisión física ni daño del LCM. No corresponde repetir barridos o reasignar sin nueva evidencia.

**Entrega para compañero:** docs/firmware/diagnostico-p3-tx-rx.md prepara captura única de p3_probe en TP7/PA8 y TP8/PB10, referencias solo TP6. Escalas/trigger propuestos sujetos al modelo/manual; registra formas TX/eco/backward y separa intención de software de medición. Masas GND/GND_DALI/DALI_B no se unen; DA/LED/red quedan fuera de la captura con sondas comunes. Documento no es ensayo ejecutado. Se respeta preferencia de dejar osciloscopio al compañero; no se lo exige al usuario ni se envían mensajes a terceros.

**Estado:** sin cambios nuevos de firmware, build o suites por este resultado documental. Bus/driver se apagan al finalizar lectura para conservar terminales sin carga protegidos. Próximo trabajo depende de evidencia física TX/RX; no se propone ON/assign. Corto no confirmado, aceptación de iluminación pendiente y fallos preservados.

## 085 — 2026-11-12 — Usuario dispone de Tektronix TBS1042; preparación de captura

**Cambio de preferencia/contexto:** usuario informa que ahora tiene el osciloscopio y solicita guía para medir; confirma modelo Tektronix TBS1042. Se continúa esa tarea, sin mantener como bloqueo la preferencia anterior de dejar la medición al compañero. Cantidad/tipo/atenuación de sondas aún no respondidos.

**Preparación:** se revisaron testpoints en lectura-esquematicos y manual oficial TBS1000 077-0760-00 (incluye TBS1042). Guía diagnostico-p3-tx-rx agrega menú de canales DC/atenuación coincidente, ACQUIRE Sample, 1 V/div, 5 ms/div, trigger Edge/CH1/Falling/Normal/DC a ~1,5 V y SINGLE. Trigger desplazado a izquierda para registrar TX y posible backward. Modelo tiene 2500 puntos; se retira expectativa genérica de 1 MS/s a 50 ms de ventana. La tasa real queda por registrar y una ampliación no crea muestras nuevas.

**Conexiones indicadas:** con todo apagado, CH1 TP7/PA8, CH2 TP8/PB10, ambas referencias TP6/GND MCU. No medir J6/DA/salida LED/red con masas comunes ni unir GND_DALI/DALI_B. Una sonda permite empezar solo por TX, dejando limitación explícita. LED desconectado, 350 mA y un solo driver, firmware probe actual, sin ON/assign. Captura única p3_probe después de inicialización y armado Single. No se operó scope ni target desde el asistente; sondas conectadas, capturas y voltajes aún no informados. No se ejecutan suites/build por actualización documental.

## 086 — 2026-11-12 — Primera foto instrumental en TP7; medición secuencial con CH1

**Datos del usuario:** informa «Tengo solo chanel 1», aporta foto TBS1042 y confirma después «Se tomo en tp7». Se guarda foto original sin alterar en tests/results/p3-scope-20261112/tp7-ch1-01.jpeg y lectura/límites/hash en JSON contiguo. Pantalla muestra Acq Complete, CH1=1 V/div, tiempo=2,5 ms/div y trigger descendente CH1 a 1,52 V; holdoff=500 ns. Se ve tren de pulsos con reposo alto antes y después. No se recibió nuevo p3_status, menú de atenuación ni confirmación explícita del factor físico de sonda/masa junto con foto.

**Conclusión acotada:** actividad física de TX en TP7 observada. No afirmar que la palabra sea exactamente 0xFF91, tiempos dentro de tolerancia, tensión absoluta correcta o llegada al driver; faltan cursores/CSV y atenuaciones verificadas. RX no se midió simultáneamente y edge_count anterior corresponde solo ventana posterior a TX.

**Continuación con un canal:** conservar foto TX; apagar driver/fuente/MCU antes de mover punta a TP8. CH1 permanece como canal del instrumento aunque mida RX; masa solo TP6. Ajustar 5 ms/div para incluir respuesta posterior, trigger Edge/Rising (RX invertido), ~1,5 V, marca T a izquierda y SINGLE. Restaurar inicialización P3/reposo al reenergizar y ejecutar solo p3_probe, sin F8/Suspend durante operación. Guardar foto completa y p3_status. Se busca eco y posible backward para aislar ruta física, sin declarar dos capturas simultáneas. No se midió RX todavía ni se modificó firmware.

## 087 — 2026-11-12 — Consulta sobre medición directa del bus

**Pregunta del usuario:** si puede medir directamente el bus con el osciloscopio. Equipo confirmado TBS1042 y uso actual de una sonda/canal; no se informó sonda diferencial ni entrada aislada.

**Respuesta y límite:** no indicar conectar una sonda pasiva común directamente entre J6. La pinza de referencia del osciloscopio de banco se referencia a tierra y puede unir dominios o crear retorno indebido según conexiones reales; GND MCU, GND_DALI y DALI_B no son intercambiables, ni el bus puede tratarse como SELV por su tensión continua medida. No levantar tierra del instrumento ni anular limitador. Una medición directa requiere sonda diferencial/instrumento aislado con rangos de modo común/diferencial y categoría adecuados y revisión del montaje. El multímetro diferencial en J6 ya usado es otra medición; no valida forma de onda.

**Paso vigente:** seguir secuencialmente con CH1 en TP8 y referencia TP6, sondas movidas con alimentación retirada, para observar eco/retorno del lado MCU. No se prohíbe conceptualmente medir DA; se evita aplicar el método de masa común actual a ese dominio sin equipo/método revisados. Sin medición directa ni nuevas capturas recibidas.

## 088 — 2026-11-12 — TP8 sin señal informada y tomacorriente sin tierra confirmado

**Datos nuevos:** usuario informa «No medimos nada en tp8» y cuestiona por qué no medir bus porque el osciloscopio «no tiene tierra». A pregunta aclaratoria responde «El enchufe tomacorriente no tiene tierra». No aportó foto RX, estado de trigger/armado, tensión plana ni comandos de esa captura. Evidencia tests/results/p3-scope-20261112/tp8-no-signal-pe-missing.json; foto TP7 previa conserva observación e incorpora esta condición de montaje posterior, sin descartarla ni validarla como aceptación eléctrica.

**Manual contrastado:** TBS1000 077-0760-00, General Safety Summary y Safety Class: TBS1042 es Clase I, referencia a tierra y requiere conductor PE conectado; retirar o carecer de tierra no crea aislamiento de entradas. Sonda común/chasis/BNC no son una medición diferencial flotante. El dominio DALI y su limitador no se referencian a GND MCU por inferencia.

**Detención de instrumentación:** indicar apagar driver/fuente bus y apagar scope antes de cambiar conexiones; no continuar capturas con toma sin PE ni conectar pinza pasiva al bus. Usar alimentación/tierra verificadas y cable apropiado; no sustituir protección por pinza a placa ni un adaptador. Alternativa de medida diferencial/aislada requiere equipo y método con rangos/categoría adecuados, sin autorizar operar este scope sin su PE. Causa de silencio DALI aún abierta. Una vez corregida alimentación del instrumento, revisar configuración RX/trigger y capturar TP8; no se deduce fallo del receptor de un «no medimos nada» sin detalles. Sin cambios de firmware, nueva compilación ni operación física del asistente.

## 089 — 2026-11-12 — Métodos para observar DA y aclaración de tierra de protección

**Pedido:** usuario quiere ver la señal real del bus, señala TX observado y sostiene que suele usar el scope sin tierra. Se reconoce que medir DA es técnicamente posible; no se confunde limitación del montaje/equipo actual con imposibilidad general. TX en TP7 muestra pulsos, sin aceptación aún de todos sus bits/tiempos ni entrega al LCM.

**Contraste de fabricante:** Tektronix, Floating Oscilloscope Measurements and Operator Protection (51W_10640_1), indica no anular protección mediante cable sin tierra o aislamiento de alimentación del scope. FAQ de Tektronix permite medición pseudo-diferencial con dos sondas y resta, referencias compartidas correctamente elegidas y límites de entrada respetados; no crea aislamiento ni reemplaza PE. Ficha LCM-40DA especifica ensayo I/P-DA 1,5 kVAC y O/P-DA 1,5 kVAC, que por sí solo no acredita SELV/aislamiento seguro de toda la instalación ni referencia común adecuada. No se atribuye conexión galvánica directa de DA a red por su rótulo primary-side.

**Alternativas delimitadas:** sonda diferencial con rangos/categoría adecuados permite observar A−B con un canal, manteniendo PE del TBS1042. Dos sondas/resta puede ser alternativa tras revisar fuente de 24 V y referencias; no se dan todavía puntos de masa para implementarla porque fuente/otras conexiones y protección actual no están verificadas. DALI_B es retorno del limitador, no GND_DALI, y conectar referencias por inferencia puede alterar el circuito. Falta marca/modelo fuente 24 V y disponibilidad de segunda sonda: se preguntan sin pedir permisos ni operar hardware. No se reanuda uso del TBS1042 sin su PE por el historial de uso referido.

**Estado:** sin cambios de código ni nuevo ensayo. Mediciones/documentación preservadas; no se afirma causa raíz ni receptor averiado a partir de TP8 sin señal. Se continúa revisión de método al recibir datos, con driver/bus apagados mientras se cambian conexiones.

## 090 — 2026-11-12 — Hipótesis de aisladores dañados y medición directa de bus aclarada

**Información del usuario:** sospecha que se quemaron los optoacopladores porque ve TX STM32 y no captura señal en el bus. Aclara que conectaron punta y pinza de la sonda a los bornes del bus y el osciloscopio sigue operativo, pero no capturaron señal al enviar. No identifica U3/U4 averiado, mediciones por componente, referencia exacta ni estado de trigger. Evidencia tests/results/p3-scope-20261112/suspected-isolator-direct-bus-attempt.json. Toma sin PE era condición previa confirmada; no se informó corrección.

**Alcance y revisión:** se conserva como hipótesis, no daño confirmado. Cadena TX prevista 3,3 V/U3/R17/PA8 y salida U3→R15/R16→Q4→bus por D3; una falla de alimentación, soldadura, resistor, Q4, D3 o medición puede producir la observación. U4 RX sin actividad no prueba daño propio si el bus no conmuta. La foto TP7 acredita pulsos, no palabra/timing validados ni corriente de entrada a U3. TI identifica ISOM8110 como opto-emulador; no se diagnostica como quemado solo por continuidad/diodo o ausencia de respuesta global. MPN realmente montado sigue por identificar si se repara.

**Instrumentación y próxima aclaración:** preguntar en cuál borne estaba pinza, si Single quedó Ready/Armed o Acq Complete y tensión plana/polaridad. Un trigger de 1,5 V configurado para lógica 3,3 V puede no cruzar la forma de onda real del bus; ausencia de disparo no es ausencia de señal. Referencia invertida altera signo. Se indica apagar alimentaciones antes de retirar sonda y conservar pantalla, sin repetir conexión ni tomar funcionamiento posterior del scope como validación del método. No se dan nuevas medidas energizadas con toma sin PE, ni puentes de aislamiento/limitador.

**Estado:** sin reemplazo de componentes, cambios BOM/KiCad/firmware, nuevas suites o pruebas físicas del asistente. Diagnóstico de causa raíz y daño siguen abiertos; respuesta a aclaración pendiente.

## 091 — 2026-11-12 — Usuario confirma trigger incorrecto; nueva captura pendiente

**Aclaración:** usuario reconoce que tenían mal el trigger y propone probar de nuevo. Se incorpora al seguimiento de suspected-isolator-direct-bus-attempt.json. La falta de captura anterior no se usa para declarar ausencia de modulación o U3/U4 quemados. No se informó aún nueva forma de onda, bornes de referencia ni ajuste usado.

**Condición pendiente independiente:** no se recibió confirmación de PE corregida en TBS1042 ni método diferencial/referencias revisado para medir DA. El ajuste de trigger no sustituye esa condición; no se indica repetir la conexión pasiva directa entre bornes con el montaje previo. Fuente/banco apagados mientras se ajustan conexiones. Una vez preparado el método apropiado, guardar una captura única con escala, trigger y estado P3, sin cambiar piezas/firmware por el diagnóstico anterior. Sin nueva medición ejecutada desde el asistente.

## 092 — 2026-11-12 — Respuesta DALI recuperada con placa de reemplazo

**Datos del usuario:** informa que la placa se había roto y que la cambiaron; «medimos todo perfecto». p3_probe para en hook y p3_status $2 muestra DONE/OK (state=3/result=1), last_tx=0xFF91, last_rx=0xFF, frames=answers=1, elapsed_ms=55, errores DMA/RX=0 y run_id=2. Evidencia tests/results/p3-probe-03-replacement-board-ok-20261112.json.

**Aceptación acotada:** una respuesta válida de presencia broadcast con placa de reemplazo; se recuperó comunicación en esa condición. Se conserva reporte de falla de placa anterior sin afirmar U3/U4 quemados ni componente aislado. Broadcast no acredita dirección corta 0 ni LED encendido/apagado. «Todo perfecto» se registra como valoración del usuario, sin inventar oscilogramas, amplitudes, tiempos, identidad de la placa, condición PE corregida ni prueba formal de aislamiento.

**Continuación:** mismo firmware P3, sin reasignar. Verificar dirección 0 con p3_verify0 y copiar p3_status. Después OFF/readback si responde; reanudar pulso de LED solo con montaje de carga confirmado y OFF aprobado. LED quedó desconectado en comparación anterior y reconexión actual no fue informada. No se pide regrabar ni repetir instrumentación para este paso lógico. Estado/ubicación de placa averiada se documentará al identificar componente, no por inferencia.

## 093 — 2026-11-12 — Macro OFF rechazada por versión de diagnóstico

**Salida del usuario:** p3_off0 informa «Illumination extension absent. Rebuild/load P3_Debug.». Se conserva tests/results/p3-light-macro-version-guard-20261112.json. Esa rama ocurre si g_p3_light.version no compara igual a 1; no se ejecuta p3_request y no se solicita OFF en esa invocación. No se aportaron aún valor real de g_p3_light, estado P3 ni comparación Flash/ELF.

**Revisión local:** p3_commission inicializa .version=1, mapa P3_Debug ubica g_p3_light en 0x20000058 y mailbox en 0x20000000; startup copia .data antes de main. Perfil compartido carga imagen/símbolos, resetea y carga macros; no se observaron ni operaron ajustes de sesión actual del usuario. Verificación de fuente/perfil no demuestra contenido real de su Flash/RAM.

**Siguiente diagnóstico de solo lectura:** p3_status, p3_light_status, p/x &g_p3_light y compare-sections .text con target pausado; decidir carga/inicialización solo después de esos datos. No alterar marcador de versión ni saltar guarda para encender. Recuperación broadcast en placa de reemplazo se conserva; este aviso todavía no identifica otra avería ni prueba que falte la extensión. Sin cambios de firmware/macros ni regrabación/suites por registrar error.

## 094 — 2026-11-12 — Guarda de iluminación coherente y código comparado matched

**Lecturas del usuario:** p3_status $2 WAITING/state=1, command=0, result=0, run_id=frames=0, clock_hz=8000000, errores cero. g_p3_light $3 version=1 y demás campos cero. Símbolo $4=0x20000058. compare-sections .text informa matched en 0x0800010C–0x08001080. Datos completos tests/results/p3-light-guard-ready-20261112.json.

**Interpretación:** condición actual inicializada coherente con la guarda; código .text coincide con ELF del depurador. No se explica retrospectivamente el rechazo 093 sin su lectura simultánea ni se atribuye a una causa inventada. off_level=0 con off_attempted=0 es valor inicial, no OFF observado. No se declara iluminación aprobada.

**Continuación:** repetir solo p3_off0 desde pausa actual, dejar que macro reanude/pare y leer p3_status/p3_light_status. Esperado DONE/OK, off_level=0 y off_attempted=1; verificar observación de LED si conectado. Sin reset/F8 manual/regrabación/asignación innecesaria. Resultado OFF posterior aún pendiente, sin cambios de código o suites nuevas.

## 095 — 2026-11-12 — Actuación visible LED; pulso temporizado y diferencia 160→159

**Salida del usuario:** ejecuta p3_off0 y p3_on0, informa que pudo apagar/prender y que luego de un par de segundos se apagó. Estado posterior a ON: FAILED/VERIFY_FAILED (state=4/result=6), last_tx=0x01A0, last_rx=0, frames=9, answers=6, elapsed_ms=2495, errores RX/DMA=0 y run_id=2. g_p3_light requested=160, min=149, max=254, expected=160, observed=159, off_level=0, off_attempted=2. Evidencia tests/results/p3-led-pulse160-observed159-20261112.json. No se aportó mailbox separado del primer OFF; se conserva observación visual sin inventar sus contadores.

**Interpretación:** apagado posterior es el comportamiento diseñado de p3_on0: mantiene 2000 ms y manda OFF, incluido cleanup. Nueve intercambios nominales de 55 ms más 2000 ms son coherentes con 2495 ms informado. Se observó actuación real de luz y readback final cero, pero la operación no pasa la comprobación exacta porque driver informó 159 frente a 160 solicitado. No se declara protección térmica/disparo espontáneo ni se atribuye la diferencia a una causa aislada. Cuantización/reporte o transición pendiente son hipótesis, no diagnósticos. No se cambia tolerancia ni configuración persistente para esconder el fallo.

**Continuación propuesta:** una prueba p3_level0 180 en las mismas condiciones, esperar autoapagado/parada y copiar p3_status/p3_light_status. Comparar requested/expected/observed y final OFF para determinar si la diferencia de un código se repite; no encendido continuo ni fade/NVM nuevos. No se acredita aceptación térmica, potencia medida, endurance ni gateway KNX por esta actuación. Sin modificación de código/suite por registrar la medición.

## 096 — 2026-11-12 — Comandos funcionales; discrepancia de nivel 180→176

**Datos del usuario:** p3_level0 180 termina FAILED/VERIFY_FAILED, last_tx=0x01A0, last_rx=0, frames=9, answers=6, elapsed_ms=2495, errores RX/DMA=0 y run_id=6. Diagnóstico requested=expected=180, min=149, max=254, observed=176, off_level=0 y off_attempted=2. Usuario remarca «Los comandos funcionan» y pregunta qué está pasando. Evidencia tests/results/p3-led-pulse180-observed176-20261112.json. No se inventan operaciones run_id=3–5 no aportadas.

**Conclusión vigente:** encendido/apagado funcional observado y reconocido por usuario; el indicador de fallo actual corresponde a igualdad estricta de ACTUAL LEVEL a los 2000 ms, no a ausencia de respuesta ni fallo ON/OFF. Se recibieron seis respuestas y el apagado final informa 0. Diferencia 180→176 es cuatro códigos y no respalda aceptar genéricamente ±1. Se mantiene la evidencia del fallo específico sin degradar todo el resultado funcional a «no funciona» ni declarar dimming exacto aprobado.

**Hipótesis y alcance:** transición fade todavía en curso o representación/cuantización del LCM no están distinguidas. Contraste primario Microchip/Beckhoff: QUERY FADE TIME/FADE RATE 0xA5 es de lectura; ACTUAL LEVEL 0xA0 puede representar una transición mientras DAPC alcanza el objetivo según fade. No se atribuye esa causa al banco sin lectura. Si se continúa esa investigación, obtener fade/status/evolución temporal antes de cambiar tolerancia o parámetros persistentes. No se modificó firmware ni se indicó otra tanda de niveles/encendido prolongado para responder esta consulta. Resultado global: ON/OFF comprobado; lectura de nivel exacto/aceptación térmica pendientes.

## 097 — 2026-11-12 — Revisión de dimming y programa local de solo switch

**Pedido y alcance final:** usuario autoriza revisar lo necesario y preparar control con switch. Añade inicialmente potenciómetro, informa valor 1 kΩ y pide entradas del esquema; luego restringe expresamente «solo el switch por ahora» y pregunta por el pull-up. Se respeta la corrección: la entrega final no configura ADC ni depende de potenciómetro; el prototipo intermedio con ADC se retiró de fuentes finales antes de esta entrega, sin cargarlo en placa.

**Esquema contrastado:** 01_Inputs y netlist/PCB coinciden: J1.1=GND MCU, J1.2=IN_RAW1→R3=1 kΩ→PA0/U1.25. R1=10 kΩ y R2=1 kΩ ya montadas son alternativas seleccionadas por JP1: pines 1–2 eligen R1 y 2–3 R2. No se agrega resistencia externa ni pull-up interno por inferencia. JP2/C1 opcional queda abierto para antirrebote software. Para el reóstato futuro, J2/PA1 y JP3 2–3 seleccionarían R5=1 kΩ; 1 kΩ de reóstato daría ~0–1,65 V nominal. Eso es explicación del esquema, no medición física ni parte del programa final.

**Revisión implementada:** p3_commission/p3.h agregan consultas de solo lectura de MIN/MAX, FADE TIME/RATE, ACTUAL LEVEL y STATUS (operación9/p3_diagnose0; operación10 para observación). P3 mantiene comparación exacta de los pulsos de dos segundos y los resultados 160→159/180→176; no se cambia tolerancia ni se escribe fade/NVM para ocultarlos. Causa física de esa representación o transición aún pendiente. Nuevo p3_set_output permite aplicar nivel a equipo0 sin auto-OFF y consultar nivel/status; su éxito describe comunicación y OFF verifica cero. Estado deseado/enviado/observado se conserva separado; la semántica binaria local no declara validada exactitud de dimming.

**Programa CubeIDE:** nueva configuración **Local_Debug** dentro de smarthouse_bridge, ELF Local_Debug/smarthouse_bridge_local.elf. p3_local.c/h implementan switch mantenido activo bajo, muestreo5 ms/antirrebote30 ms, arranque OFF, apertura inicial requerida, ON al código160 acotado al MIN/MAX del driver y techo200, OFF al abrir. No se apaga a los dos segundos. Solo el primer plano transmite; SysTick solo observa/filtra contacto. No reenvía ON continuamente, consulta estado/nivel cada segundo y ante fallo recupera mediante OFF a ritmo acotado, sin reencender un switch mantenido cerrado hasta liberarlo. Guarda ocho muestras de nivel/status/tiempo para investigar fade durante la siguiente prueba. local_status/local_history y local_stop documentados; local_stop intenta OFF y para en hook, sin garantía física si falla bus/CPU. Local posee el bus con g_p3.state=BUSY y bloquea macros manuales P3.

**Integración y herramientas:** p3_target conserva TIM1/DMA y captura TIM2; el modo local solo añade lectura digital PA0 con resistencia externa, sin ADC ni WFI. No se regeneró .ioc ni se tocó vendor, hardware/BOM o KNX. Generador de perfil admite -Configuration Local_Debug y creó perfil local **smarthouse_bridge Local OpenOCD**, categoría GDB Hardware Debugging, mismo servidor externo. No se inició OpenOCD ni se programó target. Debug, Release y P3_Debug comparados estructuralmente con HEAD y preservados. Productos Local_Debug y perfiles siguen ignorados. Preferencias personales ya modificadas se conservan sin descartar/publicar.

**Verificación ejecutada:** 4337 checks C de protocolo/commissioning/perfil/output, 57998 del ISR real con registros dobles, 46 de aplicación local (arranque cerrado, rebotes, ON persistente >2s, OFF, diferencias de nivel sin falso error de transporte, lectura cero durante fade sin reenvío continuo, recuperación/bus tardío, límites/fallos, ring y wrap) aprobados. 18 Python raíz aprobados. Verificación de archivos hardware55 componentes/135 pads/cuatro hojas OK. Builds ARM portable P3/Local y CubeIDE P3_Debug/Local_Debug: cero errores/advertencias. Local CubeIDE text=5912/data=444/bss=2316 (incluye reserva de stack, no uso máximo medido). GDB sin target carga macros y, con emisor sustituido por impresión, genera op9 y op8 correctos; local_stop se cargó/inspeccionó, no se ejecutó contra placa. Evidencia tests/results/local-switch-software-20261112.json; Local ELF SHA-256 **6d24ed0e2d01d9f1837f093f8b5cbc9dc0a7f1e93e873c8143a75d1d52bf1d01**.

**Documentación y próximo paso:** docs/firmware/control-switch.md reúne bornes/jumpers, estados, carga del perfil, F8 para dejar aplicación corriendo, ciclo breve de switch y lectura con luz apagada. Guía P3, OpenOCD y CONTINUAR enlazan modos. Ensayo físico Local_Debug, diagnósticos de fade del equipo real, temperaturas y calibración instrumental siguen pendientes. No se publica ni comitea por inferencia; cambios locales preparados para revisión, sin prometer HIL ni gateway completo.

**Revisión final de 097:** guarda de reintento limitada a START_OFF, sin bloquear ACTIVE al superar 2^31 ms. Caso añadido, 46 comprobaciones locales aprobadas; se recompilaron P3 y Local con ARM/CubeIDE, cero errores/advertencias, y se actualizaron hashes/evidencia. Sin nueva intervención física.

## 098 — 2026-11-12 — Primer intento local: OFF inicial observado, switch sin respuesta

**Reporte físico:** usuario informa que al iniciar se apaga el LED, pero no responde a la entrada. No aportó local_status, registros GPIO, estado de CPU ni comparaciones de ELF en este mensaje. Evidencia tests/results/local-switch-01-no-response-20261112.json. Se registra fallo del control local observado, no éxito por las pruebas PC.

**Revisión actual:** secuencia START_OFF→PROFILE→WAIT_RELEASE→ACTIVE; puede detener habilitación por perfil/estado del driver, espera de apertura inicial, stop o falta de cambio GPIO. SysTick muestrea PA0 cada5 ms solo con CPU corriendo, y configuración usa resistencia externa existente seleccionada por JP1 1–2. No se elige causa ni se pide regrabar por inferencia.

**Diagnóstico indicado:** switch abierto, dejar CPU correr unos2 s y pausar; leer local_status y p3_status. Con CPU pausada, leer GPIOA.IDR bit0 en abierto y cerrado (esperado1→0), volver a abierto. Esto permite comparar entrada física sin activar salida mientras se cambia el contacto; las variables de antirrebote no cambian durante pausa. Conservar estado y no modificar banderas para forzar ON. Según phase/result se distinguirá validación de perfil de problema de cableado/entrada. Datos pendientes.

## 099 — 2026-11-12 — Perfil bloqueado por fallo de lámpara; interpretar contacto activo bajo

**Datos recibidos:** local phase=0, raw_closed=stable_closed=candidate_closed=0, released=1, samples=494, updates=2, polls=0, faults=2, last_result=6. Historial muestra dos OFF correctos (nivel0/status2) seguidos por fallo de perfil y recuperación. g_p3_driver: MIN149/MAX254, FADE89, STATUS2, ACTUAL0. Mailbox BUSY/result6, last_tx400=0x0190, last_rx2, frames=answers=6, 330 ms, errores RX/DMA0, run_id4. Valores íntegros en tests/results/local-switch-02-profile-lamp-fault-20261112.json; no se inventan lecturas GPIO ni transiciones cerradas.

**Causa software comprobada:** guardia gear_status & 3 rechaza bit1 de fallo de lámpara durante PROFILE; no se llega a ACTIVE. Hay respuesta DALI válida y OFF con nivel0, no silencio de transporte en esta operación. failed() reemplaza diagnóstico local por sentinelas256, mientras g_p3_driver conserva status2. No se modifica la guarda ni se fuerza ON ante un aviso cuya causa física sigue sin aclarar.

**Corrección de interpretación:** comentario inicial del asistente atribuyó PA0 bajo a raw_closed=0; se corrigió explícitamente al revisar inversión activa baja. Cero en raw_closed/stable_closed significa contacto abierto. released=1 confirma una apertura filtrada. stable_closed arranca deliberadamente en1 hasta validación del antirrebote. Reporte «al aire» aún no distingue contacto retirado con JP1 colocado de entrada sin pull-up, ni qué variable se observó. Por estos datos no se acredita entrada errática ni avería de PA0.

**Siguiente contraste:** preguntar configuración actual de JP1 y LED; comparar GPIOA.IDR bit0 abierto/cerrado con CPU pausada (1/0) y CRL nibble0=4, sin esperar actualizaciones de RAM durante pausa. Sin selección de pull-up, entrada flotante no tiene valor definido. Revisar aviso de lámpara por separado. Byte fade89=0x59, código5 de tiempo nominal2,828 s según Beckhoff: compatible con transición pendiente en pulsos previos de2 s, no prueba concluyente de aquella discrepancia. Fuentes: https://infosys.beckhoff.com/content/1033/tcplclib_tc2_dali/142757387.html y https://download.beckhoff.com/download/Document/automation/twincat2/TwinCAT_2_PLC_Lib_TcDALI_EN.pdf.

**Actualizado:** guía de switch y continuidad con resultado físico fallido y distinción GPIO/contacto. Sin cambio de firmware, compilación innecesaria para este registro; evidencia JSON y diff revisados. Sin programación de placa, commit ni push.

## 100 — 2026-11-12 — PA0 responde abierto/cerrado/abierto

**Medición aportada:** tres lecturas de GPIOA.IDR bit0 mediante p ((*(unsigned int *)0x40010808) & 1) producen 1 → 0 → 1. Usuario confirma «Ahora sí» tras la comparación solicitada. Evidencia tests/results/local-switch-03-gpio-open-closed-open-20261112.json.

**Resultado:** se comprueba cambio físico de entrada coherente con abierto/cerrado/abierto; representación activa baja raw_closed sería 0/1/0 al muestrear. No se recibió todavía actuación de LED por switch ni un nuevo local_status. El último perfil informado sigue siendo el de 099 con STATUS=2 y bloqueo por fallo de lámpara; no se presume que el aviso se haya limpiado por cambiar el contacto.

**Continuación:** confirmar LED conectado y leer nuevo local_status tras reanudar brevemente con switch abierto. Separar validación de entrada de habilitación/actuación DALI. Sin cambio de firmware, programación, commit ni push. JSON y diff revisados; no hacen falta nuevas pruebas de compilación para este registro.

## 101 — 2026-11-12 — Perfil reintentado con LED conectado; corrección del bloqueo por diagnóstico de lámpara

**Datos físicos recibidos:** local phase=1, raw_closed=stable_closed=0, released=1, samples=1586, sent=actual=0, output_matches=1, gear_status=2, last_result=1, updates=6, polls=0, faults=5. Historial alterna OFF OK/status2 y perfil VERIFY_FAILED. Última observación OFF en7640 ms. g_p3_driver STATUS256 durante consulta PROFILE en curso no es una respuesta medida ni acredita silencio. Usuario confirma LED conectado a driver y montado con pasta térmica. Captura íntegra en tests/results/local-switch-04-profile-retries-led-connected-20261112.json. No se recibió actuación por switch.

**Decisión e implementación:** tras confirmar entrada física operativa (100) y LED conectado, se revisa la política original &3 de 097/099. p3_local.c ahora inhibe por bit0 de fallo de equipo; bit1 de fallo de lámpara se conserva visible en gear_status/history y permite un pedido deliberado ON tras apertura inicial. No se declara falso el aviso, lámpara reparada ni luz confirmada por P3_OK. requested/sent/actual/output_matches conservan diferencias y, con actual0 ante pedido ON, output_matches sigue0. No se reenvía ON continuamente ni se fuerza RAM por GDB. Transporte, validación de límites, apertura inicial, techo200, OFF y recuperación siguen vigentes. No se escriben fade/NVM/direcciones ni se cambia prueba manual de dimming exacto. Esta política de diagnóstico del banco sustituye la inhibición por bit1 de las entradas históricas anteriores.

**Regresiones:** 61 checks de aplicación local, incluidos aviso2 al arrancar cerrado, espera de apertura, ON explícito, aviso persistente sin bucle de recuperación, conservación en historial, limpieza observada del aviso, OFF, lectura cero sin falso ON y bloqueo por bit0 en perfil/envío/polling. También4337 checks portables de protocolo/commission y57998 del ISR real con registros dobles aprobados. Compilación CubeIDE Local_Debug cero errores/advertencias; text5912/data444/bss2316, con reserva de stack, no pico medido. Reporte tests/results/local-switch-lamp-diagnostic-fix-20261112.json y SHA del ELF: 4a4e55124959f3faf203ab6e278ba8f93f515ad38b7963a587392edd91cfa64d. Hashes nativos contrastados con fuentes finales; diff revisado.

**Entrega y límites:** guía y CONTINUAR actualizados. ELF Local_Debug/smarthouse_bridge_local.elf listo para cargar por perfil GDB Hardware Debugging smarthouse_bridge Local OpenOCD y servidor externo habitual. No se conectó/programó placa ni inició OpenOCD. Siguiente ensayo: carga/verificación matched, switch abierto/F8, cierre y apertura breves, observar LED y copiar local_status con luz apagada. Causa del aviso de lámpara sigue pendiente; éxito físico de corrección no acreditado. Sin commit/push.

## 102 — 2026-11-12 — Cambio J2 preparado, sospecha de daño retirada y ON/OFF por switch informado

**Secuencia del usuario:** pidió reconfigurar a J2 por sospecha de daño al juntar cocodrilos; luego corrigió expresamente «no quemamos nada». Posteriormente informa «Anduvo perfecto el switch, prende y apaga» y autoriza documentación, commit, push e integración en main. No registrar J1/PA0 como averiados. Resultado visual guardado en tests/results/local-switch-05-visual-pass-20261112.json. Conector de esa prueba pendiente de confirmación J1/PA0 frente a J2/PA1; no asignar una validación física a una imagen por inferencia.

**Preparación realizada:** p3_target configura PA1 como entrada flotante externa y muestrea IDR bit1 para el switch en J2. Netlist contrastada: J2.1 GND, J2.2 IN_RAW2→R6→PA1/U1.26, JP3 1–2 selecciona R4=10 kΩ, JP4/C2 abierto para debounce software. Se conservan corrección de diagnóstico de lámpara, límites y transporte. No se carga en la placa ni se modifica KiCad. Guía de switch y README preparados para J2; confirmar si conservar o revertir esta migración antes de publicar la configuración final.

**Verificación de entrega hasta aquí:** 4337 checks protocolo,57998 ISR y61 de aplicación local aprobados;18 pruebas raíz y205 KNX aprobadas;55 componentes/135 pads/cuatro hojas comprobados. CubeIDE Local_Debug y P3_Debug compilan sin errores/advertencias. JSON de evidencia parseados y diff revisado. Debug/Release/P3_Debug preservados estructuralmente en .cproject. Preferencias personales de IDE permanecen fuera del alcance de publicación.

**Git:** main local coincide con origin/main tras fetch. La autorización incluye publicar directamente en main; no hace falta crear rama ni merge artificial. Commit/push todavía pendientes de cerrar la selección del conector probado, con pregunta enviada al usuario. No se descartan cambios locales ni se ejecuta reset/clean.

## 103 — 2026-11-13 — Cierre del ensayo del12/11: J1 confirmado, ON/OFF funcional y entrega a main

**Confirmación del usuario:** «A J1, estaba perfecta la entrada, simplemente se había quedado el programa en un estado raro». Se atribuye el ON/OFF visual exitoso a J1/PA0 y se retira migración provisional a J2 de firmware y guía antes de publicar. No hay daño acreditado ni causa exacta del estado extraño comprobada. Registro tests/results/local-switch-05-visual-pass-20261112.json actualizado con conector real, sin inventar mailbox posterior o hash de imagen cargada.

**Configuración final:** switch seco entre J1.1 GND y J1.2; JP1 1–2/R1=10 kΩ existente, JP2 abierto, PA0 flotante con pull-up externo, activo bajo. Sin ADC/potenciómetro. Se conserva política de diagnóstico de101 y el control mantenido con apertura inicial. README, guía, CONTINUAR y nuevo docs/reports/cierre-sesion-20261112.md reflejan estado final y límites. Entradas anteriores conservan su contexto histórico.

**Entrega autorizada:** usuario solicita documentación, commit, push e integración en main. Ya se está en main, sin rama intermedia, por lo que corresponde commit directo y push normal tras verificar remoto. Preferencias personales IDE quedan locales; no se publican binarios ni perfiles con rutas de esta PC. Evidencia final de software/builds en tests/results/entrega-control-local-20261113.json. Resultado de Git se verificará por hashes local/remoto; no se declara publicado antes de comprobarlo.

**Comprobación final de103:** fuentes J1/PA0 restauradas, regresión nativa final4337/57998/61 aprobada; Local_Debug y P3_Debug recompilados con cero errores/advertencias. Verificación general18 Python,205 KNX y archivos hardware ya aprobada en la preparación. Reporte final incorpora hashes de ambos ELF, sin publicarlos como binarios ni atribuir esos hashes al target físico del usuario. Git remoto revisado: main sin divergencia antes de integrar.

## 104 — 2026-11-16 — Primer escaneo con dos drivers conectados

El usuario ejecutó `p3_scan` con ambos equipos en el bus. El resultado fue DONE/OK en 3520 ms, 64 consultas, una respuesta, máscaras `present_lo=1` y `present_hi=0`, y cero errores RX/DMA. Solo se detectó la dirección 0. Esto no determina si B carece de dirección, comparte la 0 o no responde. `last_rx=256` indica silencio en la última consulta del recorrido y no invalida la respuesta anterior. Se conserva el [mailbox completo](../tests/results/p3-two-drivers-scan-01-20261116.json).

Siguiente paso del banco: con el montaje desenergizado, aislar A del par DALI y escanear B solo. Decidir si requiere asignación después de ese resultado. El escaneo informado no modificó direcciones.

## 105 — 2026-11-16 — Escaneo previo a la asignación del driver elegido como B

El usuario perdió la referencia física de cuál driver se había configurado y decidió elegir uno como B. La captura enviada tras ese paso informa DONE/OK, 64 consultas, una respuesta en la dirección 0 y cero errores RX/DMA. La máscara coincide con la captura conjunta anterior. El aislamiento físico debe comprobarse antes de escribir la dirección. Se guarda el [mailbox](../tests/results/p3-driver-b-scan-before-assign-20261116.json).

Siguiente paso: con B como único driver conectado al par DALI, ejecutar p3_assign1 y guardar p3_status. Verificar la dirección 1 nuevamente tras un corte de alimentación antes de reunir los dos equipos.

## 106 — 2026-11-16 — Asignación del driver B a la dirección 1

El usuario ejecutó p3_assign1 para el equipo elegido como B. Terminó DONE/OK en 20,150 s con old_short=0, new_short=1, verified=10, 200 tramas, 28 respuestas y cero errores RX/DMA. present_lo=1 corresponde al escaneo previo a la asignación. Se conserva el [mailbox completo](../tests/results/p3-driver-b-assign1-20261116.json).

Falta verificar persistencia con p3_verify1 después de apagar y volver a alimentar B, todavía como único driver en el bus. Luego corresponde escanear A por separado antes de comprobar la coexistencia de 0 y 1.

## 107 — 2026-11-16 — Verificación del driver B en la dirección 1

El usuario aportó p3_verify1 con DONE/OK, 10 tramas y 10 respuestas, verified=10, 9550 ms y cero errores RX/DMA. Las máscaras quedan en cero porque la operación consulta una sola dirección y no escanea el bus. La salida se recibió tras indicar un corte de alimentación, cuya ejecución no consta explícitamente en el mensaje. Se guarda el [mailbox completo](../tests/results/p3-driver-b-verify1-20261116.json).

Siguiente paso: separar B, escanear A solo y dejarlo verificado en 0 antes de comprobar ambas direcciones en el bus compartido.

## 108 — 2026-11-16 — Escaneo de A en la dirección 0

El usuario envió el escaneo correspondiente al paso de A por separado. Terminó DONE/OK en 3520 ms, con 64 consultas, una respuesta en 0 y cero errores RX/DMA. GDB rechazó p3_verify por ambigüedad entre p3_verify0 y p3_verify1. No se ejecutó la verificación y el mailbox sigue mostrando el escaneo. Se guarda el [mailbox completo](../tests/results/p3-driver-a-scan-20261116.json).

Siguiente paso: ejecutar p3_verify0 con A solo, sin reasignar. Si responde diez veces, reunir A y B con el banco desenergizado y escanear el bus compartido. Esperar present_lo=3 y present_hi=0.

## 109 — 2026-11-16 — Verificación del driver A en la dirección 0

El usuario ejecutó p3_verify0 durante la prueba individual de A. Terminó DONE/OK con 10 consultas, 10 respuestas, verified=10, 9550 ms y cero errores RX/DMA. Las máscaras de presencia quedan en cero porque la verificación consulta una sola dirección. Se conserva el [mailbox completo](../tests/results/p3-driver-a-verify0-20261116.json).

A respondió en 0 y B en 1 en sus respectivas pruebas individuales. El próximo ensayo es volver a conectar ambos con el banco desenergizado y ejecutar p3_scan. Se espera present_lo=3 y present_hi=0. La coexistencia se comprobará con p3_verify0 y p3_verify1 en el bus compartido.

## 110 — 2026-11-16 — Direcciones 0 y 1 detectadas en el bus compartido

El escaneo conjunto terminó DONE/OK en 3520 ms. La máscara present_lo=3 y present_hi=0 identifica las direcciones 0 y 1. Hubo dos respuestas en 64 consultas y cero errores RX/DMA. Se alcanzó el hook de finalización y el mensaje de breakpoint de GDB no afectó el resultado. verified=0 es esperable en el escaneo. Se guarda el [mailbox completo](../tests/results/p3-two-drivers-scan-02-20261116.json).

Con ambos drivers conectados, ejecutar p3_verify0 y p3_verify1 y registrar el estado después de cada operación. Queda pendiente comprobar actuación independiente de cada lámpara.

## 111 — 2026-11-16 — Direcciones 0 y 1 verificadas con ambos drivers conectados

El usuario ejecutó p3_verify0 y p3_verify1 con los dos drivers en el bus compartido. Ambas operaciones terminaron DONE/OK con 10 consultas, 10 respuestas, verified=10, 9550 ms y cero errores RX/DMA. last_tx fue 401 (0x0191) para 0 y 913 (0x0391) para 1. Las máscaras quedan en cero en las verificaciones por dirección. Se guardan los [dos mailboxes](../tests/results/p3-two-drivers-verify-20261116.json).

Queda verificada la comunicación individual en el bus compartido. El próximo ensayo es p3_on0 con ambos conectados y observación simultánea de ambas lámparas. La prueba inversa requiere una orden de iluminación dirigida a 1.

## 112 — 2026-11-16 — Pulso dirigido a A con ambos drivers conectados

El usuario ejecutó p3_on0. El LED A encendió y apagó, mientras B quedó encendido. El ensayo acredita actuación selectiva hacia 0 en este ciclo. El mailbox indica FAILED/VERIFY_FAILED, 9 tramas, 6 respuestas, 2495 ms y cero errores RX/DMA. La comparación exacta volvió a dar 160 esperado y 159 observado. El OFF final de A registró nivel 0. Se guardaron [ambas capturas y la observación](../tests/results/p3-two-drivers-pulse-a-20261116.json).

Queda pendiente el pulso inverso hacia la dirección 1, comprobando que A conserve su estado. La diferencia exacta de nivel se mantiene registrada aparte de la prueba funcional de encendido y apagado.

## 113 — 2026-11-16 — Comandos de iluminación para el driver B

Se agregaron p3_off1, p3_on1 y p3_level1 N para B en la dirección 1. p3_off1 envía OFF y consulta el nivel. p3_on1 usa el código 160 durante dos segundos y termina con OFF. p3_level1 admite códigos enteros de 1 a 200. Presencia, límites, nivel directo, lectura y apagado apuntan a 1. Se conserva la comprobación exacta del nivel y el formato anterior del mailbox. Los opcodes de A siguen siendo 6 y 7. B usa 12 y 13.

Validación en PC: 4423 comprobaciones nativas de protocolo y control, 57998 de captura y 61 de control local. La regresión con dos equipos verifica las tramas de B y que A conserve su nivel, también con fallos de transporte inyectados. Se verificaron en GDB las solicitudes de A y B y el rechazo de niveles inválidos, con el envío sustituido por impresión. CubeIDE P3_Debug compiló sin errores ni advertencias. SHA-256 del ELF generado: 55beab6a0b8dbc72f134e3b6879c76f208f96542ee49a9af075158e50895c221.

Falta cargar el ELF y observar la maniobra física con ambos drivers conectados. Empezar con A apagado, ejecutar p3_off1, comprobar off_level=0 y luego ejecutar p3_on1. Guardar p3_status, p3_light_status y la observación de ambos LED. La [guía del ensayo](../docs/firmware/ensayo-led-p3.md#pulso-dirigido-a-b-con-ambos-drivers-en-el-bus) incluye la secuencia. Los switches y el potenciómetro quedan para la próxima etapa.

## 114 — 2026-11-16 — Control de B informado como funcional y límite de nivel del banco

El usuario informó que los comandos de B funcionan y observó que ambos LED se ven más brillantes al energizar que con p3_level al código 200. El reporte es visual. No se recibieron mailboxes del pulso de B ni una lectura del nivel de arranque.

P3_LIGHT_MAX=200 es el tope de la aplicación de banco. El rango DALI normal llega a 254 y el máximo configurado por cada driver se consulta como MAX LEVEL. El nivel al energizar puede depender de POWER ON LEVEL. El valor exacto al arranque y la curva aplicada por cada equipo no se comprobaron en esta prueba. Se conserva el tope actual. Para la etapa de potenciómetro queda pendiente definir el techo útil y el mapeo a niveles DALI.

## 115 — 2026-11-16 — Nivel 254 observado en A y comandos de pulso al máximo

El usuario ejecutó p3_diagnose0. El estado del driver informó version=1, minimum=149, maximum=254, fade_time_rate=89, gear_status=4 y actual_level=254. Esto confirma que en esa lectura A estaba al máximo configurado. El usuario pidió poder aplicar ese máximo por comando.

Se agregaron p3_max0 y p3_max1. Cada uno consulta los límites y comprueba OFF antes de emitir RECALL MAX LEVEL (0x05) dirigido a su equipo. El comando de máximo aplica el nivel sin la rampa de DAPC. A los dos segundos se compara el nivel informado con el máximo consultado y se intenta OFF al mismo driver. Se conserva el límite 200 de p3_level y el formato del mailbox. Referencia: https://resources.tridonic.com/PDB/Ressource/Web_TR/brochures/es/DALI-manual.pdf.

Validación en PC: 4434 comprobaciones nativas, 57998 de captura y 61 de control local. Se verificaron 254 y un máximo configurado menor, direccionamiento, rechazo de límites inválidos y apagado ante error. GDB emitió las solicitudes esperadas para 0 y 1 con el envío sustituido por impresión. CubeIDE P3_Debug compiló con cero errores y advertencias. SHA-256 del ELF: 6ecc6de87822a725211a65952cece21b4410439c1a076a84af14bbb865ca30ef. Falta cargar esta compilación y comprobar el pulso en placa.

## 116 — 2026-11-16 — Control local de A y B desde J1 y J2

Local_Debug asigna J1/PA0 a A (0) y J2/PA1 a B (1). Con contacto seco en cada bornera, JP1 y JP3 en 1–2 seleccionan los pull-up de 10 kΩ de la placa. JP2 y JP4 quedan abiertos. Ambas entradas se muestrean cada 5 ms, con antirrebote de 30 ms y apertura inicial por canal. Cada cierre pide ON sostenido al código 160, limitado por el perfil de su driver y el tope de banco. Abrir pide OFF a ese driver. El transporte atiende ambos canales por turno. La recuperación, las consultas y el historial son por dirección. local_status muestra ambos canales y local_stop intenta OFF de ambos antes de detenerse. El potenciómetro queda para una etapa posterior.

Validación de software: 4434 comprobaciones nativas de protocolo/control, 57998 del ISR con registros dobles y 78 de la aplicación local. Las pruebas con dos switches cubren cierre inicial, actuación individual y simultánea, continuidad de A durante la falta de respuesta de B, recuperación de B y OFF de ambos. CubeIDE compiló Local_Debug y P3_Debug con cero errores y advertencias. GDB reconoce el símbolo de dos canales y las macros sin conectar hardware. SHA-256 del ELF Local_Debug: b1d45bae2502220ca94eaf172a45af966bdfc79eea3b452b9d422cbf7bda4dae.

Próximo paso: cargar Local_Debug/smarthouse_bridge_local.elf mediante el perfil Local OpenOCD y realizar la secuencia física de la [guía de los dos switches](../docs/firmware/control-switch.md). Se verifica en placa que cada switch afecte a un solo LED y que ambos puedan permanecer encendidos a la vez.

## 117 — 2026-11-17 — Funcionamiento de los dos switches confirmado por el usuario

El usuario informó que el control local con los dos switches funcionó correctamente. La confirmación es funcional y no incluye capturas de local_status, mediciones ni un detalle de cada transición.

Sin equipo disponible, se propone preparar la regulación con el potenciómetro en simulación. En el banco, J1 y J2 ya se usan como switches. El canal libre J3/PA4 es el candidato para el ADC del banco. La arquitectura V1 documenta otra asignación de entradas. El comportamiento propuesto es un ajuste común de brillo para los canales encendidos, con encendido y apagado por los switches. Se propone probar la normalización, las tres bandas, el filtrado de ruido y las actualizaciones por dirección con lecturas ADC simuladas. Calibrar los extremos con la placa cuando esté disponible.

## 118 — 2026-11-19 — Integración y publicación del control de ambos drivers

El usuario solicita commit y push a main antes de continuar con el potenciómetro. La entrega reúne las capturas104–112, comandos de B, pulsos al MAX LEVEL de cada driver y control local de J1/PA0 hacia A=0 y J2/PA1 hacia B=1. Se incluye la confirmación funcional de ambos switches del17/11 y el estado propuesto para la siguiente etapa. La regulación por potenciómetro permanece propuesta.

Se incorporaron por avance directo los commits remotos98fab79 (informe LaTeX) y6e624c5 (máscara TIM2 de 32 bits y regresión Linux). Los cambios locales se recuperaron desde un respaldo temporal y se comprobaron los archivos de preferencias personales. README conserva la sección del informe. La corrección de TIM2 se mantiene en la fuente integrada.

Verificación de las fuentes finales:4434 comprobaciones de protocolo/control,58000 de ISR/captura y78 de control local aprobadas. También18 pruebas Python generales,205 KNX y comprobación de55 componentes/135 pads/cuatro hojas de hardware. CubeIDE Local_Debug y P3_Debug compilados con cero errores/advertencias. JSON de evidencia y diff revisados. Estos builds verifican la integración de software. Las pruebas físicas corresponden a las capturas y confirmaciones del usuario de las entradas previas.

SHA-256 de los ELF generados en esta revisión: Local_Debug=602700041f2657c7baeaa858c46ec2948e22b4549beef7070fd40a5bc3ba181c; P3_Debug=c0c131d9e252744e6bd545bc740a2554d70f9ccd9d9bc6aab2bd4bbaeba9e663.

La publicación autorizada se realiza con un commit directo en main sobre6e624c5 y un push normal. Los identificadores definitivos se consultan en el historial Git. Las preferencias personales del IDE y los productos generados se conservan locales.

## 119 — 2026-11-19 — Regulación progresiva de J3 con ADC simulado

El usuario solicita preparar el potenciómetro compartido y las pruebas simuladas. Durante el desarrollo eligió dimming progresivo. p3_pot.c implementa media móvil de cuatro conversiones válidas, calibración con saturación/sentido invertido, posición normalizada0..4095 e histéresis de16 posiciones. El movimiento se compara con la última posición seleccionada para acumular desplazamientos lentos. Los dos extremos pueden alcanzarse dentro del margen. Cada driver interpola entre su MIN LEVEL y MAX LEVEL. Los valores intermedios regulan progresivamente todo ese intervalo.

Local_Debug aplica la posición a ambos canales conservando el ON/OFF de J1/PA0 para A=0 y J2/PA1 para B=1. Un equipo apagado conserva la consigna para su próximo encendido. El transporte aplica el límite de frecuencia existente y evita DAPC duplicadas cuando el objetivo no cambia. La función de salida local admite0..254. Los comandos manuales de nivel P3 conservan su tope200. Sin ADC válido inicial se conserva el código160 del control anterior. Una muestra inválida reinicia el filtro y los canales retienen el último nivel seleccionado.

La fuente integrada en este incremento es simulada y está desactivada al arrancar. local_pot_adc permite elegir un entero0..4095 y procesarlo al reanudar la CPU. local_pot_status expone estado/contadores. La simulación toma como máximo una muestra actual por llamada, con intervalo mínimo20 ms, sin inventar lecturas tras una demora. La entrada futura de ADC real corresponde a J3/PA4/ADC1_IN4. Se contrastó la netlist: JP5 en2–3 selecciona R8=1 kΩ y JP6 controla C3. Referencia nominal0..2048 para reóstato1 kΩ y pull-up1 kΩ, pendiente de medir extremos. El porcentaje representa el intervalo ADC calibrado y el mapeo opera sobre códigos DALI. La respuesta óptica y la relación resistencia-tensión requieren caracterización de placa.

Verificación:4435 checks nativos de protocolo/control,58000 del ISR con registros dobles,100 de control local y8480 de procesamiento ADC aprobados. Se cubren ruido, saturación, calibración inválida, sentido invertido, códigos DALI1..254, extremos, temporización/wrap, actualización de un equipo o ambos y retención con switches abiertos. También18 pruebas Python raíz y comprobación de archivos hardware aprobadas. CubeIDE Local_Debug y P3_Debug compilaron con cero errores/advertencias. El constructor portable Local también compiló. GDB cargó las macros/tipo y rechazó argumentos inválidos sin conectar hardware. Captura de resultados y hashes en [reporte de simulación](../tests/results/p3-pot-adc-simulado-20261119.json).

La [guía de control local](../docs/firmware/control-switch.md) describe reproducción y calibración nominal. Quedan pendientes el adaptador de lectura física de PA4, extremos medidos y validación de regulación/temperatura en placa. La política progresiva se implementa en el banco local por la preferencia actual del usuario. La arquitectura V1 conserva como antecedente su diseño por bandas. Cambios de este incremento locales, sin commit/push.

## 120 — 2026-11-19 — ADC físico de J3 listo para el primer ensayo

Tras confirmar el cableado del reóstato, el usuario pregunta si puede cargarlo. Se completa la parte que faltaba: Local_Debug arranca con adquisición real de PA4/ADC1_IN4. p3_adc.c configura ADC1 a4 MHz desde PCLK2=8 MHz, adquisición239,5 ciclos, reset/calibración y conversión única por software. SysTick atiende la máquina de estados sin bucles de espera; TIM2/RX conserva mayor prioridad y TIM1/DMA genera DALI. Se inicia una conversión cada20 ms como mínimo y solo se entrega una muestra al detectar EOC. Las esperas de calibración/conversión están acotadas; un timeout reinicia el filtro y reintenta al segundo, conservando los niveles previos de los canales.

La fuente simulada sigue disponible con local_pot_adc. local_pot_real vuelve a PA4. Al cambiar de fuente se requieren cuatro muestras nuevas sin mezclar las anteriores. local_pot_status muestra también g_p3_adc con conversiones, fase y timeouts. El ADC queda habilitado solo desde la aplicación local; el modo manual P3_Debug no lo inicializa. No se cambia el contrato de mailbox ni la asignación J1→A0/J2→B1.

Conexión documentada: cursor central unido a un extremo, nodo unido a J3.2 y extremo restante a J3.1. Tomar el cable desde el extremo puenteado equivale a tomarlo del cursor. JP5 en2–3, JP6 abierto. Calibración0..2048 nominal, pendiente de medir. La guía describe carga CubeIDE/OpenOCD, ensayo individual/compartido y captura de extremos ADC.

Verificación:4435 checks de protocolo/control,58000 del ISR de captura,100 locales,8480 del procesamiento progresivo y41 nuevos del adaptador ADC con dobles CMSIS aprobados. Estos últimos cubren configuración preservando PA0/PA1, estabilización/calibración, EOC fresco, cadencia, calentamiento del filtro, cambios real/simulado, timeout/reintento y wrap de reloj. También18 pruebas Python generales y comprobación de55 componentes/135 pads/cuatro hojas aprobadas. Local_Debug y P3_Debug compilaron en CubeIDE con cero errores/advertencias. Evidencia y hashes en [reporte ADC físico](../tests/results/p3-pot-adc-fisico-software-20261119.json).

Estado: preparado para cargar Local_Debug y ejecutar el primer ensayo físico. No se abrió OpenOCD ni se programó la placa durante esta revisión. La adquisición, calibración y actuación real con el pote siguen pendientes de las observaciones del usuario. Cambios locales, sin commit/push de este incremento.

Detalle de validación120: al garantizar estabilización con dos fronteras de tick, un estímulo anterior quedó a19 ms del inicio previo e hizo fallar la aserción de extremo. Se corrigió el estímulo a20 ms; la regresión final pasó41 checks ADC. No fue una medición ni un fallo físico. El constructor portable también compiló y GDB cargó las macros nuevas, inspeccionó P3Adc y rechazó una entrada simulada inválida sin conectar target.

## 121 — 2026-11-19 — Confirmación física de switches y regulación con J3

El usuario confirma: «Funciono todo perfecto, tal vez habría que calibrar mejor el pote para abarcar más rango pero igual andaba lujo». Se registra como confirmación funcional en placa del control local con ambos switches y regulación progresiva mediante el potenciómetro físico de J3, en continuidad con Local_Debug de la entrada120. El aviso anterior de switches sin respuesta fue retirado por el usuario antes de investigar; no se registra como fallo reproducido ni se hicieron cambios de firmware por ese aviso.

La apreciación sobre el recorrido queda pendiente de caracterizar. No se recibieron local_pot_status/local_status, extremos ADC, niveles DALI ni temperaturas de esta ejecución. No se atribuye una causa ni se modifica la calibración nominal0..2048 sin mediciones. Próximo paso: capturar raw/filtered en ambos extremos, con CPU corriendo antes de cada lectura y los switches abiertos/LED apagados antes de pausar. Ajustar adc_min/adc_max al intervalo medido y volver a comprobar respuesta a lo largo del giro; revisar también la curva si persiste concentración del cambio en una parte del recorrido.

Se actualizan CONTINUAR.md, README y la guía local con esta confirmación. [Registro funcional](../tests/results/local-pot-confirmacion-20261119.json). Cambios de esta entrada exclusivamente documentales, revisados como texto/JSON; sin nueva compilación, programación de placa, commit ni push. Los resultados software120 y su alcance histórico se conservan.

## 122 — 2026-11-19 — Extremos físicos ADC de J3 y ajuste propuesto

Se reciben dos capturas GDB con fuente física, ready=1 y cuatro muestras válidas. Extremo bajo: raw=27, filtered=28, ventana27/28/28/29, percent=1. Extremo alto: raw=2002, filtered=2003, ventana2003/2002/2005/2002, percent=98. La calibración cargada sigue siendo0..2048. Conversiones1673→3293, timeouts=0, rejected_samples=0 y restarts=1 en ambas capturas. [Datos recibidos](../tests/results/local-pot-extremos-20261119.json).

Se propone ensayar adc_min=30 y adc_max=2000 para dejar un margen interior pequeño respecto del ruido observado y alcanzar ambos extremos del mapeo. Ajuste temporal por GDB, pendiente de aplicar y confirmar; no se cambian los valores de arranque del firmware. La corrección de extremos es pequeña frente al recorrido nominal. Si persiste concentración del cambio en parte del giro, medir también el centro y revisar la curva por separado.

El log incluye SIGINT en p3_local_service y dos paradas en0x00000000 sin información adicional. Se conservan sin atribuirles una causa ni declarar un fallo de ADC. El usuario luego indica «Se cortó»; no especifica si se refiere a conexión o respuesta. Los contadores anteriores no permiten diagnosticar esas paradas.

Actualización documental y JSON comprobados; sin nuevos tests de firmware, programación ni publicación. Próximo paso: con sesión conectada, ambos switches abiertos y CPU pausada, ajustar extremos por GDB, reanudar y repetir las lecturas.

## 123 — 2026-11-19 — Calibración30..2000 incorporada y rampa de encendido documentada

El usuario confirma que el ajuste temporal funcionó y solicita incorporarlo al firmware. p3_pot.h define P3_POT_DEFAULT_MIN=30 y P3_POT_DEFAULT_MAX=2000, usados por run_local al arrancar. Se reemplaza el intervalo nominal0..2048. Las lecturas físicas anteriores fueron filtered28 y2003; el margen interior del ajuste fue ensayado por el usuario. La calibración queda incluida en la imagen y se conserva al reiniciar después de cargarla; no se escribe memoria persistente del driver.

Se agregan ocho checks de regresión con las ventanas físicas27/28/28/29 y2003/2002/2005/2002: saturación a0/100 %, MIN/MAX propios de A/B y centro ADC1015 con niveles202/165 para los rangos de la simulación. La prueba del adaptador ADC usa también los defaults actuales. Pasaron4435 checks de protocolo/control,58000 de captura,100 locales,8488 de procesamiento del pote y41 del adaptador ADC. CubeIDE Local_Debug y P3_Debug recompilados, cero errores/advertencias de compilación. [Reporte y hashes](../tests/results/local-pot-calibracion-firmware-20261119.json).

El usuario informa que, al mover el pote al máximo mientras las luces están apagadas y volver a encender, observa subida progresiva de brillo. Se revisan p3_local.c/p3_set_output: el objetivo se retiene estando OFF y se envía por DAPC al cerrar el switch; no hay una rampa incremental de encendido programada por la aplicación. DAPC respeta FADE TIME del driver, por lo que la observación es compatible con ese ajuste. A había informado fade_time_rate89/0x59, código de tiempo5, nominal2,828 s. No se mide ahora duración ni se asume idéntica configuración en B.

Se documenta utilidad como transición visual suave y opciones: reducir fade del equipo, que también afecta a las transiciones DAPC del pote, o usar RECALL MAX LEVEL sin fade para el caso específico de máximo, como los pulsos manuales existentes. Referencias primarias Beckhoff/Renesas enlazadas en la guía. La revisión incorpora únicamente calibración; política de encendido y configuración fade conservadas, sin nuevos comandos de escritura DALI.

CONTINUAR.md, README y guía actualizados. La confirmación física corresponde al ajuste temporal del usuario; la imagen nueva fue compilada por el agente, sin abrir OpenOCD ni grabarla. Pendiente cargar Local_Debug y comprobar que arranque directamente con30..2000. Sin commit/push en esta etapa; preferencias personales del IDE conservadas.

## 124 — 2026-11-19 — Preparación de fade corto0,707 s para ambos drivers

El usuario prefiere un fade corto. Se elige como punto de partida el código DALI1, nominal0,707 s. Durante la preparación pregunta por el valor actual: último dato recibido de A=fade_time_rate89/0x59, tiempo código5/2,828 s; B no tiene lectura registrada. No se atribuye a B el mismo ajuste ni se afirma un cambio físico todavía.

p3_set_fade_time implementa lectura previa0xA5, omisión de escritura si ya coincide, carga DTR0=1 por0xA301, consulta dirigida0x98 para verificar DTR0, dos STORE DTR AS FADE TIME0x2E dirigidos y consecutivos dentro de100 ms, y readback0xA5. Se compara el byte completo para confirmar FADE TIME y conservación de FADE RATE. DTR0 es una carga volátil compartida en el bus; STORE y consultas son dirigidos. Sigue siendo un banco con un único maestro. Los comandos se contrastaron con documentación primaria Renesas/Beckhoff enlazada en la guía.

Local_Debug solicita el ajuste para A0/B1 después de confirmar OFF y leer/validar cada perfil, antes de aceptar encendido. P3_Debug conserva su flujo manual sin preparación automática. Nuevos campos locales: fade_code, fade_before, fade_result y fade_attempted; mailbox v1 permanece de88 bytes. Se limita a una tentativa por canal y arranque. Si falla, se recupera por OFF y luego se puede operar con el fade existente, conservando el resultado de configuración como diagnóstico. No hay un bucle de escrituras persistentes ni escrituras durante cada cambio del pote. La calibración30..2000 se conserva. El fade queda guardado en el driver cuando la operación realmente se ejecute; volver a firmware anterior no lo restaura automáticamente.

Verificación software:4435 checks de protocolo/control,58000 de captura,113 locales,8488 del pote,41 ADC y83 nuevos de configuración fade aprobados. Se cubren tramas exactas y orden del par, ventana100 ms y rechazo de par vencido, DTR erróneo, falta/corrupción de respuesta, fallos en cada intercambio, rate preservado, readback perdido después de guardar sin repetir escritura, direcciones/códigos inválidos, wrap e independencia de equipos. Integración local cubre ambos configurados, arranque OFF, switches, omisión de escritura tras reinicio simulado, fallo de A sin bloquear B ni reiterar STORE. CubeIDE Local_Debug y P3_Debug compilaron sin errores/advertencias de compilación. [Reporte y hashes](../tests/results/local-fade-corto-software-20261119.json).

Guía, README y continuidad actualizados. Pendiente cargar la imagen nueva, leer local_status y confirmar fade_result=1, fade_attempted=1 y nibble alto1 en fade_time_rate por canal. En A, si conserva rate9, el byte esperado es0x19/25; el rate de B se conserva según su propio readback. Después observar transición con pote al máximo y switches, manteniendo la CPU en ejecución.0,707 s es nominal: no hay medición óptica ni prueba física de esta revisión. No se abrió OpenOCD, no se grabó placa ni se publicó Git. Preferencias personales del IDE conservadas.

## 125 — 2026-11-19 — Confirmación del fade corto y cierre para publicar en main

El usuario informa «Ahora funciona mucho mejor» después de preparar el fade corto, solicita registrar, hacer commit y push, y acuerda que la próxima sesión se dedique al firmware final con KNX y todas las funcionalidades. Se registra como confirmación funcional del usuario, sin nuevos local_status/readback, medida de duración óptica ni retención tras corte. No se presenta0,707 s nominal como duración medida ni se atribuyen contadores finales no recibidos. [Confirmación y alcance](../tests/results/cierre-banco-local-20261119.json).

La entrega publica el incremento119–125: potenciómetro progresivo compartido, ADC físico y simulado, calibración30..2000 confirmada, fade corto con configuración dirigida y diagnóstico, pruebas y documentación. Conserva J1/PA0→A0, J2/PA1→B1, J3/PA4→brillo común y los modos CubeIDE manual/local. Las verificaciones finales de software aprobaron4435 checks de protocolo/control,58000 captura,113 locales,8488 pote,41 ADC,83 fade,18 Python raíz y comprobación de55 componentes/135 pads/cuatro hojas. Los builds CubeIDE finales de124 siguen vigentes porque no se modificaron fuentes ejecutables después. La comprobación KNX adicional se documenta en126 al retomar la publicación.

Se prepara el [cierre de sesión](../docs/reports/cierre-sesion-20261119.md) y se actualizan README, CONTINUAR y guía. Se añade aviso a la arquitectura revisión A para reconciliar en la próxima sesión las diferencias de pines, regulación por bandas frente a progresiva y alcance del fade. Se conserva KVT v1/TP completo, la frontera Python/STM32 y el banco como referencia. Revisar la rama remota firmware/v1-integracion-banco antes de implementar: apunta a0249502 en esta revisión y no se fusiona aquí. B1 binario READY/ERROR, GAs finales de ambos equipos, UART/retorno PA2 y validaciones integradas siguen abiertos; no se inicia firmware final en este cierre.

Git revisado antes de publicar: main y origin/main en fb7e4ea, sin avances remotos pendientes. Autor configurado HenryNelson. Commit directo y push normal a main autorizados; el historial identifica el commit definitivo. Se conservan las preferencias personales de CubeIDE fuera del commit y se excluyen builds/perfiles/rutas locales. Los reportes nuevos usan rutas relativas al repositorio. No se abre OpenOCD ni se programa hardware durante la publicación.

## 126 — 2026-11-23 — Revisión final, integración del remoto y publicación del cierre

Se retoma la publicación autorizada en125. El remoto main avanzó de fb7e4ea a25d8a26, que incorpora figuras KiCad y ampliaciones del informe. Se revisaron sus14 archivos: no modifican las fuentes de esta entrega. Se resguardaron los34 archivos locales, se incorporó25d8a26 por avance directo, se restauró el resguardo y se verificaron hashes normalizados por fin de línea de todos los archivos, incluidas ambas preferencias personales del IDE. El stash temporal se retiró solo después de comprobar recuperación completa. No se fusiona la rama experimental de firmware.

Las comprobaciones del firmware de la entrega siguen aprobadas:4435 protocolo/control,58000 captura,113 locales,8488 pote,41 ADC y83 fade.18 pruebas Python raíz y verificación de55 componentes/135 pads/cuatro hojas también aprobadas. Los builds CubeIDE de124 siguen siendo la última compilación de las fuentes funcionales publicadas; integración del remoto y cierre solo incorporan informe/documentación.

La regresión KNX adicional se conserva con todos sus resultados. Un primer proceso no devolvía salida y se terminó exclusivamente esa ejecución. La ejecución con diagnóstico completó205 pruebas en12,652 s con un fallo en test_timeout_invalidates_guard_and_does_not_send_queued_request: discarded esperado1, observado0. La prueba usa confirm_timeout=0,01 s; la sensibilidad temporal es una hipótesis, no una causa demostrada. Se repitió el grupo de sesión:25 pruebas aprobadas en0,963 s. La repetición completa final pasó205 pruebas en8,491 s. No se modificaron fuentes ni tests KNX para conseguirlo. Conservar esta intermitencia como revisión inicial al integrar KNX, sin presentar el fallo previo como un negativo intencional.

Se revisan JSON, enlaces y diff de publicación; reportes nuevos sin rutas personales del checkout. [Registro de publicación](../tests/results/publicacion-banco-local-20261123.json). Confirmación física de fade mejorado y alcance del próximo firmware permanecen en125 y el cierre del19/11. Se hace commit directo sobre25d8a26 y push normal a main por instrucción del usuario. Las preferencias locales de CubeIDE y productos de build se conservan fuera del commit. La próxima sesión inicia firmware final con KNX; este cierre no implementa ni acredita UART ni gateway completo.

## 127 — 2026-11-23 — Selección de edición por switch y nivel independiente por luz

El usuario cambia la función de los switches: cada uno selecciona la luz que se configura con el pote. Al activarlo debe tomar el nivel actual del pote para evitar incoherencia con el nivel retenido, y al desactivarlo debe conservar la última consigna. El pote pasa a encender/apagar además de regular. Ambos seleccionados editan juntos; ninguno seleccionado conserva los dos objetivos independientes.

Se implementa en Local_Debug y se adopta [ADR0005](../docs/decisions/0005-control-local-por-seleccion.md), que sustituye las reglas locales históricas de TOGGLE/bandas globales de la revisión A y el modo anterior de abrir=OFF del banco. Se conservan J1/PA0→A0, J2/PA1→B1, J3/PA4→ADC, calibración30..2000 y fade nominal0,707 s. La zona OFF inicial entra al2 % aproximadamente (posición normalizada<=82) y sale al3 % (>=123), con histéresis. En encendido se interpola MIN..MAX propio entre123..4095. Son umbrales iniciales de software pendientes de caracterizar físicamente.

p3_pot.c publica el estado de la zona OFF y agrega mapeo de una muestra a OFF/MIN..MAX. p3_local_sample captura posición/estado OFF al seleccionar, mientras está seleccionado y al deseleccionar después del debounce. La revisión se publica al final; el primer plano verifica lectura coherente, calcula el objetivo propio y retiene requested/on_level. Una edición que termina antes del servicio o con una transmisión pendiente conserva su muestra final; mover el pote después de deseleccionar no la sustituye. Reseleccionar publica una muestra aun sin movimiento del pote. No hay transacciones DALI desde ISR ni cambios de temporización TIM1/DMA/TIM2.

ADC inválido conserva las consignas; seleccionar sin primera lectura válida mantiene OFF en lugar del respaldo160 anterior. La retención es RAM durante ejecución; reset arranca OFF y requiere apertura inicial. Stop/fallo mantienen su recuperación por OFF y exigencia de nueva liberación. En la guía se corrige la operación de pausa/apagado: abrir switches ya no apaga; seleccionar ambas y pote al mínimo, comprobar OFF y luego pausar.

Pruebas:4435 checks de protocolo/control,58000 de ISR/captura,67 del nuevo control por selección,12481 del procesamiento/mapeo del pote,41 ADC y83 fade aprobados. Se reemplazan las aserciones obsoletas abrir=OFF por retención; se cubren niveles distintos, OFF retenido, reselección sin movimiento, ambos/ninguno seleccionado, rebote, ADC inválido, ruido, extremos, última muestra y envío pendiente al liberar, edición breve sin servicio intermedio, fallos por cada intercambio, recuperación sin reencendido por switch retenido, aislamiento, stop, wrap y fade.18 pruebas Python raíz aprobadas. CubeIDE Local_Debug y P3_Debug compilaron con cero errores/advertencias. [Evidencia y hashes](../tests/results/local-seleccion-retencion-software-20261123.json).

README, guía, CONTINUAR, arquitectura y ADR0004 apuntan a la decisión nueva. La documentación sigue el formato establecido del repo con la guía pages:write-page. La integración de arbitraje/feedback KNX progresivo queda explícitamente pendiente; no se modifican KVT, GAs ni Python, no se genera firmware final integrado en esta etapa. Pendiente cargar la imagen y probar la semántica con ambos drivers. No se abrió OpenOCD ni se programó placa; sin commit/push de este incremento. Preferencias personales de CubeIDE conservadas.

## 128 — 2026-11-23 — Perfil de respuesta rápida para los LED

El usuario solicita reducir al mínimo la respuesta. Se identifican el límite de500 ms por objetivo, el muestreo ADC20 ms, el fade código1/0,707 s y las dos consultas inmediatas después de cada orden. Se prepara perfil rápido: ADC5 ms con cuatro muestras e histéresis conservadas, objetivos50 ms por canal y FADE TIME código0. El antirrebote de30 ms, la calibración30..2000, la selección/retención de127 y los tiempos eléctricos del transporte DALI se mantienen. El código0 es el ajuste estándar rápido expuesto por esta utilidad; la duración óptica real del LCM queda pendiente, sin prometer cero milisegundos ni un mínimo físico demostrado.

p3_send_output agrega envío de una sola trama, con éxito de transporte sin afirmar respuesta del driver. En runtime se invalida actual/gear_status/output_matches hasta una observación posterior. Se actualizan primero ambos equipos y después se consulta como máximo un par nivel/status por pasada. Se verifica tras100 ms sin otro envío o al vencer un segundo desde la última observación; los envíos nuevos no reinician este último plazo. Arranque, stop y recuperación conservan el camino de OFF con readback. Una lectura diferida OFF no cero dispara recuperación y un actual desconocido no provoca un bucle de reenvíos OFF.

El helper de fade acepta0..15 y sigue comprobando DTR0, par dirigido dentro de100 ms, readback y FADE RATE. Solo escribe si el tiempo no coincide y hay una tentativa por canal/arranque. La imagen nueva puede guardar código0 al ejecutarse con el driver; aún no se cargó por el agente. Si falla esa preparación, fade_result lo conserva y puede quedar el fade anterior.

Pruebas aprobadas:4442 checks de protocolo/control,58000 captura,82 locales,12481 pote,41 ADC y86 fade. Se agregan casos de envío único sin respuesta supuesta, prioridad de ambos objetivos, consultas diferidas sin inanición durante movimiento continuo, ausencia de tormenta OFF, OFF ignorado detectado posteriormente, fade0 y nueva cadencia ADC con wrap. En el doble de transporte55 ms/trama, la secuencia de dos salidas requiere2 intercambios/110 ms frente a6/330 ms antes. Esa comparación no mide ni acota la latencia física completa.18 pruebas Python raíz y verificación de55 componentes/135 pads/cuatro hojas aprobadas. CubeIDE Local_Debug y P3_Debug compilan con cero errores/advertencias. [Resultados y hashes](../tests/results/local-respuesta-rapida-software-20261123.json).

Guía, ADR0005, README y CONTINUAR actualizados. Pendiente cargar Local_Debug, comprobar fade_code=0/fade_result=1, repetir selección y retención, y comparar respuesta real/ruido con ambos drivers. Si A conserva rate9, se espera0x09 en fade_time_rate; no se supone el rate de B. No se abrió OpenOCD ni se programó placa; sin commit/push en esta etapa. KNX y la alternativa de comunicación por PA3/ESP32 no se implementan en este incremento.

## 129 — 2026-11-23 — Verificación de carga y punto de arranque por GDB

Ante una captura previa de «Program stopped /0x00000000», se pidió leer registros, alias de vectores y comparar secciones antes de reanudar. El usuario aporta PC=0x08001970, SP=0x20005000; tanto0x00000000 como0x08000000 contienen0x20005000 y0x08001971. .isr_vector0x08000000–0x0800010c y .text0x0800010c–0x08001a7c dieron matched. Es coherente con estar detenido en la entrada de reset del ELF rápido preparado. El bit bajo del vector de función no cambia esa conclusión; no se modifica el PC manualmente.

[Lecturas recibidas](../tests/results/local-carga-verificada-20261123.json). Coincidencia limitada a las secciones comparadas, no un hash completo leído del target. La causa del aviso previo en cero no se identifica por estas lecturas. No se modificó código/perfil ni se operó hardware desde el agente. Próximo paso: F8 con selectores inactivos y pote al mínimo, dejar inicializar y registrar local_status/local_pot_status con ambos LED apagados. Fade0 y respuesta óptica siguen pendientes de confirmación funcional.

## 130 — 2026-11-23 — Fade corto con despacho rápido para suavizar el pote

El usuario informa que las luces responden muy rápido, pero el brillo cambia a saltos. La consola conserva «Program stopped» mientras las luces responden; si reaccionan a movimientos nuevos, la CPU está ejecutando. No se identifica la causa del mensaje ni se afirma que toda la sesión del depurador esté sana. Tampoco se recibió lectura del fade ni una medición de latencia.

Se cambia P3_LOCAL_FADE_CODE de0 a1: FADE TIME estándar nominal0,707 s, menor código no nulo con duración definida. Se busca suavizar las transiciones conservando ADC cada5 ms, intervalo de objetivos50 ms/canal, prioridad de ambas salidas y comprobación diferida de128. No se añade espera de500 ms. Se conserva FADE RATE, lectura previa, escritura dirigida doble solo si hace falta y verificación; no se cambia selección/retención, calibración30..2000, zona OFF ni generación/captura DALI. La consigna retenida puede seguir alcanzándose físicamente después de deseleccionar.

Las pruebas locales verifican los nibbles de tiempo/rate contra el perfil configurado, incluidos ambos equipos, omisión de STORE al reiniciar y fallos independientes. El helper conserva cobertura para los códigos0..15. Aprobados4442 checks de protocolo/control,58000 captura,82 locales,12481 pote,41 ADC y86 fade. Local_Debug y P3_Debug compilan con cero errores/advertencias. [Reporte y hashes de las imágenes](../tests/results/local-respuesta-suave-software-20261123.json). Se actualizan README, guía, ADR0005 y continuidad.

Pendiente cargar Local_Debug y comparar suavidad en placa; comprobar fade_code=1/fade_result=1 por canal. Si A conserva rate9, se espera0x19; no se supone el rate de B. El tiempo0,707 s es nominal y no se presenta como medición óptica ni garantía de respuesta completa. Registrar también retención y reselección. No se abrió OpenOCD ni se grabó placa desde el agente; sin commit/push de este incremento. Preferencias personales del IDE conservadas.

## 131 — 2026-11-24 — Retorno al firmware principal: PA3 half duplex, prioridad y dimming relativo

El usuario expresa satisfacción con el resultado del fade corto y pide retomar firmware principal. Se registra confirmación funcional, sin nuevos dumps del driver, medición óptica ni verificación completa de todos los escenarios de selección/retención.

Acuerda ESP32 y el pin expuesto por la PCB para comunicación half duplex: J7.2 hacia PA3 por R20 y J7.1 GND MCU. Se conserva el diseño físico; J7 fue concebido como RX, no se declara TX USART2 nativo por PA3. Debe implementarse recepción/transmisión específica en ese pin, liberación del conductor y turnos, y auditar recursos antes de fijar baudios, tiempos o periféricos. Conservar KVT v1/TP lógico completo y ESP32 como transporte, sin mapping de aplicación. No se acredita enlace físico ni se cierra B1 READY/ERROR.

Acepta prioridad local por equipo: seleccionado sigue al pote y descarta órdenes KNX de actuación recibidas durante la edición, sin replay. Deseleccionar retiene consigna y habilita órdenes KNX nuevas; un equipo no seleccionado sigue disponible por KNX. Consultas/diagnóstico no se bloquean por esta regla. ADR0005 actualizado; implementación y tests pendientes.

Elige conservar los botones subir/bajar del demo, por tanto incluir dimming relativo DPT3.007 (dirección, código de paso y break) además de ON/OFF. La arquitectura histórica solo define CMD_BRIGHTNESS absoluto DPT5.001; se agrega aviso explícito de alcance nuevo, sin reinterpretar4 bits como porcentaje. GAs0/0/2 comando y0/0/3 feedback son el único par propio ya validado. CH2 del contexto tiene0/0/4–5 y CH5 tiene0/0/6–8 como candidatos; hay que revisar ETS actual y enlaces D0/D7 antes de comprometerlos para A/B. Los objetos de estado/validez/fallo no se eliminan por usar los canales del demo. No se configuran ETS ni GAs ficticias.

Se revisaron esquemáticos, arquitectura, contexto maestro y documentación primaria KNX: [D4 KliX](https://support.knx.org/hc/en-us/articles/4505424169874-D4-KliX) y [DPTs KNX,3.007](https://support.knx.org/hc/nl/article_attachments/15392631105682). Solo cambios documentales en esta entrada; no se ejecutan nuevas suites ni builds porque no cambia código ejecutable. Sin operación de placa, commit o push. Próximo paso: tabla real ETS→función→A0/B1 y diseño acotado de regulación relativa/STOP y enlace half duplex.

## 132 — 2026-11-24 — Mapping ETS de A/B y retiro de asociaciones de D0 para B

Revisión por capturas aportadas por el usuario, sin operar ETS desde el agente. D4 1.0.1 conserva CH5 para B1; se cambia CH4 a Dimming + 1-bit Feedback para A0. El cambio de parámetros deja31/33 sin vínculo y el usuario los restablece:31→0/0/2 y33→0/0/3. Se crea0/0/14 (la lista mostraba1..13), se selecciona DPT3.007 y se vincula32; captura posterior confirma32→0/0/14, longitud4 bits. La etiqueta ETS3-bit controlled describe3 bits de paso más dirección, no una longitud total3.

Mapping acordado: A0/CH4 ONOFF2, relativo14, feedback3; B1/CH5 ONOFF6, relativo7, feedback8, todos bajo0/0. Objetos31/32/41/42 C/T,33/43 C/W. Tabla completa añadida a ADR0005; feedback de porcentaje, validez y fallo siguen sin GA asignada. KNX relativo requiere implementar paso, dirección/break y temporización; no se implementa ni sustituye por porcentajes en esta entrada.

En0/0/6 se observó D0 1.0.3 objeto11 CH2 OnOff, además de D4 objeto41. Después de guiar el retiro de asociaciones del actuador virtual, tres capturas confirman Associations=1:0/0/6 soloD4-41,0/0/7 soloD4-42,0/0/8 soloD4-43. No se elimina D0 ni las GAs. La exclusividad de A y las descargas a D0/D4 aún deben comprobarse. No se acredita tráfico, cambio de LED físico ni firmware gateway integrado.

Documentación/continuidad actualizadas; sin cambios ejecutables ni suites/builds nuevos. Diff documental revisado. Próximo paso: comprobar Associations de2/3/14, descargar las aplicaciones modificadas y registrar resultado; después capturar comandos relativos y break del demo. Sin commit/push.

Actualización de132: el usuario confirma «A correcto», las tres GAs0/0/2,0/0/14 y0/0/3 tienen una única asociación con D4. Queda cerrada la revisión de asociaciones del mapping de mando/estado ON/OFF en el proyecto ETS. Se guía descarga parcial de D0 y D4 (ambos ya programados, cambios de parámetros/asociaciones); éxito de descarga y tráfico todavía pendientes de evidencia.

## 133 — 2026-11-24 — Descargas ETS de D0 y D4 confirmadas por el usuario

Tras comprobar las asociaciones únicas de A y B con D4 y guiar Download Partial de D0 1.0.3 y D4 1.0.1, el usuario informa «Ambas descargas terminaron correctamente». Se registra éxito informado, sin nueva captura de History/flags ni lectura de memoria de los dispositivos virtuales. D0 debe conservar la configuración descargada que retira sus asociaciones con0/0/6,7,8; D4 incorpora CH4 dimming relativo y sus enlaces2/14/3, manteniendo CH5 en6/7/8.

Siguiente validación: Group Monitor en ETS, interfaz KNX Virtual y sin cliente Python simultáneo. Capturar pulsaciones cortas y largas/liberación de D4 CH4 y CH5, origen1.0.1, operaciones y datos crudos para verificar ON/OFF y codificación DPT3.007, incluidas parada/break y posible repetición. Destinos esperados A2/14 y B6/7 bajo0/0. No se supone aún el código de paso real, la cantidad de telegramas ni la forma de repetición del producto. No hay fuente de feedback real del gateway todavía: los objetos33/43 deben recibir estados desde STM32 cuando se integre.

Sin cambios ejecutables ni nuevas suites/builds; no se abre enlace ni se envían telegramas desde el agente. No se acredita control de LED físico por KNX, retorno UART ni firmware final. Documentación de mapping/continuidad actualizada; sin commit/push.

Primer registro de tráfico de133: captura de Group Monitor con cuatro telegramas from bus, origen1.0.1 D4, todos destino0/0/2, además de la fila Start. No aparece0/0/14 en la captura; columnas Type/Info y datos crudos no visibles. Esto acredita tráfico hacia la GA de ON/OFF, no sus valores ni dimming/break. No se declara completada la prueba relativa. Se solicita ver D4 en KNX Virtual para comprobar presentación/controles del CH4 después de la descarga antes de repetir o cambiar configuración. La instrucción previa de mantener el clic2s no ha demostrado generar dimming en este ensayo. Corrección de guía ETS6.4.1: acceso Panels→Monitors→Group Monitor; el menú superior Diagnostics es otro conjunto de funciones.

Aclaración posterior de133: el usuario indica que pulsó BR y aporta vista D4 de KNX Virtual más monitor. Filas de D4 visibles: CH2 BR_/BR^, CH4 aún0/1 y CH5 BR_/BR^. El nuevo bloque de monitor contiene tres telegramas origen1.0.1→0/0/4 (datos/Type fuera de vista), coherentes con ON/OFF de CH2; no acredita regulación. La etiqueta de CH4 es compatible con la presentación anterior, pero no demuestra por sí sola fallo de Download Partial ni su causa. Se guía verificar Parameters CH4 y realizar Download Application únicamente D4 antes de repetir en el canal correcto. La descarga de aplicación y sus resultados siguen pendientes. No se establece un gesto de ratón alternativo, código de paso ni break sin evidencia.

## 134 — 2026-11-24 — Discrepancia de estado de carga y recuperación al cerrar/abrir

El usuario aporta tres capturas posteriores a133: KNX Virtual Installation/Configuration muestra D4 con ProgVersion(loading), Status Unloaded, IA1.0.1; D0 sin versión, Unloaded, IA1.0.3. El tablero mantiene CH4 en0/1. ETS History muestra D4 Download(Appl.):Finished y Download(Part.):Finished, además de D0 Download(Part.):Finished. Estos estados discrepan; no se usa Finished por sí solo para acreditar carga activa de parámetros/asociaciones.

Durante la revisión, el usuario informa «Ahora que cerré y abrí sí». Se registra recuperación funcional/de presentación informada después de cerrar/abrir, sin especificar si se refiere a la ventana Configuration, tablero o aplicación completa. No se recibe aún captura posterior con Loaded ni lectura de parámetros; no se atribuye causa a refresco, reinicio, versión o corrupción. No se guía otro reset ni descarga por defecto. Dos ejecutables locales consultados informan versión2.6.1.0; no se pudo acreditar proceso/endpoint activo desde el entorno restringido, por lo que no se usa esa consulta para identificar la instancia real. Documentación oficial2.6.1 menciona correcciones D13/D14, no demuestra una causa para D4/D0.

Próximo paso: comprobar D4 Loaded y CH4 BR_/BR^ en la presentación recuperada y repetir captura aislada de pulsación larga/liberación en CH4, destino esperado0/0/14, y luego CH5,0/0/7. Guardar Type/Info y datos/exportación para identificar paso y break. No se acredita aún dimming KNX relativo ni gateway físico. Sin cambios ejecutables, pruebas/builds nuevos ni commit/push.

## 135 — 2026-11-24 — CH4 emite ON/OFF y dimming relativo por las GAs previstas

El usuario realiza dos pulsaciones cortas y dos largas y aporta Group Monitor detenido. Filas2/3: dos telegramas from bus origen1.0.1 D4 destino0/0/2. Filas4..7: cuatro telegramas del mismo origen destino0/0/14, nombre Luz A - Dimming relativo. Fila8 Stop. Se acredita emisión hacia ambas GAs de mando previstas para A después de la recuperación informada en134.

Type/Info y datos no visibles: los cuatro telegramas relativos son compatibles con órdenes y liberaciones, pero no prueban por sí solos dirección, StepCode, break ni su asociación exacta a cada gesto. No se construyen fixtures hexadecimales ni se supone que el StepCode sea1 u otro valor. Próximo paso: repetir cortas/largas de CH5 B hacia0/0/6 y0/0/7, preservar el registro de A y exportar ambos o mostrar Type/Info/RawDpValue. La captura no acredita actuación DALI ni feedback real0/0/3,8. Sin cambios ejecutables ni nuevas suites/builds; sin commit/push.

## 136 — 2026-11-24 — Datos DPT del ensayo A: ON/OFF y pasos con break en ambos sentidos

El usuario aporta la parte derecha del Group Monitor y aclara «Es del A». Asociada con la captura anterior de135, muestra la secuencia de valores de datapoint:0/0/2 DPT1.001 $01 On,$00 Off;0/0/14 DPT3.007 $0D +6%,$08 +Break,$05 -6%,$00 -Break. Type está truncado y no hay exportación/raw de telegrama completo; no se construyen frames TP/cEMI/CRC a partir de esta imagen.

DPT3.007 separa dirección(bit3) y StepCode(bits2..0).0D y05 tienen StepCode5:16 intervalos, paso nominal6,25% del rango KNX; ETS presenta6%.08 y00 tienen StepCode0, ambos son parada aunque difiera el bit de dirección. La presencia y orden mostrados acreditan solicitudes en ambos sentidos con break después de cada una en este ensayo; no determinan velocidad, repetición para cualquier duración ni efecto DALI. No tratar estos nibbles como porcentaje absoluto ni opcode DALI.

[Registro estructurado de datos y límites](../tests/results/ets-a-relativo-20261124.json). Verificada lectura JSON y coherencia de bits/intervalos con la especificación primaria; sin nuevas suites/builds ni código ejecutable. ADR0005 y continuidad actualizados. Pendiente ensayo equivalente de B y su destino/valores, exportación si se requieren fixtures de frames completos, política temporal/desde OFF y mapping de feedback de porcentaje/validez/fallo. Sin operación de placa, commit o push.

## 137 — 2026-11-24 — CH5 B confirma destinos y valores de ON/OFF, paso y break

Dos capturas del usuario muestran Group Monitor detenido para B. Filas2/3 desde1.0.1 D4 a0/0/6; filas4..7 a0/0/7. La sección Info del mismo registro muestra $01 On,$00 Off,$0D +6%,$08 +Break,$05 -6%,$00 -Break, con DPT1.001 y3.007 respectivamente. Coincide con A en datos y difiere en las GAs previstas. StepCode5 implica16 intervalos, paso nominal6,25%; ambos códigos08/00 son break por StepCode0. No se tratan como niveles absolutos ni opcodes DALI.

[Registro estructurado B](../tests/results/ets-b-relativo-20261124.json), complementario al de A. JSON de ambos leído y coherencia de nibbles/secuencia revisada; no se ejecutan suites/builds porque no cambia código. Queda verificada por capturas la emisión de las órdenes del mapping A2/14 y B6/7 bajo0/0. Type/APCI completo está truncado, no hay exportación ni cEMI/TP crudo; no se fabrican fixtures de frames completos. No se caracteriza repetición/temporización con estas imágenes.

Próximo paso guiado: comprobar receptores de feedback D4-33 en0/0/3 y D4-43 en0/0/8 mediante Write manual1/0 en Group Monitor DPT1.001. Es una inyección ETS de prueba, no feedback generado por STM32 ni lectura DALI real. El retorno productivo, GAs de porcentaje/validez/fallo, enlace half duplex y aplicación principal siguen pendientes. ADR0005 y continuidad actualizados; sin operación de placa, commit/push ni afirmación de gateway integrado.

## 138 — 2026-11-24 — Feedback ON/OFF de A recibido por D4 CH4

El usuario aporta cuatro capturas de la inyección manual ETS en0/0/3 DPT1.001. Monitor muestra origen1.0.255, servicio to bus y prioridad High; Last received value $01 On y luego $00 Off. El tablero D4 muestra CH4 BR_/BR^ rojos para ON y normales para OFF; CH5 permanece normal en ambas capturas. Se acredita receptor de feedback A e independencia visual de B durante estas dos escrituras.

[Registro estructurado](../tests/results/ets-feedback-a-20261124.json). Es feedback inyectado desde ETS, sin estado DALI real, firmware STM32 emisor ni prueba de enlace half duplex. No se infiere APCI/raw completo ni medición temporal de reacción. JSON leído; sin cambios ejecutables ni nuevas suites/builds. Próximo paso: repetir1/0 en0/0/8 observando únicamente CH5. Sin operación física, commit/push.

## 139 — 2026-11-24 — Feedback B confirmado y retorno al desarrollo del firmware principal

El usuario confirma «B también funciona: prende y apaga el indicador de CH5 sin cambiar CH4» y pide registrar y seguir con firmware principal. Se acredita recepción visual de inyección manual1/0 en0/0/8 según informe del usuario, sin nuevas capturas/frames. [Registro B](../tests/results/ets-feedback-b-20261124.json). Junto con136–138 quedan comprobadas las órdenes ON/OFF/dimming relativo y recepción de feedback ON/OFF de A/B en KNX Virtual, con aislamiento visible. Esto no acredita retorno desde STM32 ni estado DALI real.

Se actualizan referencias remotas para auditar la base existente: main continúa04b8b5e954b80fcb13d49cae5879864a6ac28dc5 y firmware/v1-integracion-banco024950243ffbeec2bdf0fc471189fc0ceb5fe861. Se revisan núcleo portable, protocolos, tareas y board_config. La rama usa TOGGLE/bandas/ADC20ms y UART PA2/PA3, frente a selección/progresivo/ADC5ms y half duplex por PA3 acordados. No se fusiona la rama ni se reemplazan las fuentes de banco/personalizaciones IDE; se prepara una adaptación incremental del núcleo principal. Los resultados de código/pruebas siguientes se registrarán en140. Sin commit/push ni programación de placa.

## 140 — 2026-11-24 — Primer núcleo del firmware principal con prioridad local y KNX relativo

Después de cerrar el mapping de mando/feedback del banco, se implementa firmware/stm32/App como núcleo C11 portable del firmware principal. No se fusiona la rama de integración0249502: se reutiliza su parser KVT byte por byte y se adapta el parser TP para conservar los6 bits inline, en lugar de restringirlos prematuramente a un booleano. Mapping determina DPT por GA, admite1.001 y3.007, y rechaza bits reservados, longitudes ajenas, Response en comandos y Write en estados. GAs básicas A2/14/3 y B6/7/8 bajo0/0; estado de brillo/validez/fallo sigue sin GA.

El usuario elige recorrido completo4s y acepta el comportamiento descrito: subir desde OFF parte de MIN; bajar desde OFF no enciende; bajar encendido se limita a MIN; ON/OFF maneja apagado y ON recupera consigna no nula. Las rampas son finitas por StepCode: el paso5 del banco es nominal6,25% y250ms sin recorte de límites, no4s por paso. Ambos códigos break08/00 cancelan el movimiento pendiente. Sustitución, límites, wrap y pérdida de sesión no dejan rampas infinitas. La conversión progresiva mantiene el mapa local de P3; el STOP del núcleo no garantiza detención óptica instantánea durante un fade físico ya enviado.

Gateway mantiene selección independiente, retención y última muestra congelada al deseleccionar; prioridad del pote y descarte sin replay de órdenes KNX durante edición. Consume snapshots ya filtrados/armados: no duplica el ADC del banco. Objetivos pendientes, último envío y observaciones se distinguen mediante revisiones; un envío no fabrica feedback. Resultados obsoletos/duplicados se ignoran; contradicciones válidas se conservan como FAILED. Un OFF inicial observado habilita cada canal por separado. El host arranca cerrado, su READY sigue siendo puerto lógico inyectado; no se implementa wire binario ni se abre en producción. Read de estado exige consulta física, sin eco del deseado. El helper de feedback conserva TP completo y usa Write o Response según el contexto del caller.

Pruebas nativas:53285 checks aprobados con los valores ETS de A/B, mutaciones de frames, KVT fragmentado/concatenado/ruido/timeout, todos los16 valores relativos, prioridad/retención/ADC simulado, edición final, límites/STOP/clock wrap, sesión, startup por canal y envío/observación/feedback simulado. Los frames ETS del harness se generan desde datapoints observados y se etiquetan sintéticos; no se atribuyen a exportación real. Se corrigió una expectativa del test de timeout: el parser conserva un A5 final como candidato de sincronización; la prueba verifica su recuperación posterior, sin cambiar el parser reutilizado. La primera ejecución fallida se conserva como incidencia de prueba, no como fallo de hardware.

Compilación ARM GCC CubeIDE:6 módulos puros para Cortex-M3 aprobados con advertencias tratadas como error. Son objetos, sin ELF nuevo. Regresión P3:4442 protocolo/control,58000 captura,82 locales,12481 pote,41 ADC,86 fade;18 pruebas Python raíz aprobadas. [Reporte con hashes y alcance](../tests/results/nucleo-principal-software-20261124.json). Se incorporan tools/test_firmware_core.py, tests/firmware/test_core.c y comprobación CI. Guías [principal](../docs/firmware/nucleo-principal.md), App/README, README, ADR0005 y continuidad actualizados.

Herramientas: faltaba el Zig temporal anterior. La descarga oficial se quedó sin bytes y se canceló exclusivamente esa sesión; se restauró Zig0.14.1 mediante paquete binario PyPI dentro de build ignorado, sin instalación global. La compilación y la ejecución final sí terminaron. Los hashes de fuentes probadas se cotejaron al generar el reporte.

Falta enlazar cuatro tareas/colas estáticas, port de periféricos/ejecutor DALI, consultas/deadlines/caducidad y recuperación completa, TX_CON, contrato READY/ERROR y half duplex ESP32↔PA3. Los MIN/MAX de B de las pruebas son sintéticos, no configuración de placa. Las configuraciones CubeIDE anteriores siguen compilando Core/Drivers o P3_Bench/P3_Common, no App. Local_Debug/P3_Debug permanecen como imágenes de referencia; no se entrega nuevo firmware principal para grabar ni se afirma gateway físico validado. No se regeneró.ioc, abrió OpenOCD, grabó placa ni publicó Git; preferencias personales del IDE conservadas.

## 141 — 2026-11-24 — Cuatro tareas FreeRTOS, ejecutor DALI e inversión de switches

Por pedido del usuario se integra el núcleo140 en el target principal Gateway_Debug del proyecto CubeIDE existente. Se incorporan FreeRTOS V11.1.0 y su licencia/manifest desde0249502, conservando hashes; no se fusiona la rama ni su board/aplicación TOGGLE/bandas/PA2. Cuatro tareas de aplicación estáticas (Inputs, KNX, Gateway, DALI), Idle estático, tres colas estáticas y sin heap. Gateway es dueño único del dominio; Inputs publica última edición congelada y Gateway coalesce targets por canal. Se revisa el snapshot local antes de órdenes KNX. Resultados DALI conservan contrapresión si la cola está llena. Snapshot host atómico cierra la compuerta aun ante saturación; revisiones/época descartan resultados y feedback obsoletos.

El montaje requiere invertir únicamente las entradas: **J1/PA0→B1 y J2/PA1→A0**. firmware/board_profile.h se comparte con Local_Debug. No cambian GAs, direcciones DALI, polaridad ni pote. La inversión se comprueba con tests de productor y pipeline de tareas; todavía no se ensaya en el dispositivo armado. Selección, adopción del pote actual, retención al deseleccionar, OFF progresivo, calibración30..2000 y fade1 se conservan. Tras arranque/recuperación se exige abrir antes de seleccionar.

Task_DALI adapta los helpers del banco: OFF observado, fade1 confirmado y perfil real por canal antes de habilitarlo; MIN/MAX de B no se fijan al ejemplo sintético. Envío rápido separado de readback, supervisión diferida y periódica, coalescing con fecha de admisión conservada, caducidad2s, operación acotada1s, watchdog TX/RX80ms y recuperación OFF tras1s. Una tentativa NVM de fade por canal/arranque, sin bucle de STORE por fallo. El fallo de un driver no habilita ni bloquea al otro por inferencia. Enviar no significa VERIFIED; GroupRead consulta DALI antes de responder, incluso para el OFF inicial.

Backend HSE8MHz, PA8 reposoHIGH, TIM1_UP/DMA1Ch5/BSRR417µs y TIM2CH3/PB10 con alternancia de polaridad. TIM2CH4 es ahora compare de fin de trama, nunca segunda captura TI3. Su ISR arma RX antes de despertar Task_DALI y descarta flags de eco. Prioridad0 no llama FreeRTOS; las esperas de la tarea ceden CPU y no generan semibits. Se conserva SWJ completo y no se congela TIM1/TIM2 en pausa. Se añade watchdog por tick para impedir espera infinita si el contador de captura se detiene. La adaptación necesita medición real bajo RTOS.

Task_KNX integra parser KVT/TP, mapping ETS A2/14/3 y B6/7/8, mensajes tipados y TX_CON correlacionado/timeout sin retransmisión automática. El puerto físico ESP32/PA3 sigue offline: no se implementa aún READY/ERROR ni half duplex, no se activa PA2 como retorno y no se fuerza READY. Los tests inyectan una sesión lógica falsa; no acreditan enlace interoperable ni control KNX del LED real.

Pruebas finales nativas:53285 núcleo,44 ejecutor/entradas,2065 backend de registros con los256 valores de respuesta, wrap/eco/timeout/contador detenido/overflow,79430 checks en los cuerpos reales de las cuatro tareas con dobles. Cubren prioridad local, inversión, retención, GroupRead fresco, TX_CON, cierre/reapertura por época, saturación/última muestra/resultado retenido, equidad y aislamiento de fallo. El número incluye aserciones repetidas del harness, no casos físicos independientes. Regresión P3:4442 protocolo/control,58000 captura,82 locales,12481 pote,41 ADC,86 fade;18 Python raíz y exportaciones hardware55/135/4 aprobados. Ocho módulos portables Cortex-M3 compilados. CI añade sanitizadores/build ARM; no se ejecutó el workflow remoto.

CLI y CubeIDE enlazan ELF principal sin heap. Gateway_Debug, Local_Debug y P3_Debug compilan con cero errores/advertencias. Presupuesto conservador64KiB Flash/20KiB RAM, MSP1536B y reserva libre≥2KiB comprobados; cifras y hashes finales en el reporte enlazado. Son reservas de enlace, no high-water medido. Se genera únicamente el perfil local GDB Hardware Debugging Gateway y helpers de observación, sin abrir OpenOCD ni conectar/grabar placa. Se conservan preferencias personales del IDE e.ioc.

Incidencias de software resueltas: el doble configASSERT perdía evaluación por NDEBUG; se hizo incondicional. Un ensayo de polling/caducidad asumía orden fijo e ignoraba una consulta pendiente; se ajustó a rondas acotadas sin alterar la equidad. Un escritor documental usó codepage Windows; se recuperó UTF-8 y se verificó. El generador PowerShell se ejecutó con Bypass limitado al proceso por la política de scripts; no se cambió la política del equipo. No se atribuye ninguna de estas incidencias a hardware.

[Guía y ensayo de placa](../docs/firmware/rtos-principal.md), [ADR0006](../docs/decisions/0006-tareas-y-ejecutor-dali.md), [reporte con hashes](../tests/results/rtos-dali-integracion-software-20261124.json). CONTINUAR, arquitectura, ADR0005, guía local y README actualizados. Próximo: ensayar Gateway_Debug en placa, documentar stack/colas/captura y mapping físico; después PA3/ESP32 y contrato de sesión antes del extremo a extremo KNX. No se comitea ni publica Git en este incremento.

Cierre de141: diagnóstico final por driver expone fase, último resultado y contador de fallos. El build CubeIDE reserva 11080B RAM y usa 18720B Flash; CLI reserva 11072B y usa 16064B respectivamente. Valores de enlace, no mediciones físicas. Reporte regenerado y hashes cotejados tras este ajuste.

## 142 — 2026-11-24 — Cierre conjunto y publicación solicitada en main

El usuario autoriza subir todos los avances acumulados y actualizar documentación. origin/main y HEAD coinciden inicialmente en04b8b5e; no se fusiona la rama experimental ni se descarta trabajo local. Se prepara entrega126–142 con selección/retención local, respuesta/fade, mapping ETS A/B, núcleo principal y cuatro tareas/ejecutor DALI. [Cierre para el equipo](../docs/reports/cierre-sesion-20261124.md), CONTINUAR y cabecera del contexto maestro actualizados. Las preferencias personales del IDE se conservan locales; builds/rutas/launch por máquina siguen ignorados.

Se cotejan los79 hashes de entradas del reporte141 y los28 hashes de FreeRTOS upstream; las fuentes productivas y tests C no cambian. Se corrige UTF-8 únicamente en un comentario del workflow.18 pruebas Python raíz aprobadas. La primera suite KNX205 falla en el contador de descarte de una prueba con timeout10ms: no garantizaba que la segunda solicitud fragmentada estuviera encolada antes del vencimiento. Se corrige solo el test con Event de sincronización previo al timeout.25 pruebas enfocadas y205 completas aprobadas desde KNXBridge; se conserva la incidencia inicial y el intento desde raíz con error de importación. No se cambia KVT ni el transceiver productivo.

La revisión automática rechaza la lectura de credencial Git para consultar Actions por el riesgo de acceder al token; esa acción no se ejecuta ni se reintenta por otro mecanismo. Continúan commit/push normales autorizados; se comprueba la publicación contra la referencia main remota. El estado del workflow remoto debe revisarse en GitHub, no se declara aprobado por la regresión local.

El ensayo Gateway_Debug en placa, inversión física, medidas RTOS y PA3/ESP32/READY siguen pendientes. No se inicia OpenOCD ni se programa hardware. Las fotografías ofrecidas por el usuario todavía no se recibieron ni se usan como prueba. El commit de esta entrada y el historial de main identifican la entrega publicada.

## 143 — 2026-11-25 — Preparación del ESP32 y comprobación USB pendiente

El usuario instala ETS6 Demo y KNX Virtual 2.6.1 en su laptop, configura KliX D4
1.0.1, CH4 A y CH5 B con las seis GAs y descarga dirección/aplicación. Informa
ON/OFF/subir/bajar/STOP en direcciones correctas. La captura muestra destinos y
origen 1.0.1; los valores de datapoint se sustentan en su informe y en136–139.

Pide continuar KNX hacia LED físico con ESP32. esptool5.7.0 del usuario detecta
ESP32-D0WD-V3 rev3.1, WROOM-32 y Flash4MB; foto de placa con G27 disponible. El
CP210x se identifica en COM3. Se explica que Gateway_Debug sigue con host offline.

Se prepara firmware/esp32_bridge/main.py para MicroPython y el módulo compartido
software/esp32_bridge_wire.py, con script de comprobación USB y guía de carga.
INFO identifica el puente sin inicializar el GPIO del peer. EXCHANGE es prototipo
por turnos con UART2/G27 open drain38400, eco y correlación. Falta implementar el
peer STM32/PA3 y cerrar READY/ERROR/composición Python antes de conectarlo o
atribuir control KNX del LED. No se entrega un reemplazo de Gateway_Debug aquí.

Herramientas: PlatformIO descarga Arduino/toolchain pero los ejecutables Xtensa
no pueden iniciarse en esta sesión de Windows. Dos intentos Zig nativos terminan
con error de ejecución y TinyCC es rechazado por reubicación DLL. Se cambia a
MicroPython oficial v1.26.1 precompilado. El primer pip falla por permisos en
caché temporal; se resuelve con temporales en work y sin caché. Una expectativa
CRC escrita incorrectamente se corrige al cotejar el cálculo independiente.
Se retiran exclusivamente fuentes nuevas del intento nativo abandonado.

Verificación final de software: 25 pruebas Python raíz aprobadas, incluidas siete
nuevas de framing, CRC cruzado, entrada fragmentada/corrupta, identidad del código
real y eco/respuesta/nonce viejo con dobles. La imagen oficial de1734416bytes
se revisa con esptool image-info, ESP32/4MB/DIO y checksum interno de bootloader
válido. SHA256 6b5272b6edd15fc4d1627ec559a27a5d5a7b86e5ea7f8013941eb10c877edd4e.
Los binarios/herramientas quedan locales. Evidencia de equipo y puertos aportada
por el usuario. No se flashea desde el asistente ni se energiza hardware; la
comprobación USB en la placa queda pendiente de salida del usuario.

## 144 — 2026-11-25 — Corrección de compatibilidad MicroPython tras timeout USB

El usuario informa borrado y escritura correctos de MicroPython en su ESP32 de
4MB por COM3. Instala los archivos y el probe termina con TimeoutError sin
respuesta válida. La salida no contiene la excepción interna del ESP32.

Revisión del código entregado identifica dos incompatibilidades ciertas con
MicroPython v1.26.1: bytearray no ofrece startswith y no admite borrado de ítems
ni slices. Están presentes en main.py y en el parser compartido y pueden impedir
el recorrido de INFO. Se sustituyen los buffers de entrada por bytes acotados y
recortes mediante slicing. No se atribuye al error una causa física ni se exige
regrabar la imagen base por este fallo de aplicación.

La suite anterior solo probaba partes del flujo en CPython. Se agrega regresión
con bytearray restringido y ejecución completa del bucle USB real con stdin,
stdout, poll y reloj dobles. Rechaza línea hex inválida y responde a INFO con
CRC, secuencia y nonce correctos. El probe conserva mensajes de arranque/REPL
para incluirlos en futuros timeouts. 27 pruebas raíz aprobadas.

Se entrega paquete corregido con main.py, esp32_bridge_wire.py y probe. La
validación final consiste en copiarlos, ejecutar un roundtrip de framing en el
MicroPython real, resetear y obtener USB OK. Resultado físico corregido pendiente
del usuario. STM32 y DALI permanecen fuera de este ensayo.

## 145 — 2026-11-25 — USB ESP32 aprobado y peer PA3 preparado

El usuario devuelve USB OK SHB-ESP32/1;GPIO27;38400;8N1;OD con la corrección144.
Se acredita ida/vuelta USB de identidad en su ESP32. Se implementa en Gateway_Debug
el peer de diagnóstico por PA3, pendiente de ensayo físico, para avanzar con las
alimentaciones DALI apagadas. El control de aplicación/READY no se habilita.

Nuevo framing C equivalente al módulo Python, USART2_RX y TX open drain por
TIM3_UP/DMA1Ch3/BSRR en PA3; ring128, guardia10ms tras recepción, watchdog80ms,
retorno a entrada/reposo alto y diagnóstico g_shb_pa3. Task_KNX sirve el peer al
consultar sesión, conservando retorno offline. Las solicitudes diagnósticas
solo leen campos y eco de correlación; no alteran objetivos, direcciones ni fade.
Se actualizan helper GDB, probe PC con --peer y guía de alimentación/cableado.

Verificación nativa con Clang23:147 checks framing y451 PA3 con registros dobles,
53285 núcleo,44 ejecutor,2065 PHY DALI y79430 cuerpos reales de tareas aprobados.
Regresión P3:4442 protocolo,58000 captura,82 selección,12481 pote,41 ADC y86 fade.
Se agrega prueba de decodificación del status peer a la suite Python,28 pruebas
raíz aprobadas. El paquete de fuentes se valida aplicándolo sobre una copia
temporal de los archivos base y comparando su contenido con la entrega.

Herramientas: GCC CubeIDE no inicia en esta sesión por reubicación DLL; Zig no
puede compilar el smoke test. Se descarga LLVM mingw oficial y se ejecutan las
pruebas nativas. Se compilan todas las fuentes Cortex-M3 y se enlaza con LLD,
usando copia temporal equivalente del linker por orden MEMORY/ORIGIN y READONLY.
Advertencia nueva de Clang sobre variable FreeRTOS sin uso se suprime solo en
el build temporal del proveedor, sin editarlo. Enlace sin heap:20216B Flash,
13524B RAM reservada y6956B libres; ELF comprobación SHA256
0b5475b4c01b7f21857f9770d955732e5f1da812017bc155ad1ea71874f626d5.
Se prepara parche para compilar el ELF normal en CubeIDE del usuario.

No hay programación, conexión física ni energización por parte del asistente.
Primer ensayo previsto: MCU primero, ESP32 después, fuente24V/drivers apagados,
dos cables G27↔J7.2 y GND↔J7.1 colocados previamente con todas las fuentes
retiradas. CPU corriendo y dos consultas --peer. Resultado físico pendiente.

## 146 — 2026-11-25 — Primer arranque y prioridades NVIC medidas

El usuario confirma Gateway_Debug compilado con0 errores y .isr_vector/.text matched. Al ejecutar: reloj8000000, panic=1 y las cuatro iterations en cero. bt identifica xPortStartScheduler en port.c:340, llamado desde vTaskStartScheduler/shb_tasks_start/main. g_shb_pa3.version=1 y contadores cero. No se conectó ESP32 ni se habilitó KNX.

En frame1, ucMaxPriorityValue=0xE0, ucMaxSysCallPriority=0x40 y lectura de0xE000E400=0xE0. La máscara observada muestra3 bits frente a4 de la configuración y CMSIS ST. configMAX_SYSCALL_INTERRUPT_PRIORITY antiguo0x50 incluye un bit no implementado y falla la condición del kernel. No se identifica el fabricante/modelo real por este dato.

Se prepara perfil de banco explícito irq_priority.h con3 bits compartido por FreeRTOS y prioridades de periféricos. Kernel7/0xE0, umbral5/0xA0, DMA PA3 6/0xC0, USART2 7/0xE0 y TIM2 DALI0/0x00. Helper escribe el byte NVIC de las IRQ externas, conservando sin editar CMSIS ni kernel y manteniendo configASSERT. Las prioridades de arbitraje DMA no cambian. Revalidar el perfil al sustituir el módulo.

Verificación:50 checks nuevos de prioridades con registros dobles,453 de PA3,147 framing,53285 núcleo,44 ejecutor,2065 PHY y79430 cuerpos de tareas.28 pruebas Python aprobadas. Compilación/enlace Cortex-M3 con Clang/LLD aprobados; las restricciones del build temporal son las del incremento145. El parche incremental y el reporte conservan fuentes/evidencia. Trabajo preparado en un árbol temporal de validación para entregar sobre el repositorio de la laptop, sin alterar preferencias personales del checkout de referencia ni publicar.

Pendiente al entregar el parche: aplicar146 sobre145, Clean/Build en CubeIDE, cargar y exigir matched, luego panic=0 y cuatro iterations crecientes con fuente24V/drivers desenchufados y ESP32 separado. La conexión PA3, READY/ERROR/KVT físico y KNX hacia LED siguen pendientes.

Actualización posterior del usuario: g_shb_rtos muestra panic=0, iterations={1322,1322,5296,796}, queue_full={0,0,0} y stack_free={170,318,264,392} palabras. Las cuatro tareas ya ejecutaron en la placa y el bloqueo anterior no aparece en esta lectura. DALI registra10 operaciones, resultados{4,4}=IO_ERROR, fases{0,0} y fallos{5,5}, compatibles con el bus apagado indicado. ready_mask=0 y host_online=0. Se conserva la salida completa en tests/results/gateway-arranque-bus-apagado-20261125.json. Esta única muestra no acredita aún avance entre dos lecturas, reloj tras la corrección, enlace PA3 o KNX hacia LED. Próximo paso: comprobar avance y luego cablear dos hilos con todas las fuentes retiradas para dos consultas peer con DALI aún apagado.

## 147 — 2026-11-25 — Cierre y commit local para retomar el26/11

El usuario no llegó a ejecutar la última prueba y solicita commitear el avance.
Se guardan las fuentes de los incrementos143–146, evidencia USB, diagnóstico
PA3, corrección NVIC, pruebas y la lectura real del arranque con panic=0.
CONTINUAR, contexto maestro y docs/reports/cierre-sesion-20261125.md identifican
qué se observó y qué falta. La segunda muestra de contadores y la primera
consulta --peer permanecen pendientes. No se atribuye cableado ni actuación KNX.

Antes del commit se ejecutan en el checkout real las28 pruebas Python raíz y
la suite C:147 framing,53285 núcleo,44 ejecutor,453 PA3,50 NVIC,2065 PHY y79430
cuerpos de tareas, todas aprobadas. Se conserva el reporte de esta ejecución
en tests/results/cierre-software-20261125.json. Las cifras ARM y las limitaciones
de Clang/LLD conservan su evidencia del146; no se afirma una nueva carga física.

Se prepara commit local en main por autorización del usuario, con staging de
rutas explícitas. Preferencias personales .settings, .project de raíz y
productos generados permanecen fuera. No se solicita ni realiza publicación
al remoto. Para retomar: confirmar reloj/avance, cablear con todas las fuentes
retiradas, alimentar STM32 antes que ESP32 y ejecutar dos consultas --peer con
fuente24V y drivers desenchufados. READY/ERROR y KNX hacia LED siguen después.
Se indicó apagar el banco al cerrar; la confirmación de apagado no se recibió.

## 148 — 2026-11-26 — Reloj y avance físico de las cuatro tareas; DALI antes que ESP32

Tras sincronizar main a3d2dfea, el usuario prioriza probar switching/dimming DALI antes del enlace ESP32. Se conserva esa dirección y no se continúa automáticamente la prueba --peer del cierre147. Primer intento de consulta no encontraba g_shb_rtos; el usuario identifica que estaba depurando el target equivocado. No se cambia firmware por ese síntoma.

Con la depuración corregida informa SystemCoreClock=8000000 y g_shb_rtos.panic=0. Dos lecturas de iterations: {1294,1294,5266,795} y {2570,2570,10422,1571}, orden Inputs/KNX/Gateway/DALI. Las diferencias {1276,1276,5156,776} son positivas en las cuatro tareas; panic permanece0. Se acredita avance entre pausas y el valor de reloj informado por software, no una medición instrumental de frecuencia o latencia. Primera lectura: queue_full={0,0,0}, stack_free={170,318,264,392} palabras; no se presenta como margen mínimo de toda la campaña.

La pausa solicitada muestra SIGINT en prvTaskCheckFreeStackSpace, tasks.c:6311, PC0x080036c8. Es compatible con la suspensión manual durante el cálculo de high-water, no evidencia por sí sola de fallo de stack. DALI ready_mask=0, fases{0,0}, IO_ERROR{4,4} y fallos{5,5}, compatibles con la condición de fuente/driver apagados indicada para este ensayo. No se atribuye todavía funcionamiento DALI con potencia, switching/dimming ni comunicación ESP32.

[Lecturas y deltas](../tests/results/gateway-reloj-tareas-avance-20261126.json). Se actualiza CONTINUAR con el cambio de orden de ensayos y se corrige la frase inicial de la guía local al mapping vigente J1→B1/J2→A0. Próximo: switches desactivados y pote al mínimo, CPU corriendo, alimentar el bus y los drivers mediante el montaje existente y verificar arranque OFF con ready_mask=3/fases{3,3}/resultado{1,1}. Después probar selección, regulación y retención por canal. No se inicia OpenOCD desde el asistente ni se programa, comitea o publica esta evidencia.

## 149 — 2026-11-26 — DALI autónomo confirmado en ambos canales e inversión del pote

El usuario informa «Funcionó perfecto en ambos» después de la guía de prueba autónoma con Gateway_Debug: se registra aceptación visual de actuación/switching y dimming en los dos drivers. No aporta nuevo dump de estado DALI, niveles exactos, temperatura ni evidencia ESP32. Esta aceptación corresponde al firmware previo a la inversión de sentido preparada en este incremento.

El montaje incrementaba brillo al girar antihorario; el usuario pide invertirlo. Se activa P3_POT_DEFAULT_REVERSED=true en p3_pot.h y se usa desde el arranque real de app_tasks.c y p3_target.c (Gateway_Debug/Local_Debug). El filtro ya implementaba la inversión de posición normalizada antes de OFF/histéresis; no se reescribe ese algoritmo. Se conserva calibración30..2000, lectura ADC sin invertir, media de cuatro conversiones, fade, mapping J1→B1/J2→A0 y prioridad/retención. No hace falta modificar cableado. Nuevo sentido esperado: horario aumenta y antihorario disminuye hasta OFF; los extremos físicos útiles quedan opuestos al firmware anterior.

Se agregan pruebas de extremos medidos28/2003 y de la histéresis con reversed=1: ADC bajo da máximo por perfil y ADC alto da OFF. La prueba de los cuerpos de tareas usa el init real, comprueba reversed=1 y actualiza las lecturas simuladas de máximo/OFF; mantiene selección independiente, retención y contrapresión. Suite principal:147 framing,53285 núcleo,44 ejecutor,453 PA3,50 NVIC,2065 PHY y79431 checks de tareas aprobados. Regresión P3:4442 protocolo/control,58000 captura,82 local,12494 pote,41 ADC y86 fade aprobados. No se atribuyen estas simulaciones a una prueba física del sentido nuevo.

Build ARM CLI y CubeIDE Gateway_Debug/Local_Debug aprobados; ambos perfiles CubeIDE con cero errores y cero advertencias. Se cotejan hashes de fuentes probadas antes de emitir [reporte149](../tests/results/pote-sentido-horario-software-20261126.json). CONTINUAR, guía local, guía RTOS y ADR0005 actualizados, incluidos los extremos ADC de la simulación. No se graba placa, modifica hardware ni publica Git.

Próximo: cargar el nuevo Gateway_Debug cuando el montaje permita programar y ensayar autónomo con switches inicialmente desactivados, comprobando horario→más luz y antihorario→OFF en cada canal. La ESP32 sigue pendiente después de esta aceptación.

## 150 — 2026-11-26 — Sentido horario del pote aceptado y siguiente prueba PA3

Después del cambio149 el usuario confirma «Funcionó perfecto, ahora sube el brillo en sentido horario». Se registra la aceptación física del nuevo sentido por observación del usuario, complementando el switching/dimming autónomo de ambos drivers informado149. No se aportan nuevos valores de ADC/nivel DALI, fotometría ni temperatura; no se amplía esa aceptación a retención exhaustiva, rendimiento o KNX.

[Evidencia150](../tests/results/pote-sentido-horario-aceptacion-20261126.json). CONTINUAR y guías se actualizan: ya no se solicita cargar ni volver a aceptar la inversión. El paso recomendado es el diagnóstico físico ESP32↔STM32 por G27/J7.2 y GND/J7.1, con fuente DALI y drivers apagados y cableado preparado sin alimentaciones. Se puede ejecutar Gateway_Debug autónomo, atendiendo la dificultad física del montaje para depurar. Dos consultas --peer del script existente deben devolver STM32 OK, reloj8000000 y contadores coherentes. La primera respuesta puede tener tx_frames=0 porque la muestra precede al envío.

Se aclara en la guía PA3 que las fuentes143–146 ya están en main3d2dfea y no hay que reaplicar los parches históricos. El build/carga reciente y el funcionamiento autónomo son posteriores a las notas antiguas de pendientes. El enlace PA3 físico todavía no se ejecutó en esta conversación; siguen después READY/ERROR, composición de KVT/transceiver serial y órdenes KNX hacia LED real. No se cambia firmware ni se ejecutan nuevas pruebas de software por este registro documental, tampoco se programa o publica Git.

## 151 — 2026-11-26 — USB ESP32 en COM6 confirmado; primer peer devuelve error de TX/eco

El usuario identifica su ESP32 enCOM6. El primer probe falla al importar serial; se indica instalar pyserial en ese Python. El siguiente falla al abrir COM6 con PermissionError13/WinError5. El usuario informa que Arduino estaba abierto y luego obtiene USB OK: SHB-ESP32/1;GPIO27;38400;8N1;OD. Se acredita el tramo PC↔ESP32 USB en esta sesión, sin regrabar la ESP32. No se atribuye la primera falta de dependencia ni el bloqueo del puerto al hardware del enlace.

La primera consulta --peer enCOM6 devuelve RuntimeError: Bridge reports: UART echo/TX error. Se revisa el main.py vigente: E2/causa3 agrupa UART.write corto, txdone que no completa en100ms o eco que no coincide/no se completa en su ventana. La salida recibida no permite identificar cuál ni ver los bytes. No se afirma que el STM32 no haya recibido nada, que haya respondido ni que haya daño de componentes.

Se consultan como referencias de investigación las fuentes oficiales de MicroPython v1.26.1 machine_pin.c/machine_uart.c y ESP-IDF5.4.2/5.5. No se identifica una causa confirmada ni se cambia el pinmux, baudrate, framing o temporización por suposición. No se modifica el firmware por este registro.

[Evidencia151](../tests/results/esp32-pa3-primer-intento-20261126.json). Próximo ensayo de aislamiento, aún no ejecutado: con todas las alimentaciones retiradas, separar G27 de J7.2 y alimentar solamente la ESP32 por USB; repetir --peer. Un timeout STM32 (causa4) indicaría que superó envío/eco local sin peer. Si conserva causa3, el fallo persiste sin la línea STM32 y se investigará el extremo ESP32. Mantener fuente DALI/drivers apagados; no se inicia servidor de debug ni se atribuye nueva validación KNX.

## 152 — 2026-11-26 — Archivos ESP32 verificados; corregido el ruteo Pin/UART y eco aislado aceptado

El usuario repite causa3 y duda de la versión instalada. Se prepara mpremote1.29.0 exclusivamente en build ignorado (sin instalación global) y se leen main.py y esp32_bridge_wire.py de COM6. Ambos coinciden byte por byte con las fuentes del repo previas a esta corrección: SHA256 main547e80d0b9db64bea974d60caefdb3350f679f08ffc111cdc1ad308d8ae046c9 y wire8f49323bb27e184f813a441f19470572b3649f87677720bd41171ced8590a475. Se guardan copias originales en build/esp32-device-inspection ignorado. La respuesta USB por sí sola no demostraba igualdad de todos los archivos; esta comparación sí verifica los dos concretos.

Se ejecutan pruebas temporales en RAM. El dispositivo informa MicroPython1.26.1, Generic ESP32 module with ESP32 y Pin.OPEN_DRAIN7. Una traza devuelve causa2 (línea ocupada) y GPIO27 bajo. Las lecturas de la matriz muestran señal198 después de UART y256 después de configurar Pin.OPEN_DRAIN; se confirma un defecto en la aplicación: Pin.init de salida llama gpio_output_enable, que selecciona GPIO normal y desconecta TX UART. Esto coincide con las fuentes primarias de MicroPython y ESP-IDF enlazadas en el reporte. No se atribuye daño físico ni se afirma que este defecto explique por sí solo toda condición de línea baja.

El usuario aclara que G27 todavía tenía un cable durante la repetición previamente interpretada como aislamiento. Se rectifica ese alcance: dicha repetición no acredita el resultado con el pin libre. Después confirma «Listo: solo USB, G27 libre». Solo entonces se prueba en RAM el main corregido: primero Pin.OPEN_DRAIN/PULL_UP/value1 y después UART2. Tres transacciones escriben15 bytes y reciben el mismo eco; GPIO27 queda1, matriz198 y open drain1. Las tres terminan E2/causa4 STM32 timeout, esperado sin peer. Los hooks de traza permanecen en RAM/build, no en el programa productivo.

Se agrega un doble de matriz GPIO que reproduce la pérdida de TX: falla deliberadamente contra el orden viejo y aprueba con el nuevo, tanto para respuesta simulada como timeout sin peer.29 pruebas Python raíz aprobadas. No se cambian baudrate38400, framing SB/KVT, ventanas de espera, identidad USB, wire.py ni código STM32.

Con respaldo y ensayo RAM aprobados se copia únicamente main.py corregido a la ESP32. Se verifican sus hashes en el dispositivo: main544bac23f23f2808fc4323462c81b74e992884a5acf5d6ad8b8f070897fa50c3 y wire8f49323bb27e184f813a441f19470572b3649f87677720bd41171ced8590a475. No se borra la Flash completa ni se reemplaza MicroPython. Después del reinicio, el probe USB devuelve identidad correcta y dos --peer normales con G27 libre devuelven STM32 timeout, sin error de eco. Esto acepta TX/eco local ESP32, no el enlace conectado a STM32.

[Reporte152 y trazas seleccionadas](../tests/results/esp32-uart-ruteo-corregido-20261126.json). README ESP32, guía PA3 y CONTINUAR actualizados. Próximo: retirar alimentaciones, reconectar G27→J7.2 y GND→J7.1, alimentar STM32 antes que ESP32 y pedir dos --peer con DALI apagado. Aceptar solamente con STM32 OK y contadores coherentes. READY/ERROR/KVT físico/KNX hacia LED siguen después. No se comitea ni publica Git en este incremento.

## 153 — 2026-11-26 — Dos timeouts conectados; captura solo muestra eco ESP32

Tras reconectar según la guía, el usuario devuelve dos consultas --peer enCOM6 con STM32 timeout. Confirma STM32 alimentada con BOOT0=0 y ejecución autónoma, alimentación directa de la placa sin ST-Link y última imagen Gateway_Debug. Informa reinicio. No se dispone de una lectura SWD de g_shb_pa3 ni de verificación del ELF en este punto; el nombre de configuración es confirmación del usuario.

Después del reinicio se ejecuta en RAM sobre la ESP32 una traza de diagnóstico sin modificar archivos persistentes ni detener/resetear la STM32. Dos solicitudes de15bytes escriben y reciben su eco exacto. GPIO27 se lee alto, selección TX198 y open drain1. Ambas devuelven causa4; no se reciben bytes adicionales durante la ventana normal250ms ni la observación posterior100ms. Esto conserva la aceptación local ESP32 pero no demuestra llegada a PA3, parseo STM32 o transmisión STM32. No se atribuye aún fallo a un componente o a un módulo concreto del firmware.

[Evidencia y bytes153](../tests/results/pa3-sin-respuesta-tras-reset-20261126.json). No se cambia firmware ni se modifica la alimentación. El usuario indicó dificultad para depurar mientras opera físicamente; el siguiente paso propuesto es revisar resistencias con todo apagado: cable GPIO27→J7.2 aproximadamente0Ω, GND ESP32→J7.1 aproximadamente0Ω y J7.2→PA3 del módulo aproximadamente1kΩ por R20. No confundir continuidad directa con el camino por resistor. Si las conexiones aprueban, una conexión SWD temporal permitirá leer g_shb_pa3 y comprobar si llegan bytes, se forman frames y se inicia TX. La consulta SWD requiere preparar ese montaje; no se inicia OpenOCD ni se supone un ST-Link conectado.

CONTINUAR actualizado. Fuente DALI y drivers permanecen apagados para esta etapa indicada. Medidas con multímetro, peer físico, READY/ERROR/KVT y órdenes KNX hacia LED siguen pendientes. No se comitea ni publica Git por este registro.

## 154 — 2026-11-26 — Caminos de cable y R20 medidos; preparar consulta SWD

El usuario informa «los de la esp32 dan6 ohms» y J7.2→A3 alrededor de1kΩ. Se registra aproximadamente6Ω en los dos caminos solicitados (G27/J7.2 y GND/J7.1), interpretando su plural; no se midieron por separado las puntas/contactos. La lectura1kΩ coincide con el resistor serie R20. Hay caminos conductores; no se declara validada la señal UART ni recibida una solicitud por STM32.

[Evidencia154](../tests/results/pa3-resistencias-camino-20261126.json). El siguiente dato necesario es g_shb_pa3: rx_bytes/rx_errors, rx_frames/invalid_frames y tx_frames/tx_errors/tx_busy, con estado RTOS/clock. Se prepara una lectura SWD puntual y comparación de Flash con el ELF, sin regrabar ni forzar READY. El ST-Link no está conectado según153; esa preparación física todavía debe realizarla el usuario.

Como la STM32 usa ahora alimentación de la carrier, el montaje de depuración propuesto conserva esa alimentación y agrega GND/SWDIO/SWCLK; no se conecta en paralelo la salida3,3/5V del ST-Link. Cambiar cables con todas las fuentes retiradas, dejar DALI/drivers apagados, iniciar MCU antes de ESP32. No se ha iniciado OpenOCD ni detenido/reprogramado el target en este incremento. No se cambia código, compila ni publica Git por estas lecturas.

## 155 — 2026-11-26 — SWD confirma Gateway_Debug; enlace PA3 responde con latencia superior a la ventana normal

El usuario prepara ST-Link y confirma que todo está conectado. OpenOCD detecta el Cortex-M3 y tensión de referencia3,2624V. Se verifica Flash contra Gateway_Debug: .isr_vector y .text matched. No se carga, borra ni reinicia la STM32. El perfil ST cierra el servidor al desconectar GDB; el primer intento verifica Flash pero pierde la segunda conexión. Se repite con un override temporal del evento gdb-detach, sin editar el perfil compartido. Las lecturas se hacen con detenciones puntuales y se reanuda la CPU; se cierra únicamente el OpenOCD propio.

Primera consulta normal: rx_bytes pasa0→14, rx_errors3→4, sin frame válido ni TX. El anillo conserva14bytes comenzando42; falta el53 inicial. Esto demuestra recepción parcial por PA3, pero no identifica FE/ORE/ruido, daño o causa eléctrica. El reloj informa8000000, las cuatro tareas avanzan y panic=0. Una captura posterior temporal en RAM ESP32 recibe una respuesta STM1 válida a secuencia201; la202 agota250ms. SWD registra ambos frames reconocidos y una TX completada en esa muestra; una lectura posterior llega a5frames RX/5TX con errores RX4 y TX0. ready_mask=3, resultados DALI1/1 y fallos0/0 son estado de firmware, no una nueva medición de alimentación del bus.

Para medir sin alterar Flash se amplía únicamente en RAM ESP32 la ventana250→2000ms. Tres consultas301/302/303 reciben respuestas0x82 con secuencia, nonce y CRC válidos:661,677 y591ms de duración total Bridge.exchange. Las respuestas informan reloj8000000, ready3, host_online0, rx_errors4, tx_errors0, rx_frames6/7/8 y tx_frames5/6/7 (muestra anterior a completar su propia TX). Hay evidencia física bidireccional, pero no aceptación del contrato normal250ms. No se usa ampliar permanentemente el timeout como corrección de la causa: queda perfilar recepción→servicio→TX y explicar el primer error.

Advertencias conservadas: mpremote run deja REPL al terminar la prueba RAM; dos probes enviados en ese estado reciben su propio op2 y fallan Unexpected reply0x2. Se reinicia únicamente ESP32 para volver a main.py guardado; los probes normales vuelven a timeout STM32. Un breakpoint hardware temporal en la rama de error UART no se activa en su ventana acotada; no capturó subtipo y ese ensayo no valida temporización. GDB inicialmente muestra PC0/backtrace no disponible mientras OpenOCD informa PC válido en Flash y los contadores avanzan; no se concluye salto a0. Tras la prueba ampliada se restaura nuevamente main.py mediante reinicio solo de ESP32. No se modifican archivos persistentes de ESP32 ni firmware STM32 en este incremento.

[Reporte155 con respuestas y límites](../tests/results/pa3-swd-latencia-20261126.json); logs de diagnóstico quedan en build/pa3-swd-inspection ignorado. Próximo: localizar latencia, cerrar recuperación de recepción y obtener dos --peer ordinarios STM32 OK con el contrato definitivo. READY/ERROR/KVT y KNX hacia LED siguen pendientes. Se actualiza continuidad/guía; no se compila ni repiten regresiones por este cambio documental, no se comitea ni publica Git.

## 156 — 2026-11-26 — Corregida inanición de PA3 por diagnóstico de pilas; timeout normal aceptado en placa

El usuario pide localizar y corregir la demora155, con pruebas y bitácora. Antes de editar se verifica nuevamente .text matched contra Gateway_Debug y se toman12 muestras SWD:6 caen en prvTaskCheckFreeStackSpace dentro de Task_DALI, el resto en Task_Gateway/PendSV. Las iteraciones pasan de {125258,199178,1071898,199034} a {125691,200293,1077470,200149}; Inputs/KNX reciben menos servicio que Gateway. No son un perfil estadístico de utilización, porque detener por SWD perturba tiempos. La lectura calificada de host_pa3.c evita confundir su tx_started estático con el de otra unidad; último parseo699080→TX699150,70 ticks. Se conserva el registro155 de tiempos completos 661/677/591 ms.

Causa identificada y corregida en aplicación: el bucle de Task_DALI, prioridad 3, ejecutaba uxTaskGetStackHighWaterMark para las cuatro pilas en cada vuelta a8 MHz. Ese recorrido lineal del patrón libre consumía CPU de prioridad alta y demoraba el servicio de Inputs/KNX, prioridad 2. Se retira del bucle DALI y se habilita configUSE_IDLE_HOOK=1. vApplicationIdleHook toma una sola pila cada 250 ms, rotando cuatro; es preemptible por todas las tareas de aplicación, no bloquea ni acumula recuperaciones al faltar idle. Las cuatro tareas, prioridades, stacks, colas, baud38400, espera mínima de 10 ms, watchdog TX de 80 ms y timeout ESP32 de 250 ms se conservan. No se modifican código de proveedores, .ioc, cableado, mapping ni funciones DALI.

Pruebas nuevas en test_tasks.c ejecutan el wrapper DALI real bajo contrapresión para exigir cero escaneos allí; comprueban ejecución fuera de sección crítica, cadencia, rotación, llamadas repetidas de idle, salto sin ráfaga y wrap uint32. test_irq_priority.c comprueba que la configuración real habilita el callback. Se reintroduce temporalmente el recorrido viejo: la regresión falla en stack_calls==0. Se restaura el archivo byte a byte mediante finally y se repite la suite completa:147 de framing, 53285 de núcleo, 44 de ejecutor, 453 de PA3, 51 de configuración/NVIC, 2065 de PHY y 80481 de tareas, aprobados. Los dobles no prueban scheduler ARM ni niveles eléctricos. El primer test preparado antes del callback falló al compilar por su ausencia; el fallo conductual posterior citado es el que demuestra detección del recorrido viejo.

CubeIDE Gateway_Debug:0 errores/0 advertencias; validación de memoria y ausencia de heap aprobada después de proporcionar ARM_GCC_BIN al verificador. Primer build compiló pero no pudo completar ese postchequeo por variable ausente; se conserva esa limitación y se repitió correctamente. Flash 20424 B, RAM reservada 13328 B, libre 7152 B; callback idle enlazado. Se respalda el ELF previo en build ignorado y se carga el nuevo por ST-Link, con Verified OK y reset de arranque. OpenOCD informa relleno de borrado0x08004fcc..0x08004fff; no es un error de verificación. SHA del ELF093baffa450e501f9cc3af97bb9c965d5ac099a52b09f4e0e7147fda6249bb4d.

Validación física con el main.py normal guardado de ESP32, sin ampliación RAM: dos --peer ordinarios pasan; 20 consultas consecutivas en una conexión USB pasan con secuencia/nonce/CRC/estado válidos,82,105–100,941ms ida/vuelta PC, media 88,060 ms. Se reinicia únicamente ESP32 y otros dos --peer ordinarios pasan. El timeout continúa en 250 ms y no se cambian archivos ESP32. Los tiempos PC incluyen USB/transporte; no se presentan como latencia aislada de STM32 ni una comparación de idénticos límites con155.

Verificación SWD posterior:  .isr_vector/.text matched, reloj 8000000, cuatro tareas avanzando {109766,109694,109768,108668}→{110705,110633,110707,109608}, panic=0, colas llenas0, stack libre {162,222,258,384} palabras; timestamp/índice del diagnóstico idle avanzan. PA3 termina360 bytes, 24 frames RX y 24 TX, errores RX/TX/invalid=0 y tx_busy=0. Último parseo80339→TX80349:10 ticks. ready_mask=3, host_online=0 y ambos perfiles DALI en resultado1/fallos0; no se movieron switches/pote ni se acredita nueva medición óptica/térmica. El error RX previo155 no reaparece en estos 24 intercambios; su subtipo original sigue sin capturarse. La CPU queda ejecutando y se cierra el OpenOCD propio.

[Reporte156, tiempos individuales, hashes y límites](../tests/results/pa3-latencia-corregida-20261126.json). Se actualizan continuidad, guía PA3, RTOS y README ESP32. El diagnóstico físico PA3 con timeout normal queda aceptado para estos ensayos; READY/ERROR, KVT y KNX hacia LED siguen pendientes. No se comitea ni publica Git por este pedido.

## 157 — 2026-11-26 — READY/ERROR y KVT integrados; switching A/B físico aprobado, dimming ETS pendiente

Por pedido del usuario se cierra B1 mediante [ADR0007](../docs/decisions/0007-ready-error-kvt-pa3.md), con fixtures C/Python comunes. No se modifica el framing KVT v1 ni TP completo. Los tipos reservados04/05 reciben el perfil1: HELLO, QUERY, READY, ACTIVATE, CLOSE y ERROR con causa/certidumbre/SEQ de referencia. SB03/83 transporta un KVT por solicitud y STATUS más un TX_REQ/ERROR por respuesta. Epoch32 y SEQ32 creciente acompañan cada intercambio; lease3000ms, sin reintentos, replay o reconexión de aplicación. Se conservan op02 diagnóstico, UART38400/OD, espera10ms, watchdog80ms y timeout ESP32 de250ms.

STM32: nuevo host_control.c/h, buzón de un frame por sentido, control de formato/sesión/secuencia, cierre ante fault/lease, purga de contexto y separación READY/ACTIVATE. Task_DALI publica resultados de primer intento por equipo (done/failed); READY puede ser degradado y no significa lámparas sanas. Board/Task_KNX conectan el transporte; Gateway conserva mapping y prioridad local. El buffer DMA PA3 admite79bytes de sobre; el perfil máximo utiliza75. No se cambian hardware, .ioc, código proveedor, TIM1/TIM2 ni PA2. Se conserva el diagnóstico idle156.

PC: host_control.py codifica control, serial_gateway.py compone HostSession y KnxTransceiver existentes con colas8/1, y esp32_transport.py serializa RPC USB en worker acotado, correlaciona SB y no reintenta. La cancelación espera el resultado del worker antes de reutilizar/cerrar puerto. Se descarta RX de sincronización y se obtiene la IA efectiva del túnel; no se interpreta GA/DPT/DALI en PC o ESP32. El módulo ESP32 solo añade reenvío opaco03/83. Se fija pyserial3.5 en requirements y se instala en la venv manteniendo XKNX3.20.0.

Pruebas: nativas147framing,53285núcleo,44ejecutor,143control,537PA3,51NVIC/config,2065PHY y80482tareas, aprobadas. El test de backend cubre la respuesta de750palabras DMA y cierre de sesión ante error DMA; control cubre vectores compartidos, READY previo, ACTIVATE, corrupción, repetición, época distinta, buzón lleno, lease/wrap y ERROR sin bucle. Suite KNX219tests OK (9,598s); raíz32tests OK (0,388s), incluidos SB op03, respuesta máxima USB, escritura parcial y cancelación de thread. Se ejecutó inicialmente la suite desde raíz incorrectamente y fallaron imports; se corrigió cwd. Una aplicación de patch con cwd incorrecto tampoco cambió archivos y se repitió correctamente. No se presentan esos intentos como pruebas aprobadas.

CubeIDE Gateway_Debug:0errores/0advertencias, Flash22044B, RAM reservada14736B, libre5744B, sin heap. Se respaldan64KiB de Flash en build ignorado, se programa y verifica con OpenOCD Verified OK y reset. Aviso de relleno de borrado0x08005620..0x080057ff conservado. ELF SHA e7366d3fbed7fea9e9e7b8590d5eee609f683c199dee87f6582d8f5483f4e4ee. Main ESP32 se respalda, carga y compara por lectura: SHA5df100d363cf847c21a57064b2863b9e8fc106dcd2d2b973c09e8838557b3430; wire y MicroPython no cambian.

Primer ensayo real PC: CONNECTING inicial se interpretaba como desconexión, cerrando la compuerta antes de enviar aplicación. Se corrige con seguimiento de conexión previamente establecida y se agrega regresión CONNECTING→CONNECTED. Repetición: READY real, túnel1.0.255, done3/failed0,55intercambios en5s sin generar órdenes. El usuario prepara KNX Virtual/ETS y switches sin selección. Durante una sesión acotada se registran1844intercambios,17RX al sink y94TX aceptados/93OK; hubo un TX sin confirmar al cierre,1confirmación ignorada y2errores locales. Se conserva esa incertidumbre y no se cuenta como éxito. No equivalen esos contadores por sí solos a actuación DALI.

El usuario informa «Prender y apagar funciona en ambos, subir y bajar brillo no»: switching independiente A/B aceptado visualmente; dimming completo no aceptado. A petición posterior se deja el puente sin --seconds (indefinido). Se habilita captura KVT opaca con --trace-file y se reinicia brevemente para diagnosticar. En A se capturan GA0/0/14 con0D/08/05/00, incluidos holds de varios segundos. La repetición tampoco satisface visualmente al usuario.

La captura confirma que el demo solicita pasos6,25% (StepCode5), que el dominio existente ejecuta en250ms al tener4s de recorrido completo. Lectura SWD en vivo, sin halt/reset, muestra ambos canales disponibles, selecciones0 y A target=sent=observed216; última rampa duration250ms. El dump no es atómico ni sustituye medición óptica. El formato DPT3.007 de [KNX Association](https://support.knx.org/hc/nl/article_attachments/15392631105682) define StepCode1 para100% y0 paraBreak. Se conserva semántica en firmware; para recorrer todo mientras se mantiene corresponde ajustar el paso de D4 CH4/CH5 a100% y descargar. Las dos llamadas del control de aplicaciones para abrir ETS (catálogo y exe existente) no expusieron ventana; se pide al usuario abrir ETS/proyecto. Configuración y repetición de dimming siguen pendientes.

[Reporte157 con límites, hashes y estado del puente](../tests/results/ready-kvt-integracion-20261126.json). El puente queda activo por orden explícita del usuario, con epoch1151308536 y captura en build/ready-kvt/dimming-trace.jsonl. No ejecutar otro dueño de COM6. Contrato y transporte están implementados; READY y switching físico probados; no declarar dimming completo ni campaña física de recuperación cerrados. No se comitea ni pushea por este pedido.

## 158 — 2026-11-26 — ETS sin opción100%; perfil mantenido explícito y dimming A/B aceptado

Se continúa157 tras el reporte visual de falta de regulación. La traza confirma0D/08/05/00 hacia GA0/0/14 y la rampa finita250ms del núcleo. El usuario abre ETS tras fallar el inicio automático de la habilidad computer-use; se identifica la ventana real ETS6N.exe. Se inspecciona D4→Parameters→CH4→Config: Function=Dimming -1bit feedback (black/red), Dimming Steps=16. El desplegable solo ofrece8/16/32/64. La propuesta anterior de100% no está disponible en este producto y se descarta. Se cierra el desplegable con Escape, se conserva16 y no se descarga ni cambia parámetros/GAs. Se cerró únicamente el panel de Group Monitor para ampliar la vista. La herramienta tuvo desfase de escala y capturas de ventana frontal: se reobservó/activó el target antes de actuar; no se automatizaron otras apps, autenticación ni seguridad.

Se adopta [ADR0008](../docs/decisions/0008-dimming-mantenido-knx-virtual.md) para el comportamiento que el usuario había acordado: hold sube/baja, release detiene y recorrido lógico completo4s. `bench_mapping.h` define SHB_KNX_VIRTUAL_HOLD_DIMMING=1. Solo Task_Gateway aplica la política: step no cero inicia dirección hacia el extremo,00/08 paran; la API pura shb_gateway_relative sigue ejecutando los pasos finitos originales. Flag0 selecciona ese comportamiento para otro perfil. El telegrama recibido, DPT, mapping, PC y ESP32 permanecen intactos. No se presenta esto como equivalencia universal entre6,25% y100%, sino como modo mantenido explícito de este receptor del banco. La rampa queda acotada aunque se pierda STOP, bajar no apaga y el control local/cierre host conservan prioridad/cancelación.

Se agregan regresiones a los cuerpos reales de tareas para ambos canales:0D sigue moviendo después de1200ms,08 congela,05 baja,00 congela y el extremo se alcanza al terminar el máximo4s. También se compila/ejecuta el mismo banco con flag0 y se verifica la distancia finita. Se refuerzan dos casos de recuperación del perfil007: restaurar READY/config tras perderlos no reabre una sesión previamente activa; ERROR válido o inválido, incluso con sesión ya cerrada, devuelve solo STATUS para evitar bucles ERROR↔ERROR.

Pruebas nativas del perfil mantenido:147framing,53285núcleo,44ejecutor,148control,537PA3,51config/NVIC,2065PHY y230199tareas, todas OK. Variante finita flag0: mismas suites y295254comprobaciones de tareas, OK; evidencia separada en build/ready-kvt/native-finite-profile.json.219tests Python KNX OK (7,821s) y32raíz OK (0,219s) en la versión con captura. El modo finito del núcleo sigue comprobando los16valores DPT y0D finito250ms. Los dobles no simulan el scheduler ARM ni niveles ópticos.

CubeIDE Gateway_Debug recompilado:0errores/0advertencias, Flash22204B, RAM reservada14736B, libre5744B y sin heap. Se guarda respaldo64KiB de157, se carga el nuevo ELF, Verified OK y reset; aviso de relleno0x080056c0..0x080057ff conservado. ELF SHA a063b975743cc12960470b6866eed596ffe20a7dab384109d9e3ab7ec4d0287f. No se vuelve a modificar ESP32. El puente se reabre sin --seconds con traza opaca: READY epoch1598187383, túnel1.0.255, done3/failed0.

Lectura SWD no atómica en vivo, sin halt/reset ni cerrar COM6: cuatro iteraciones {90745,88025,90753,83328}, colas llenas0, stack libre {156,172,252,384} palabras, ready3, host_online1, epoch correcto, fallos DALI0/0 y panic0. PA3:886RX/886TX de sobre, errores RX/TX/invalid0 y tx_busy0 en esa muestra. A había iniciado una rampa hasta6400 con duración3619ms desde su posición intermedia; snapshot A target/sent/observed0 tras OFF, B149 tras ON. Esa muestra precede la confirmación final y no es por sí sola un ensayo óptico de ambos movimientos.

Se pide repetir hold/release en A y B; el usuario responde «Sí, funciona en ambas» a la pregunta explícita sobre subir/bajar y parar al soltar. Quedan aceptados switching independiente157 y dimming mantenido/STOP158 por observación del usuario. El puente queda abierto indefinidamente por su pedido, COM6 ocupado, sesión de ejecución1380 y captura build/ready-kvt/hold-trace.jsonl. No abrir otro dueño del puerto. Detenerlo después solo cuando el usuario lo solicite o sea necesario para trabajo autorizado, y reabrirlo al terminar ese mantenimiento.

[Reporte158 con hashes, límites y estado activo](../tests/results/knx-dimming-mantenido-20261126.json). Se actualizan continuidad, contexto maestro, guías y ADRs. No se declara terminada la campaña física de resets/desconexiones/lease/fallos DALI, ni certificación óptica/térmica o interoperabilidad universal. No se comitea ni pushea: no fue pedido en este incremento.

Verificación final de traza158: comandos capturados en GAs2/6/7/14, feedback en3 (195frames) y8 (178frames), y373confirmaciones TX_CON00 en la instantánea analizada. El archivo continúa creciendo porque el puente sigue activo; no se toma como captura completa ni se confunde confirmación KNX con medida óptica. Hashes de fuentes/ELF, enlaces de guías/ADRs y git diff --check verificados.
