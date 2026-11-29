# SmartHome Bridge / SHBRIDGE V1.0 — Contexto maestro para Codex

> **Actualización158:** READY/ERROR y transporte KVT físico implementados; usuario acepta switching A/B y dimming mantenido/STOP. [ADR0007](../../../docs/decisions/0007-ready-error-kvt-pa3.md), [ADR0008](../../../docs/decisions/0008-dimming-mantenido-knx-virtual.md), [reporte158](../../../tests/results/knx-dimming-mantenido-20261126.json). D4 ETS solo ofrece8/16/32/64; se conserva16 y se habilita una política mantenida explícita en el receptor, no una modificación universal de DPT. El modo finito permanece. Puente COM6 abierto indefinidamente por petición del usuario. La propuesta157 de cambiar ETS a100% se descarta por no existir esa opción.

> **Actualización157,26/11/2026:** se cierra el perfil READY/ERROR mediante [ADR0007](../../../docs/decisions/0007-ready-error-kvt-pa3.md) y se integra KVT físico ESP32/PA3. Python sigue siendo transceiver/transportador, STM32 interpreta y actúa. Switching A/B visual confirmado; dimming completo pendiente de configurar en ETS paso100% (el demo envía6,25%). [Guía](../../../docs/firmware/knx-virtual-serial.md), [evidencia](../../../tests/results/ready-kvt-integracion-20261126.json). Estados históricos reservados/pendientes de TYPE04/05 no reemplazan este contrato.

> **Cierre147 — 25/11/2026:** USB del ESP32 WROOM-32 confirmado por identidad.
> Gateway_Debug se cargó y, tras corregir el perfil NVIC por máscara medida0xE0,
> el usuario informó panic=0 y cuatro tareas ejecutadas. El diagnóstico PA3 está
> implementado y probado en software, sin consulta física --peer todavía.
> Por falta de tiempo se posterga la última prueba para el26/11. READY/ERROR,
> transporte KVT físico y KNX hacia LED siguen pendientes. El perfil de3 bits
> corresponde al módulo medido; no identifica por sí solo su fabricante/modelo.
> Ver [cierre](../../../docs/reports/cierre-sesion-20261125.md) y [CONTINUAR](../../../CONTINUAR.md).

> **Actualización de cierre142 — 24/11/2026:** entrega conjunta con selección/retención local y pote progresivo; J1/PA0→B1 y J2/PA1→A0 por montaje. Mapping ETS confirmado: A CH4=2/14/3 y B CH5=6/7/8 bajo0/0. Gateway_Debug integra cuatro tareas FreeRTOS estáticas, ADC y ejecutor DALI, con builds y pruebas de software aprobados. El target principal y la inversión aún necesitan ensayo en placa; PA3/ESP32 y READY/ERROR permanecen offline. [Cierre vigente](../../../docs/reports/cierre-sesion-20261124.md), [guía RTOS](../../../docs/firmware/rtos-principal.md) y [CONTINUAR](../../../CONTINUAR.md) prevalecen para el estado actual. Los apartados históricos conservan su alcance temporal.

> **Actualización de cierre 2026-11-11:** banco P3 físico independiente en el proyecto CubeIDE existente, con OpenOCD externo y GDB Hardware Debugging. Un LCM-40DA, LED desconectado: scan, negativos/recuperación, asignación 0→1→0 y respuesta tras cortes aprobados por salidas del usuario; A queda en 0. RX secuencial TIM2 CH3 corrige capturas duales duplicadas. Ver [cierre](../../../docs/reports/cierre-sesion-20261111.md), [resultados](../../../tests/results/P3-UN-DRIVER-20261111.md) y bitácora 028 en adelante. B y coexistencia pendientes; osciloscopio reservado al compañero; iluminación/térmica y gateway V1/UART/B1 no validados por este banco. La arquitectura Python/KVT no cambió. La publicación de este cierre se solicita a main; los apartados anteriores conservan su alcance histórico.

> **Publicación conjunta 2026-11-09:** la entrega posterior a b805659 incorpora los cambios de KNX pendientes: TX ON/OFF, registros de banco, modelo HostSession y composición protegida optativa en memoria. Suite: 205 pruebas más 6 vectores documentales, aprobados antes del commit; ver bitácora 027. Las notas anteriores de cambios locales/pendientes conservan su alcance histórico. El contrato binario READY/ERROR, UART y STM32/DALI físicos siguen pendientes.

> **Actualización posterior 2026-11-09 — sesión compuesta:** MemoryHostLink admite session_guard optativo, exige ACTIVE antes de abrir bytes y protege ambos sentidos/contexto/cierre; ver [HOST_SESSION.md](HOST_SESSION.md) y bitácora 026. Suite local: 205 pruebas, OK (25 nuevas de composición). Control READY simulado/fuera de banda; B1 binario y UART/MCU pendientes. Los scripts directos y el enlace sin guard conservan su modo anterior sin esta compuerta. La nota anterior describe el incremento previo del modelo aislado.

> **Actualización 2026-11-09 — sesión host lógica:** `host_session.py` implementa estados y compuerta READY con correlación local, timeout absoluto y recuperación; ver [HOST_SESSION.md](HOST_SESSION.md) y bitácora 025. Suite local: 180 pruebas, OK (24 nuevas). No codifica STATUS/ERROR ni está conectado al enlace/ensayos actuales. El contrato binario B1 de la arquitectura sigue abierto; no se acredita UART/MCU ni protección READY real instalada.

> **Actualización 2026-11-05:** entradas 017–021 de la bitácora y [registro experimental](validation/2026-11-05-main-130f46f/RESULTADOS.md). En main 130f46f se observaron RX ON/OFF de D4 CH4, TX feedback ON con TX_CON SEQ=2A/status=00 y recepción D4/AL en Tracer. El script manual ahora admite `--state off`, conserva ON por defecto y envía un solo vector de STM32 simulada por sesión; OFF ejecutado con TX_CON SEQ=2A/status=00 y apagado del feedback de D4 informado por el usuario; sin cambios advertidos en D7. La captura de Tracer OFF sigue pendiente. La suite local ampliada pasó 156 pruebas, incluyendo OFF y rechazo de una confirmación ON para una solicitud OFF. Los apartados históricos siguientes conservan su alcance temporal. UART, STM32/DALI físicos y READY siguen pendientes.

> **Avances desde el 22 de octubre de 2026:** consultar [BITACORA.md](BITACORA.md), entradas 008–010. La interfaz se incorporó al repositorio de hardware/firmware, con fuentes y pruebas conservadas; 154 pruebas volvieron a pasar desde esa copia. Ver ADR 0003 en `docs/decisions/` del repositorio. Están implementados KVT con parser incremental, `knx_tp.py`, transceiver RX/TX y `host_link.py` con lecturas/buffers acotados, polling, sesiones nuevas y FIFO TX limitada: 154 pruebas de software aprobadas. Los rechazos son eventos locales Python, sin nuevos formatos KVT. Tras resultados TX inciertos se exige recuperar la conexión; persiste la ambigüedad de duplicados tardíos idénticos. Faltan validación real KNX Virtual, contrato de errores hacia STM32 y UART física. Los resultados históricos conservan su alcance original; las propuestas y árboles siguientes describen el estado histórico.

> **Documento de referencia para continuar el desarrollo.**  
> **Actualización del contexto:** 22 de octubre de 2026.  
> **Último ensayo documentado en la conversación:** `KNX_TX_REQ → L_Data.req → L_Data.con → KVT KNX_TX_CON`, exitoso.  
> **Ámbito:** gateway KNX ↔ DALI; KNX simulado en PC mediante KNX Virtual, interfaz/transceiver virtual Python, futura comunicación UART con STM32, y red DALI física.  
> **Regla de interpretación:** lo señalado como **VALIDADO** se probó mediante salidas de consola, KNX Virtual, ETS o el Telegram Tracer. Lo señalado como **DISEÑADO/ACORDADO** es una decisión de arquitectura todavía no necesariamente implementada de extremo a extremo. Lo señalado como **PENDIENTE** no se debe presentar como resuelto.

---

## 0. INSTRUCCIONES OPERATIVAS PARA CODEX — LEER PRIMERO

Este documento recoge decisiones técnicas tomadas mediante una larga secuencia de diseño, experimentación y depuración. No es una propuesta genérica: establece **qué estamos construyendo**, **qué decisiones no deben cambiarse sin discusión**, **qué se probó de verdad** y **qué debe hacerse a continuación**.

**Al empezar a trabajar en el repositorio:**

1. Inspeccionar primero el árbol de archivos y los archivos existentes. El árbol documentado aquí proviene de la conversación; **no equivale a una inspección actual del repositorio**, por lo que algunos scripts pueden haber sido movidos, renombrados o modificados.
2. Leer `host_protocol.py` y los scripts de prueba existentes **antes** de refactorizar. Mantener las firmas y el formato binario efectivamente usados salvo decisión explícita.
3. Respetar la separación de responsabilidades: **Python = interfaz KNX/transceiver virtual y transporte**; **STM32 = parsing KNX, DPT, lógica de aplicación, mapeo KNX↔DALI y control DALI**.
4. **No implementar en Python el mapeo semántico de KNX a DALI**, ni hacer que Python determine qué actuador DALI se controla a partir de `0/0/2`. Las funciones que generan mensajes ON/OFF concretos en Python fueron herramientas temporales para **simular** la STM32.
5. Conservar **KNX TP lógico completo como payload** de `KVT KNX_RX_IND` y `KVT KNX_TX_REQ`, incluido el check byte KNX TP. No sustituir silenciosamente por JSON, ASCII, valores booleanos, ni telegramas cEMI completos.
6. Mantener, por ahora, la topología de prueba: **`0/0/2` = comando ON/OFF**, **`0/0/3` = feedback ON/OFF**. Estos valores **no** son los de los primeros experimentos (`0/0/1`).
7. Considerar experimental y no definitivo el uso de `CEMIHandler.handle_raw_cemi` mediante *monkey patch*. Encapsularlo y documentar el acoplamiento con **XKNX 3.20.0**.
8. No introducir características nuevas (dimming, UI, múltiples luminarias, UART física, firmware) mientras se esté corrigiendo/refactorizando el bloque de transporte inicial, salvo pedido explícito.
9. Al modificar código: explicar qué cambia, por qué, cómo probarlo y qué salida se espera. Preferir cambios incrementales y verificables, con pruebas pequeñas y deterministas.
10. No asegurar compatibilidad con todos los telegramas KNX TP, tramas extendidas, cEMI con *Additional Information*, ni todos los comportamientos de un transceiver TP-UART comercial: **solo está demostrada la ruta de tramas estándar simples descrita aquí**.
11. **No afirmar que la confirmación `L_Data.con` demuestra ejecución de aplicación DALI o entrega/actuación en un receptor**. Es una confirmación local/de enlace de la interfaz KNX; la respuesta visual de D4 y el Telegram Tracer fueron verificaciones adicionales independientes.
12. Diferenciar claramente **datos observados** de **suposiciones para el futuro**. Si los archivos del repositorio contradicen este documento, mostrar la diferencia y pedir al usuario decidir antes de reemplazar una decisión funcional.

**Objetivo inmediato sugerido:** organizar y probar como módulos reutilizables lo que ya funcionó por separado: `host_protocol.py`, funciones puras `cEMI ↔ TP`, receptor KNX y emisor con `L_Data.con → TX_CON`; luego integrar una capa de transporte de bytes preparada para UART. **No empezar implementando el parser KNX/DALI dentro de Python.**

---

## 1. Identidad, objetivo y alcance del proyecto

### 1.1 ¿Qué es SmartHome Bridge?

**SmartHome Bridge**, también denominado **SHBRIDGE V1.0**, es un prototipo académico/de laboratorio de un **gateway bidireccional KNX ↔ DALI**. La meta no es simplemente hacer que un botón en pantalla encienda una luz; es demostrar una arquitectura con interfaz KNX, interpretación de telegramas, mapeo entre funciones KNX y recursos DALI, generación de órdenes DALI y publicación de estados de retorno en KNX.

La red KNX del prototipo **no es un bus físico KNX TP1**. Se representa con **KNX Virtual**, configurado mediante **ETS6 Demo**. Una aplicación **Python** en PC accede a KNX Virtual por **KNXnet/IP Tunneling**, convierte entre cEMI y una representación lógica de telegramas KNX TP y los transportará por **UART**, encapsulados en un protocolo host binario propio, a una **STM32**. La STM32 será el gateway auténtico que interpreta KNX, aplica el mapping y opera la interfaz DALI física.

### 1.2 Resultado funcional que se busca demostrar

Caso mínimo de switching:

```text
                      SENTIDO COMANDO

D4 CH4 (KNX Virtual)
    │ pulsación ON/OFF
    ▼
GA 0/0/2  —  GroupValueWrite(1/0)
    │
    ▼
KNXnet/IP Tunneling
    │
    ▼
Python — Virtual KNX Transceiver
    │ cEMI → trama KNX TP
    │ KVT KNX_RX_IND
    ▼
UART hacia STM32 (todavía no integrado físicamente)
    │
    ▼
STM32 — parser KNX + DPT + mapping
    │
    ▼
Control del equipo/luminaria DALI elegida
```

Caso de retorno:

```text
                      SENTIDO ESTADO

Cambio / lectura de estado del dispositivo DALI
    │
    ▼
STM32
    │ construye KNX GroupValueWrite de estado
    │ trama KNX TP → KVT KNX_TX_REQ
    ▼
Python — Virtual KNX Transceiver
    │ KVT → TP → cEMI L_Data.req
    ▼
KNXnet/IP Tunneling → KNX Virtual
    │
    ▼
GA 0/0/3  —  GroupValueWrite(1/0)
    │
    ▼
D4 CH4 Feedback — visualización de estado
```

La publicación de estado por `0/0/3` **ya fue validada desde una STM32 simulada en Python**, pero la recepción/lectura de estado real de DALI y el transporte por UART todavía son tareas diferentes, no demostradas mediante ese ensayo.

### 1.3 Objetivos de ingeniería

- Preservar una frontera clara entre **acceso al bus KNX** y **lógica del gateway**.
- Poder demostrar el flujo KNX → DALI y DALI → KNX sin un transceiver KNX TP1 físico.
- Diseñar un protocolo host UART robusto, binario, con *framing*, longitud, tipo de mensaje, secuencia y CRC.
- Validar por etapas y conservar pruebas reproducibles.
- Mantener el proyecto preparado para migrar de STM32 simulada a firmware físico.
- Agregar posteriormente funciones como dimming, más canales y visualización de estado, sin distorsionar la arquitectura.

### 1.4 Lo que NO es este sistema

- Python **no es** el gateway DALI en sí.
- KNX Virtual **no es** una red TP1 eléctrica real.
- cEMI **no es** la sucesión exacta de señales/timing que existe en el par trenzado TP1.
- KVT **no es** un protocolo oficial KNX ni el protocolo de un chip transceiver comercial; es un protocolo host **propio** del proyecto.
- La UI de escritorio, si se desarrolla, **no** reemplaza a KNX ni actúa como origen principal de órdenes.
- La demostración actual de switching + feedback en KNX Virtual **no** prueba que un balasto DALI físico esté recibiendo órdenes a través de esta cadena completa.

---

## 2. Sistema físico y contexto de la PCB

### 2.1 Hardware asociado al proyecto

**Contexto histórico del hardware** (derivado de las discusiones del proyecto; verificar esquemático y PCB antes de programar pines o periféricos):

| Elemento | Contexto conocido | Estado / precaución |
|---|---|---|
| MCU | **STM32F103C8T6**, placa tipo **Bluepill** | Es el MCU previsto para la lógica del gateway. Verificar versión real, relojes, boot, pines y conexiones. |
| Interfaz DALI | Circuito/PHY de interfaz DALI diseñado en la PCB | Se ensayó en trabajos previos la modulación de una señal cuadrada del canal DALI; **no confundir esto con la validación completa de un balasto DALI y del firmware integrado**. |
| Aislamiento | **ISOM8110** mencionado en el circuito DALI | Confirmar implementación, alimentación, niveles y sentido de señales contra los archivos KiCad reales. |
| Conector | **Micro-USB Molex** mencionado en la placa | No inferir que implica USB nativo de datos o un UART-USB integrado. Verificar esquemático. |
| Entradas locales | Opciones mediante jumpers: switch, potenciómetro o señal acondicionada | Son entradas de la STM32; su lógica corresponde al firmware, no al transceiver Python. |
| KNX | Simulado mediante KNX Virtual + Python, con UART de **3,3 V** hacia MCU como interfaz digital prevista | **No** existe transceiver físico KNX TP1 en esta arquitectura de laboratorio. |
| PCB | SHBRIDGE V1.0, aproximadamente **121 × 95 mm**, **1,6 mm**, **1 oz**, fabricación de **5 placas** en JLCPCB, máscara verde | Datos de fabricación históricos, no sustituyen revisión eléctrica. |

En septiembre de 2026 se habló de una PCB en estado **«fabricable V1 laboratorio»** y de pruebas de la modulación DALI. Esto no equivale a certificar el sistema, su EMC, ni declarar funcional el firmware KNX↔DALI integrado. Cualquier afirmación sobre hardware realmente montado o medido debe verificarse con el estado actual del proyecto.

### 2.2 Comportamiento de entradas locales

La placa ofrece fuentes locales de control. Una entrada física puede producir directamente una acción DALI por decisión de la STM32; si cambia el estado del sistema, la STM32 también puede **publicar** un telegrama KNX de estado, por ejemplo a `0/0/3`.

```text
Switch / potenciómetro / entrada analógica
              │
              ▼
            STM32
              ├── lógica local → DALI
              └── publicación de estado → KNX TP → KVT → Python → KNX Virtual
```

Estos controles locales no contradicen la regla de **UI de escritorio solo lectura**: son dispositivos físicos del gateway, no botones artificiales introducidos en Python.

### 2.3 Decisiones DALI todavía NO resueltas por la etapa Python

La selección de short addresses DALI, el commissioning, la gestión de fallas, los niveles de dimming, las curvas, las escenas, las órdenes y la verificación del estado real pertenecen a otra capa. Se mencionó como primer caso **encender/apagar un balasto** y se propuso ilustrativamente una luminaria **DALI SA0**, pero **no tomar SA0 como mapeo final comprometido** sin validar la configuración y la implementación en STM32.

---

## 3. Modelo conceptual KNX que debe respetarse

### 3.1 KNX es distribuido

Los dispositivos KNX se parametrizan mediante **ETS** y luego interactúan en el bus por telegramas. ETS **no** es un controlador central que deba permanecer ejecutándose para que funcionen los objetos de comunicación. Los emisores publican mensajes hacia direcciones de grupo que pueden tener uno o más consumidores.

### 3.2 Individual Address vs. Group Address

- **Individual Address (IA):** identifica un participante del sistema KNX. Ejemplo: **`1.0.1`** identifica a D4 (KliX) en nuestra configuración. **`1.0.255`** es la dirección observada para la interfaz tunneling usada por XKNX.
- **Group Address (GA):** identifica una **función de comunicación**, no necesariamente un dispositivo. Ejemplo: `0/0/2` = orden de switching para el gateway; `0/0/3` = estado de ese canal.

La analogía *publish/subscribe* sirve como modelo mental, aunque no reemplaza los detalles específicos de KNX, sus flags de objetos y sus operaciones.

### 3.3 Group Objects, flags y DPT

Los **Group Objects** son los puntos de comunicación de los dispositivos. ETS los vincula a GAs y configura parámetros/flags. Los **DPT (Datapoint Types)** indican cómo interpretar la información (por ejemplo, **DPT 1.xxx** para estados binarios). **El DPT completo no se transmite necesariamente dentro de cada telegrama GroupValueWrite**; el receptor necesita conocer la interpretación asociada a la GA/objeto/configuración.

La STM32 debe interpretar **origen/destino, tipo de dirección, APCI, payload y DPT configurado**. Python puede mostrar interpretaciones de XKNX en scripts de diagnóstico, pero su ruta productiva no debe depender de convertir previamente los mensajes a `True/False` o a acciones DALI.

### 3.4 Operaciones y semántica

- **GroupValueWrite:** comunica una escritura/estado/orden asociada a una GA.
- **GroupValueRead:** solicita lectura de un valor.
- **GroupValueResponse:** respuesta con un valor.
- **TPCI/APCI:** campos de control de transporte y aplicación del telegrama KNX.

Comando y feedback son distintos. Una orden `ON` expresa intención de encender; el estado `ON` debería representar el estado efectivo conocido del elemento controlado. En la demo virtual, se usó un `GroupValueWrite` simulado por STM32 para probar **la recepción de feedback** en D4, no la exactitud de un estado leído a DALI.

---

## 4. Herramientas y entorno de desarrollo constatados

### 4.1 Plataformas y versiones

| Herramienta | Información de esta etapa |
|---|---|
| Sistema operativo PC | Windows / PowerShell |
| Python | **3.13.15** durante los ensayos documentados |
| Biblioteca KNX Python | **XKNX 3.20.0** |
| Simulador | **KNX Virtual 2** |
| Configuración ETS | **ETS6 Demo** |
| Transporte KNX virtual | **KNXnet/IP Tunneling**, UDP `127.0.0.1:3671` |
| Proyecto local | `C:\Users\herna\Documents\KNXBridge` |
| Entorno virtual | `.venv` dentro de `KNXBridge` |
| IDE sugerido para continuación | VS Code + Codex; revisar configuración/repositorio antes de asumir que está sincronizado con GitHub |

### 4.2 Reabrir sesión en PowerShell

```powershell
cd C:\Users\herna\Documents\KNXBridge
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.venv\Scripts\Activate.ps1
python --version
```

`Set-ExecutionPolicy -Scope Process` se aplicó para solventar el bloqueo de scripts PowerShell **en esa sesión**, sin cambiar necesariamente la política global del equipo. Si aparece `(.venv)` en el prompt, el entorno virtual está activo. En esa sesión se utilizó XKNX 3.20.0; tras clonar o reinstalar, verificar `python -m pip show xknx` y reproducibilidad de dependencias.

### 4.3 Cómo ejecutar la prueba con KNX Virtual

- Abrir **KNX Virtual** y cargar el proyecto/tablero virtual ya parametrizado.
- Cerrar **ETS** antes de conectar Python, porque pueden competir por la conexión tunneling; si hay otra conexión disponible, no asumir de todas formas que se comparten correctamente.
- Ejecutar el script Python desde `.venv`.
- Para inspección del lado simulador usar **Installation → Telegram Tracer**; allí se comprobaron eventos `AL` para D4.
- Para cambios en GAs/parámetros de dispositivos, utilizar **ETS y descargar la configuración al dispositivo virtual**; editar ETS sin *Download* no garantiza que KNX Virtual opere con los cambios.

### 4.4 Riesgo de compatibilidad de librería

Los ensayos usan atributos/rutas internas como:

```python
from xknx.cemi.cemi_handler import CEMIHandler
from xknx.cemi.cemi_frame import CEMIFrame
from xknx.cemi.const import CEMIFlags
```

No actualizar XKNX a una versión distinta como parte de un refactor «de limpieza» sin ejecutar la matriz de tests: estos detalles internos pueden cambiar. Un error real ya sufrido fue tratar `cemi_confirmation.data.flags` como objeto con `.confirm_error`; **en XKNX 3.20.0 el campo observado es un entero**, por lo que debe usarse una máscara.

### 4.5 Primer tropiezo con Windows / asyncio

Un primer script intentó arrancar XKNX con `daemon_mode=True`, que provocó un comportamiento problemático en Windows alrededor del manejo de señales y finalización (`Windows does not support signals` / `CancelledError` al interrumpir). La solución de prueba fue **no forzar daemon_mode** y mantener el proceso mediante `await asyncio.Event().wait()` cuando corresponde. Para los scripts de duración finita, envolver el período conectado en `try/finally` para asegurar `await xknx.stop()`.

---
## 5. KNX Virtual y ETS: topología concreta, NO genérica

### 5.1 Restricción fundamental del simulador

En **KNX Virtual** no podemos crear libremente una topología arbitraria de dispositivos como si tuviéramos hardware KNX físico. El software ofrece tableros/ejemplos predefinidos, por ejemplo **Basic Functions — single room/multiple room**, **Switching advanced**, **Dimming advanced**, **Shutters/Blinds advanced**, **HVAC**, **Data Security**, **Couplers**. Se decidió trabajar con el tablero **Basic Functions — single room** y **reutilizar lógicamente los objetos disponibles**.

**No** iniciar modificaciones intentando «agregar un gateway KNX físico nuevo» dentro de KNX Virtual como si el editor admitiera agregar dispositivos arbitrarios. El SmartHome Bridge se conecta a través de la **interfaz KNXnet/IP virtual D20**, no como un actuador TP1 nuevo en la topología del simulador.

### 5.2 Proyecto ETS

- Proyecto demo importado desde KNX Virtual: **`KV v2.5 - demo`**.
- Se efectuó descarga desde ETS por número de serie a los dispositivos virtuales.
- Dispositivos documentados:

| Dispositivo virtual | Función | Individual Address |
|---|---|---|
| **D4 KliX** | Pulsadores / switching / dimming / blinds con feedback | **`1.0.1`** |
| **D7 Switching Actuator** | Actuador virtual de conmutación | **`1.0.2`** |
| **D0 Dimming Actuator** | Actuador virtual de regulación | **`1.0.3`** |
| **D2 Blinds/Shutter** | Actuador virtual de persianas | **`1.0.4`** |
| **D20 / interfaz KNXnet/IP virtual** | Punto de acceso tunneling | **`1.0.255`** observada desde XKNX |

`1.0.255` es la dirección efectiva que `xknx.current_address` devolvió durante las pruebas. No atribuir esa dirección a un dispositivo TP1 físicamente instalado.

### 5.3 Asignaciones relevantes en D4 (captura ETS de esta etapa)

La captura de objetos de comunicación de **D4** mostraba, entre otros:

| Objeto D4 | Canal / función | GA registrada en la captura | Nota |
|---|---|---|---|
| Obj. 1 | CH-1 Switching OnOff | `0/0/1` | Caso original de referencia |
| Obj. 11 | CH-2 Dimming OnOff | `0/0/4` | Reservado para una etapa posterior |
| Obj. 12 | CH-2 Dimming Dim... | `0/0/5` | 4 bits, etapa posterior |
| Obj. 21–22 | CH-3 Blinds | `0/0/9`, `0/0/10` | No es alcance inmediato |
| **Obj. 31** | **CH-4 Switching OnOff** | **`0/0/2`** | **Comando de nuestro gateway** |
| **Obj. 33** | **CH-4 Switching Feedback** | **`0/0/3`** | **Estado recibido desde el gateway** |
| Obj. 41–43 | CH-5 Dimming | `0/0/6`, `0/0/7`, `0/0/8` | Posible siguiente función |
| Obj. 51–53 | CH-6 Blinds | `0/0/11`, `0/0/12`, `0/0/13` | No inmediata |
| CH-7/CH-8 | Switching | Sin enlazar en la captura | No inventar asignaciones |

**Regla principal de la topología adoptada:**

```text
0/0/2 = Light 1 — Switch Command (KNX → gateway)
0/0/3 = Light 1 — Switch Status  (gateway → KNX)
```

D4 CH4 es nuestro punto de control y visualización. D4 emite `0/0/2` cuando se pulsa **1/0** en su cuarta fila, y **recibe** feedback por `0/0/3`, que KNX Virtual representa visualmente cambiando a **rojo** el botón/indicador. El rojo se observó durante la prueba de feedback; no confundirlo con un estado real leído desde DALI en aquella ocasión.

### 5.4 Cambios efectuados en D7 para dejar espacio al gateway

Antes, **D7 CH2** también consumía el comando `0/0/2` y emitía el feedback `0/0/3`. Para que nuestra demostración no se resolviera con el actuador virtual **en lugar del SmartHome Bridge**, se decidió:

- **Desvincular D7 objeto 11 / CH2 OnOff de `0/0/2`.**
- **Desvincular D7 objeto 12 / CH2 Info OnOff de `0/0/3`.**
- **Descargar a D7** la configuración modificada desde ETS.
- **Mantener** D7 CH1 con `0/0/1` como referencia de switching convencional en KNX Virtual.

Validación observada:

```text
D4 fila 1 → D7 CH1 responde por 0/0/1 (referencia normal).
D4 fila 4 → D7 CH2 NO responde al 0/0/2 (intencional).
D4 fila 4 → SÍ sale telegrama 0/0/2, capturado por Python.
```

No volver a enlazar silenciosamente D7 CH2 a `0/0/2`/`0/0/3`; invalidaría la demostración de que el SmartHome Bridge asume esa función.

### 5.5 Feedback recibido por D4, prueba positiva

Se hizo primero una prueba semántica simple con **XKNX `group_value_write()`** a `0/0/3`, en valores `1` y `0`, únicamente para separar el problema de configuración KNX del problema de convertir TP → cEMI. Resultado:

- Python pudo transmitir a KNX Virtual.
- El **Telegram Tracer** registró la llegada de la GA `0/0/3` a D4; D4 apareció en **`AL` (Application Layer)**.
- D4 mostró el estado visualmente mediante **color rojo**, conmutando según el feedback.
- La dirección observada para el túnel fue `xknx.current_address = 1.0.255`.

Luego se repitió la prueba con la ruta **TP crudo → cEMI L_Data.req**, también exitosamente, por lo que la ruta semántica `group_value_write()` dejó de ser necesaria para la aplicación final.

### 5.6 Origen `0.0.0` versus `1.0.255`

En la primera prueba de XKNX de alto nivel, el callback del objeto `Telegram` mostraba `Outgoing 0.0.0 -> 0/0/3`, mientras `xknx.current_address` imprimía **`1.0.255`**. La interpretación adoptada durante la prueba es que **`0.0.0` era la dirección no especificada en ese objeto de nivel superior**, que la interfaz completa al emitir cEMI por tunneling. En los telegramas TP/cEMI de envío crudo que **sí fueron efectivamente probados**, el origen se estableció expresamente como `10 FF`, equivalente a **`1.0.255`**.

No inferir que el gateway tendrá libertad para hacerse pasar por cualquier IA en el túnel. La idea de una IA lógica propia como `1.0.10` **se discutió**, pero **no quedó implementada ni validada**. Mantener `1.0.255` para reproducir el ensayo existente y considerar identidad/direccionamiento propio como decisión aparte.

---

## 6. Diferencia entre KNXnet/IP, cEMI, trama KNX TP y KVT

Esta separación es crucial para no confundir capas:

```text
    KNX Virtual
        │
        │ KNXnet/IP Tunneling (UDP/IP)
        │ encapsula cEMI
        ▼
      Python
        │
        │ cEMI ↔ representación lógica KNX TP
        │ KNX TP encapsulado como payload de KVT
        ▼
    enlace host UART (planeado)
        │
        ▼
      STM32
        │
        │ parser KNX + lógica + mapping
        ▼
     DALI PHY / red DALI
```

### 6.1 KNXnet/IP

Es la forma de acceder al bus virtual desde la PC. En nuestra configuración se usó **tunneling UDP a `127.0.0.1:3671`**, gestionado por XKNX. El ACK del servicio tunneling IP **no es lo mismo** que la confirmación cEMI `L_Data.con`.

### 6.2 cEMI

**cEMI** (*common External Message Interface*) representa mensajes KNX para interfaces externas. En las pruebas se vieron tres códigos fundamentales:

| Byte inicial | cEMI | Significado para el prototipo |
|---|---|---|
| **`0x29`** | `L_Data.ind` | Indicación de telegrama recibido del bus virtual |
| **`0x11`** | `L_Data.req` | Solicitud de transmisión de un telegrama hacia KNX Virtual |
| **`0x2E`** | `L_Data.con` | Confirmación local/de enlace de la solicitud de transmisión |

Ejemplo estándar con *Additional Information Length* igual a cero:

```text
29 00 BC E0 10 01 00 02 01 00 81
│  │  │  │  └───┘ └───┘ │  └───┘
│  │  │  │ source  dest  │   APDU
│  │  │  ctrl2         NPDU length
│  │  ctrl1
│  additional info length
L_Data.ind
```

### 6.3 Representación lógica KNX TP usada por el firmware

En el caso **estándar probado**, se representa así:

```text
Control (1 B)
Source Address (2 B)
Destination Address (2 B)
Address Type / Hop Count / Length (1 B)
APDU (N B)
KNX TP check byte (1 B)
```

Ejemplo:

```text
BC 10 01 00 02 E1 00 81 30
```

Es una **representación digital/lógica de la trama TP estándar**, no una simulación del timming eléctrico, pulsos, ACK del medio, codificación de bits ni gestión de colisiones de un dispositivo TP1 real. En ningún momento Python obtiene una captura de los impulsos eléctricos TP1.

### 6.4 KVT Host Protocol v1

Es el protocolo **propio**, definido para transportar esos bytes y mensajes de control entre Python y STM32 sobre un **stream UART**. UART no introduce límites de mensaje, tipos ni confirmaciones; KVT sí. Los campos de KVT no deben confundirse con campos propios de KNX o de cEMI.

---

## 7. Conversión cEMI ↔ KNX TP estándar que se validó

### 7.1 Ejemplo real KNX Virtual → Python

Al pulsar ON en **D4 CH4**, se capturó:

```text
cEMI L_Data.ind:
29 00 BC E0 10 01 00 02 01 00 81

TP reconstruido:
BC 10 01 00 02 E1 00 81 30
```

Al pulsar OFF:

```text
cEMI L_Data.ind:
29 00 BC E0 10 01 00 02 01 00 80

TP reconstruido:
BC 10 01 00 02 E1 00 80 31
```

Desglose de ON:

| Campo | cEMI | TP reconstruido |
|---|---|---|
| Servicio cEMI | `29` | Se elimina |
| Longitud de metadatos extra | `00` | Se elimina |
| Control 1 | `BC` | `BC` |
| Control 2 | `E0` | Parte alta de `E1` |
| Origen IA | `10 01` = `1.0.1` | Igual |
| Destino GA | `00 02` = `0/0/2` | Igual |
| Data Length | `01` | Nibble bajo de `E1` |
| APDU | `00 81` | Igual |
| KNX TP check byte | No aparece en esta estructura cEMI | Se calcula `30` |

Para la trama estándar simplificada ensayada:

```python
routing_length = (ctrl2 & 0xF0) | (data_length & 0x0F)
```

El check byte utilizado en los ensayos es:

```python
def knx_tp_checksum(data_without_check: bytes) -> int:
    check = 0xFF
    for byte in data_without_check:
        check ^= byte
    return check
```

La función que convierte `cEMI → TP` no debe asumir siempre índices fijos como si todos los mensajes cEMI tuviesen `additional_info_length == 0`. En las pruebas esa longitud fue cero, pero a futuro será necesario **soportar correctamente la longitud adicional o rechazar explícitamente mensajes no soportados**. Igual precaución con tramas extendidas y longitudes que no caben en los 4 bits de la trama estándar.

### 7.2 Ejemplo real STM32 simulada → Python → KNX Virtual

Se creó una función **temporal** `build_test_tp_feedback()` únicamente para **simular** al firmware STM32 construyendo un GroupValueWrite a `0/0/3`. No forma parte de la responsabilidad final de Python.

Para feedback **ON**:

```text
TP:
BC 10 FF 00 03 E1 00 81 CF

cEMI L_Data.req:
11 00 BC E0 10 FF 00 03 01 00 81
```

Para feedback **OFF**:

```text
TP:
BC 10 FF 00 03 E1 00 80 CE

cEMI L_Data.req:
11 00 BC E0 10 FF 00 03 01 00 80
```

La conversión `TP → cEMI` validada para **tramas estándar** hace lo siguiente:

1. Valida el **check byte KNX TP**.
2. Recupera `ctrl1`, IA de origen, dirección de destino y byte `routing_length`.
3. Separa `ctrl2 = routing_length & 0xF0` y `data_length = routing_length & 0x0F`.
4. Valida la longitud de trama y conserva la APDU **sin interpretación semántica**.
5. Construye `L_Data.req` (`0x11`) con **Additional Info Length = 0**, los dos controles, origen, destino, data length y APDU.
6. Quita el check byte de la trama TP porque no forma parte de este cEMI.
7. Lo envía mediante el cliente KNXnet/IP conectado a KNX Virtual.

En el script exitoso de TX se usó:

```python
cemi_frame = CEMIFrame.from_knx(raw_cemi)
await xknx.knxip_interface.send_cemi(cemi_frame)
```

**Este envío se validó realmente:** KNX Virtual procesó el feedback `0/0/3`, el Telegram Tracer mostró a **D4 en `AL`** y D4 cambió su indicación visual. No convertir este test en una nueva función de mapeo dentro de Python.

### 7.3 Captura aún más temprana: dirección `0/0/1`

El XML de ETS y las primeras pruebas fueron contra **D4 CH1 → GA `0/0/1`**, con D7 CH1 como actuador virtual. Son **pruebas de referencia anteriores** a elegir el canal propio del gateway:

```text
ON:
  cEMI: 29 00 BC E0 10 01 00 01 01 00 81
  TP:   BC 10 01 00 01 E1 00 81 33

OFF:
  cEMI: 29 00 BC E0 10 01 00 01 01 00 80
  TP:   BC 10 01 00 01 E1 00 80 32
```

El archivo de comunicación ETS usado para comprobarlo contenía registros `Service="L_Data.ind"`, `FrameFormat="CommonEmi"`, `RawData="2900BCE010010001010081"` y `RawData="2900BCE010010001010080"`. Son capturas de la fase **inicial**, útiles como vectores de prueba, **no** como mapping de la demostración actual.

---

## 8. KVT Host Protocol v1 — especificación acordada

### 8.1 Propósito

UART solo transmite un flujo de bytes. KVT agrega la noción de **mensaje**: sincronización, tipo, identificador de secuencia, longitud, carga útil y CRC. Permite distinguir recibir un telegrama (`RX_IND`), solicitar transmisión (`TX_REQ`) y confirmar la solicitud (`TX_CON`), más errores/estado en el futuro.

**No es estrictamente obligatorio utilizar KVT para hacer circular bytes por UART**. Se eligió porque construye una interfaz host clara, robusta y extensible entre los dos bloques, análoga funcionalmente a las interfaces digitales de transceivers comerciales, sin copiar una implementación propietaria particular.

### 8.2 Disposición exacta del frame

```text
Offset    Tamaño    Campo      Significado
------    ------    -----      -------------------------------------------
0         1         SYNC1      0xA5
1         1         SYNC2      0x5A
2         1         VERSION    0x01
3         1         TYPE       Ver tabla de tipos
4         1         SEQ        uint8; modulo 256
5         2         LENGTH     uint16 little-endian; bytes de PAYLOAD
7         LENGTH    PAYLOAD    Bytes opacos del mensaje
7+LENGTH  2         CRC16      uint16 little-endian
```

Longitud total de frame:

```text
TOTAL = 2(SYNC) + 1(VERSION) + 1(TYPE) + 1(SEQ)
      + 2(LENGTH) + LENGTH + 2(CRC16)
      = 9 + LENGTH bytes
```

**SYNC** = `A5 5A`. **VERSION** = `01`. **LENGTH** y **CRC16** viajan en formato **little-endian**; las direcciones y campos internos KNX de la carga útil permanecen con su propia codificación/orden y **no se reinterpretan como enteros little-endian de KVT**.

### 8.3 Tabla de tipos KVT

| `TYPE` | Nombre | Sentido | Payload / estado |
|---|---|---|---|
| `0x01` | **`KNX_RX_IND`** | Python → STM32 | Telegrama **KNX TP completo**, incluido check byte |
| `0x02` | **`KNX_TX_REQ`** | STM32 → Python | Telegrama **KNX TP completo**, incluido check byte |
| `0x03` | **`KNX_TX_CON`** | Python → STM32 | En V1, **1 byte de status**; mismo `SEQ` del TX_REQ |
| `0x04` | `ERROR` | A definir | **Reservado**: no inventar formato definitivo |
| `0x05` | `STATUS` | A definir | **Reservado**: no inventar formato definitivo |

**Estados propuestos para `KNX_TX_CON`:**

| Valor | Nombre | Estado de validación |
|---|---|---|
| `0x00` | `TX_OK` | **VALIDADO** con `L_Data.con` positivo |
| `0x01` | `KNX_CONFIRM_ERROR` | **DISEÑADO**, sin una confirmación negativa real probada |
| `0x02` | `CONFIRM_TIMEOUT` | **DISEÑADO**, sin test completo de extremo a extremo |

`SEQ` es un contador de **1 byte**, que puede pasar `FF → 00`. En RX puede incrementarse en cada telegrama. En TX se usa para ligar `TX_REQ(seq=N)` a `TX_CON(seq=N)`. **Cuidado:** la prueba de `SEQ=0x2A` validó que el código conservó ese valor al construir la respuesta, **pero todavía no demuestra correlación correcta entre varias peticiones en vuelo**, ni en escenarios con confirmaciones desordenadas o repetidas. Para V1 es sensato **una transmisión pendiente a la vez**, o diseñar explícitamente cómo casar cada `L_Data.con` con su solicitud.

### 8.4 CRC16 de KVT

Parámetros exactos:

```text
CRC name: CRC-16/CCITT-FALSE
Polynomial: 0x1021
Init:       0xFFFF
RefIn:      false
RefOut:     false
XorOut:     0x0000
```

Cubre **únicamente**:

```text
VERSION | TYPE | SEQ | LENGTH(2 LE) | PAYLOAD
```

**No** incluye los dos bytes SYNC (`A5 5A`). El valor resultante se envía **little-endian** (`low byte`, luego `high byte`). No modificar este detalle: rompería compatibilidad futura con STM32.

Hay **dos mecanismos de integridad distintos**:

```text
KNX TP check byte  → valida integridad del contenido de trama KNX TP.
CRC16 KVT          → valida cabecera y payload del mensaje host UART.
```

Por ejemplo, corromper el byte `TYPE` podría dejar intacto el check byte KNX, pero **sí** debe fallar el CRC KVT.

### 8.5 Ejemplos REALES de frames KVT

**Prueba unitaria inicial** (`SEQ=0x2A`, GA `0/0/1`, ON):

```text
TP:
BC 10 01 00 01 E1 00 81 33

KVT RX_IND:
A5 5A 01 01 2A 09 00 BC 10 01 00 01 E1 00 81 33 AE 93
```

El CRC calculado es **`0x93AE`**, serializado `AE 93`. Una corrupción intencional de `E1 → E0` sin actualizar CRC arrojó discrepancia: CRC recibido `0x93AE`, CRC recalculado `0xE51A`; el parser lo rechazó.

**Recepción actual de ON desde D4 CH4** (`SEQ=0x00`, GA `0/0/2`):

```text
cEMI:
29 00 BC E0 10 01 00 02 01 00 81

TP:
BC 10 01 00 02 E1 00 81 30

KVT RX_IND:
A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E
```

**Recepción actual de OFF desde D4 CH4** (`SEQ=0x00` al relanzar script):

```text
cEMI:
29 00 BC E0 10 01 00 02 01 00 80

TP:
BC 10 01 00 02 E1 00 80 31

KVT RX_IND:
A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 80 31 ED 1D
```

**Solicitud TX real enviada en el probe de confirmación:**

```text
TP feedback ON:
BC 10 FF 00 03 E1 00 81 CF

KVT TX_REQ — SEQ 0x2A:
A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B
```

**Confirmación TX real recibida y traducida:**

```text
cEMI L_Data.con:
2E 00 BC E0 10 FF 00 03 01 00 81

KVT TX_CON — SEQ 0x2A, STATUS 0x00:
A5 5A 01 03 2A 01 00 00 B7 CD
```

En todas las comprobaciones de KVT, un `parse_host_frame(build_host_frame(...))` recuperó el `TYPE`, `SEQ` y `PAYLOAD` correctamente para los casos ensayados.

### 8.6 Requisitos del futuro parser sobre UART

En la práctica UART es un **flujo continuo**; recibir bytes en un callback/IRQ/lectura parcial no implica haber recibido un frame completo. El parser debe:

1. Buscar `A5 5A` sin asumir alineación.
2. Leer cabecera `VERSION/TYPE/SEQ/LENGTH` completa.
3. Aplicar **un límite de payload configurable y seguro** antes de reservar memoria o acumular bytes. El tamaño máximo de V1 **todavía no está cerrado**.
4. Esperar `LENGTH` bytes más 2 bytes de CRC sin bloquear indefinidamente.
5. Comprobar `VERSION`, longitudes y CRC antes de despachar por `TYPE`.
6. Resincronizar correctamente tras CRC inválido, byte perdido o longitud corrupta.
7. Descartar/rechazar tipos o versiones desconocidas de manera definida.
8. Conservar `SEQ` en respuestas; manejar wraparound, timeouts y solicitudes pendientes.

**No confundir** esta necesidad de framing UART con el *framing* KNX TP: son dos formatos distintos, anidados.

---
## 9. Historial de scripts del proyecto y qué hace cada uno

> **Nota importante:** esta es la historia de archivos mencionados o ejecutados durante la conversación, **no** una garantía de que todos sigan presentes exactamente con estos nombres en el repositorio actual. Codex debe comprobar el árbol real antes de moverlos o sustituirlos.

### 9.1 `knx_test.py` — primer enlace KNX Virtual → XKNX

Objetivo original: abrir tunneling hacia `127.0.0.1:3671`, registrar callback semántico de telegramas y comprobar pulsaciones ON/OFF desde D4 CH1.

Salidas observadas:

```text
Source      1.0.1
Destination 0/0/1
GroupValueWrite(1)

Source      1.0.1
Destination 0/0/1
GroupValueWrite(0)
```

Se debió corregir la forma de arranque de XKNX para Windows, evitando `daemon_mode=True` como en el intento inicial. Resultado **VALIDADO**: cliente tunneling funcionando y recepción de telegramas.

### 9.2 `knx_cemi_test.py` — interceptación de cEMI RAW

Se observó que recibir un `Telegram` de XKNX ya interpretado era útil para diagnóstico, pero **insuficiente como interfaz del transceiver virtual**: en la aplicación final queremos preservar la trama KNX para que STM32 haga la interpretación funcional.

En XKNX 3.20.0 se probó interceptar:

```python
from xknx.cemi.cemi_handler import CEMIHandler

_original_handle_raw_cemi = CEMIHandler.handle_raw_cemi

def interceptor(self, raw_cemi: bytes):
    # Inspeccionar raw_cemi o depositarlo en una cola.
    _original_handle_raw_cemi(self, raw_cemi)

CEMIHandler.handle_raw_cemi = interceptor
```

**Aclaración:** esto es un *monkey patch de clase global*. Fue útil para pruebas, pero debe encapsularse con cuidado, considerar que puede afectar todas las instancias de `CEMIHandler`, evitar instalar el parche dos veces accidentalmente y garantizar que XKNX siga recibiendo los cEMI. Cuando se refactorice, estudiar si hay un mecanismo más formal de extensión o aislamiento **sin cambiar el comportamiento comprobado**.

cEMI capturado durante los primeros ensayos, coincidente con el XML de ETS:

```text
ON  29 00 BC E0 10 01 00 01 01 00 81
OFF 29 00 BC E0 10 01 00 01 01 00 80
```

Se incorporó luego `cemi_to_tp()` y se verificaron los bytes TP y su check byte para esas tramas.

### 9.3 `host_protocol.py` — módulo KVT binario reutilizable

Es el módulo cuya responsabilidad conviene **mantener estable** durante el primer refactor:

- Constantes de tipos KVT: `TYPE_KNX_RX_IND`, `TYPE_KNX_TX_REQ`, `TYPE_KNX_TX_CON`, `TYPE_ERROR`, `TYPE_STATUS` según nombres existentes.
- Una `dataclass HostFrame` (inspeccionar atributos reales en repo).
- `crc16_ccitt_false()`.
- `build_host_frame()`.
- `parse_host_frame()`.
- `hex_string()`.

Se probó construir y parsear frame, incluyendo corrupción intencional para demostrar que el CRC rechazaba una trama modificada.

**No renombrar o reordenar argumentos** sin revisar los scripts que ya lo usan. Patrón de uso realmente comprobado:

```python
tx_req = build_host_frame(
    message_type=TYPE_KNX_TX_REQ,
    sequence=0x2A,
    payload=tp_frame,
)

parsed = parse_host_frame(tx_req)
raw_tp = parsed.payload
```

El parser devolvía objetos con `message_type`, `sequence` y `payload` en las pruebas finales.

### 9.4 `host_protocol_test.py` — pruebas aisladas KVT

Se utilizó para:

- `build_host_frame` y `parse_host_frame` en recorrido circular.
- Validación de `PAYLOAD` KNX TP idéntico tras encapsular/desencapsular.
- Corrupción deliberada de un byte con CRC antiguo.
- Rechazo por CRC recibido distinto del recalculado.

Es material ideal para migrar a `pytest`, pero **primero conservar los vectores hexadecimales esperados** como tests de regresión.

### 9.5 `knx_bridge_rx_test.py` — recepción end-to-end con STM32 simulada

Pipeline real:

```text
KNX Virtual
  → XKNX/KNXnet/IP
  → cEMI raw L_Data.ind
  → cemi_to_tp()
  → build_host_frame(TYPE_KNX_RX_IND)
  → parse_host_frame()  [STM32 simulada]
  → imprimir interpretación XKNX SOLO para diagnóstico
```

Resultado final, D4 CH4 sobre `0/0/2`:

```text
ON:
  cEMI: 29 00 BC E0 10 01 00 02 01 00 81
  TP:   BC 10 01 00 02 E1 00 81 30
  KVT:  A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E
  HOST FRAME: OK
  XKNX: 1.0.1 -> 0/0/2, GroupValueWrite(1)

OFF (en ejecución nueva con SEQ=0x00):
  cEMI: 29 00 BC E0 10 01 00 02 01 00 80
  TP:   BC 10 01 00 02 E1 00 80 31
  KVT:  A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 80 31 ED 1D
  HOST FRAME: OK
  XKNX: 1.0.1 -> 0/0/2, GroupValueWrite(0)
```

**Status: VALIDADO**, excluido cable UART/MCU real.

### 9.6 `knx_feedback_test.py` — inyección de feedback semántico (test auxiliar)

La prueba usó `group_value_write(xknx, "0/0/3", True)` y `False` para averiguar si D4 respondería a una escritura de feedback, **antes** de implementar TP → cEMI manual. Demostró `0/0/3` reconocido por D4 e identificó `1.0.255` como IA tunneling. Este script **no** representa la ruta productiva: el transceiver no debe convertir DALI a `True/False`.

### 9.7 `knx_bridge_tx_test.py` — transmisión KVT/TP crudos

Se construyó temporalmente desde Python un telegrama TP simulando STM32, se encapsuló en `KVT KNX_TX_REQ`, se parseó KVT, se transformó a `L_Data.req` y se transmitió usando `CEMIFrame.from_knx()` y `xknx.knxip_interface.send_cemi()`.

Salida **VALIDADA**:

```text
Dirección XKNX: 1.0.255

Feedback ON:
  TP:    BC 10 FF 00 03 E1 00 81 CF
  KVT:   A5 5A 01 02 00 09 00 BC 10 FF 00 03 E1 00 81 CF E9 58
  cEMI:  11 00 BC E0 10 FF 00 03 01 00 81
  Envío: cEMI enviado

Feedback OFF:
  TP:    BC 10 FF 00 03 E1 00 80 CE
  KVT:   A5 5A 01 02 01 09 00 BC 10 FF 00 03 E1 00 80 CE 8C 78
  cEMI:  11 00 BC E0 10 FF 00 03 01 00 80
  Envío: cEMI enviado
```

El **Telegram Tracer** y D4 corroboraron recepción de `0/0/3` en la aplicación de D4. La impresión `cEMI enviado` **sola** no alcanza para demostrar éxito de capa de enlace o de aplicación, por eso se investigó luego `L_Data.con`.

### 9.8 `knx_tx_con_probe.py` — confirmación `L_Data.con → KVT TX_CON`

Este es **el último script probado exitosamente** antes de pedir a Codex que continúe. No asumir que está bien diseñado para producción; sí que su caso nominal funcionó.

Se interceptaron los cEMI recibidos por Python, filtrando **código `0x2E`**, y se colocaron en `asyncio.Queue()`. Tras enviar `L_Data.req`, se esperó `L_Data.con` con `asyncio.wait_for(..., timeout=3.0)`, se inspeccionó el flag de error y se construyó `KVT KNX_TX_CON` con el mismo `SEQ=0x2A`.

Hubo un error real, corregido:

```python
# INCORRECTO en XKNX 3.20.0:
confirm_error = cemi_confirmation.data.flags.confirm_error

# CORRECTO en el entorno probado:
from xknx.cemi.const import CEMIFlags

confirm_error = bool(
    cemi_confirmation.data.flags & CEMIFlags.CONFIRM_ERROR
)
```

En la confirmación real, los flags de control eran `BC E0` / entero `0xBCE0`, y:

```text
0xBCE0 & 0x0100 = 0
→ no CONFIRM_ERROR
→ TX_OK
```

Se añadió `try/finally` para garantizar el cierre limpio del cliente mediante `await xknx.stop()`, tras haber sufrido un `AttributeError` que dejó mensajes de cancelación del loop.

**Salida exacta de la ejecución exitosa:**

```text
SmartHome Bridge - L_Data.con Probe
Conectando a KNX Virtual...
Conectado.
Direccion KNX: 1.0.255

1. KNX TP:
BC 10 FF 00 03 E1 00 81 CF

2. KVT TX_REQ:
A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B

3. cEMI L_Data.req:
11 00 BC E0 10 FF 00 03 01 00 81

4. Enviando...
L_Data.req enviado.

5. Esperando L_Data.con...

[cEMI recibido por Python]
2E 00 BC E0 10 FF 00 03 01 00 81
>>> Detectado L_Data.con

CONFIRMACION RECIBIDA:
2E 00 BC E0 10 FF 00 03 01 00 81

Estado KNX: TX OK

6. KVT TX_CON:
A5 5A 01 03 2A 01 00 00 B7 CD

7. STM32 simulada recibe:
TYPE:   0x03
SEQ:    0x2A
STATUS: 0x00
RESULTADO: TX_CONFIRM OK

Prueba finalizada.
```

**Conclusión precisa:** se validó el **ciclo nominal** `KVT TX_REQ → TP → cEMI L_Data.req → KNX Virtual → cEMI L_Data.con positivo → KVT TX_CON(status=00)` y la recuperación por STM32 simulada. **No** está validado aún `STATUS=0x01`, `STATUS=0x02`, la correlación de varias solicitudes simultáneas ni el enlace UART real.

---

## 10. Detalles de XKNX que importan para el refactor

### 10.1 Configuración de conexión usada

Ejemplo probado:

```python
import asyncio
from xknx import XKNX
from xknx.io import ConnectionConfig, ConnectionType

async def main():
    config = ConnectionConfig(
        connection_type=ConnectionType.TUNNELING,
        gateway_ip="127.0.0.1",
        gateway_port=3671,
    )
    xknx = XKNX(connection_config=config)
    await xknx.start()
    try:
        print(xknx.current_address)  # Observado: 1.0.255
        # Operación
        pass
    finally:
        await xknx.stop()

asyncio.run(main())
```

La dirección se obtuvo en el entorno probado mediante:

```python
source = xknx.current_address.to_knx()  # b'\x10\xff'
```

No acoplar los conversores puros `tp_to_cemi` o `cemi_to_tp` a `XKNX` ni al `current_address`: la dirección se decide en otra capa. La función del test que **construye** un feedback KNX concreto desde `source` pertenece al **simulador STM32/test fixture**, no al módulo de transceiver.

### 10.2 Captura `CEMIHandler.handle_raw_cemi`

El método de extensión elegido para las pruebas fue:

```python
_original = CEMIHandler.handle_raw_cemi

def hook(self, raw_cemi: bytes):
    if raw_cemi and raw_cemi[0] == 0x2E:
        confirmation_queue.put_nowait(raw_cemi)
    _original(self, raw_cemi)

CEMIHandler.handle_raw_cemi = hook
```

**Precauciones de ingeniería** para productionizar:

- El parche debe instalarse una sola vez y, si es posible, restaurarse en cierre/desmontaje.
- No interrumpir el procesamiento normal de XKNX por fallos del observador.
- Usar un manejo de ciclo de vida de la cola coherente con el event loop activo.
- Capturar el tipo de cEMI adecuado: `0x29` para RX, `0x2E` para confirmación.
- Evitar que un `L_Data.con` antiguo o de otra solicitud se consuma como confirmación de un TX nuevo.
- No asumir que un callback de alto nivel `Telegram` equivale a recibir los bytes cEMI originales.
- Registrar los mensajes raw en hexadecimal solo con finalidad de diagnóstico; no contaminar la lógica de protocolo con `print()` de tests.

### 10.3 Semántica de `L_Data.con`

`L_Data.con` es confirmación local/de enlace. No garantiza aplicación final. En `knx_tx_con_probe.py` se procesó:

```python
from xknx.cemi.cemi_frame import CEMIFrame
from xknx.cemi.const import CEMIFlags

cemi_confirmation = CEMIFrame.from_knx(raw_confirmation)
confirm_error = bool(
    cemi_confirmation.data.flags & CEMIFlags.CONFIRM_ERROR
)
```

En el ensayo exitoso `raw_confirmation` fue:

```text
2E 00 BC E0 10 FF 00 03 01 00 81
```

La clasificación fue **TX_OK**, que se codificó como payload `00` de KVT TX_CON. Se debe comprobar que futuros cEMI `L_Data.con` realmente correspondan a la petición activa, que el code sea `0x2E`, que la longitud del mensaje sea válida y que la máscara del flag no se aplique a datos arbitrarios o paquetes mal formados.

### 10.4 ACK tunneling vs confirmación KNX

No usar la terminación exitosa de `await xknx.knxip_interface.send_cemi(...)` para fabricar automáticamente un `KVT TX_CON(status=00)`. El ACK de tunneling IP y el **`L_Data.con`** no son lo mismo. Una implementación robusta debe modelar por separado:

```text
KVT TX_REQ
    │
    ▼
KNXnet/IP send_cemi()
    │
    ├── fallo explícito al enviar / conexión perdida → error local definido
    └── enviado por la interfaz
           │
           ▼
       esperar L_Data.con
           ├── positivo → TX_CON status 0x00
           ├── negativo → TX_CON status 0x01
           └── timeout → TX_CON status 0x02
```

**El comportamiento de error/timeout está diseñado, no totalmente probado.** Además, la política de reintentos y los códigos de error de conexión deben acordarse en vez de inventarse.

### 10.5 Correlación de confirmaciones: riesgo pendiente real

El ensayo usó una `asyncio.Queue` compartida y solo **una transmisión** en vuelo, con `SEQ=0x2A`. La confirmación cEMI raw no trae el campo **KVT SEQ**: este pertenece exclusivamente a nuestro enlace host. Por tanto, Python **no obtiene el `SEQ` de `L_Data.con`**; debe asociar la confirmación con la solicitud KVT pendiente.

Para una primera implementación segura se propone como **decisión a validar**:

```text
Máximo 1 TX_REQ pendiente de confirmación
    → mantener pending_tx_seq y datos del telegrama
    → enviar L_Data.req
    → esperar L_Data.con o timeout
    → verificar que el L_Data.con es atribuible a esa solicitud
    → emitir TX_CON con pending_tx_seq
    → liberar el turno siguiente
```

El `SEQ` se mantiene a través de esta asociación **del lado Python**. Si se admiten varias solicitudes simultáneas, hará falta una estrategia explícita de asociación que considere campos del telegrama, orden, particularidades de la interfaz y eventos duplicados, además de un control de concurrencia. **No asumir correlación automática** por ver un `TX_CON` que copia `0x2A`.

---

## 11. Estado de pruebas: matriz de evidencia

| Capacidades / prueba | Resultado documentado | Alcance real |
|---|---|---|
| ETS descarga parámetros a KNX Virtual | **VALIDADO** | Dispositivos virtuales del demo |
| D4 CH1 → D7 CH1 por GA `0/0/1` | **VALIDADO** | Referencia original |
| Desvinculación D7 CH2 de `0/0/2`, `0/0/3` | **VALIDADO** | Requiere conservar descarga ETS |
| D4 CH4 genera `GroupValueWrite(1/0)` en `0/0/2` | **VALIDADO** | ON y OFF |
| Conexión XKNX → KNX Virtual | **VALIDADO** | KNXnet/IP tunneling localhost |
| Captura raw `L_Data.ind` | **VALIDADO** | cEMI estándar observado |
| `cEMI → TP` con check byte | **VALIDADO** | Tramas estándar binarias probadas |
| KVT `build/parse`, CRC y detección corrupción | **VALIDADO** | Casos ensayados |
| KVT `KNX_RX_IND` desde D4 CH4 | **VALIDADO** | STM32 receptora **simulada en Python** |
| XKNX `group_value_write` a feedback `0/0/3` | **VALIDADO** | Diagnóstico de topología |
| `KVT TX_REQ → TP → L_Data.req` | **VALIDADO** | STM32 emisora **simulada en Python** |
| `0/0/3` llega a D4 `AL` | **VALIDADO** | Telegram Tracer y feedback visible |
| `L_Data.con` real capturado | **VALIDADO** | cEMI comienza `2E` |
| Flag `CONFIRM_ERROR` leído mediante máscara | **VALIDADO** | Caso positivo (`0xBCE0 & 0x0100 == 0`) |
| `L_Data.con → KVT TX_CON(seq=2A,status=00)` | **VALIDADO** | Una solicitud, camino normal |
| `KNX_TX_CON status=01` desde confirmación negativa | **PENDIENTE** | No probado con bus |
| `KNX_TX_CON status=02` por timeout | **PENDIENTE** | No probado de extremo a extremo |
| Enlace UART PC ↔ STM32 física usando KVT | **PENDIENTE** | No probado en esta etapa |
| Parser de KVT en C embebido | **PENDIENTE** | No probado en esta etapa |
| Parser KNX TP en STM32 | **PENDIENTE** | No probado en esta etapa |
| Mapping KNX↔DALI en STM32 | **PENDIENTE** | No probado en esta etapa |
| Funcionamiento integrado con luminaria/balasto DALI real | **PENDIENTE** | No demostrado por las pruebas de KNX |
| Dimming y otros DPT en gateway | **PENDIENTE** | Topología ofrece objetos candidatos |
| UI de estado (solo lectura) | **DISEÑADO** | No desarrollada en esta etapa |
| Soporte exhaustivo de cEMI/TP extendidos | **PENDIENTE** | No asumir |
| Robustez frente a desconexión/reconexión KNX | **PENDIENTE** | No ensayado |

---
## 12. Organización actual y refactor propuesto

### 12.1 Árbol histórico (según scripts mencionados)

```text
C:\Users\herna\Documents\Software\python\KNXBridge\
│
├── .venv/                    # entorno local; NO versionar
├── host_protocol.py          # implementación KVT compartida
├── host_protocol_test.py     # pruebas KVT básicas
├── knx_test.py               # primer listener XKNX
├── knx_cemi_test.py          # cEMI raw / TP
├── knx_bridge_rx_test.py     # D4 → cEMI → TP → KVT RX_IND
├── knx_feedback_test.py      # write semántico a 0/0/3, auxiliar
├── knx_bridge_tx_test.py     # TP → KVT TX_REQ → cEMI → KNX
└── knx_tx_con_probe.py       # L_Data.con → KVT TX_CON, último test
```

Este árbol es una **lista de trabajo histórica**. No afirmar que es el contenido real del checkout sin ejecutar antes una inspección del repositorio. No borrar scripts experimentales antes de trasladar sus vectores de prueba a tests automatizados.

### 12.2 Objetivo de organización modular

Se discutió la siguiente estructura simple como **idea de refactor**, no como algo que ya esté implementado:

```text
Software/python/KNXBridge/
│
├── README.md
├── PROJECT_CONTEXT_SmartHomeBridge_Codex.md
├── AGENTS.md                        # opcional: instrucciones breves para Codex
├── requirements.txt                 # o pyproject.toml tras revisar dependencias
├── .gitignore
│
├── host_protocol.py                 # KVT puro (se puede mantener en raíz inicialmente)
├── knx_tp.py                        # cEMI ↔ TP + checksum
├── knx_transceiver.py               # cliente KNX/IP, RX_IND, TX_REQ, TX_CON
├── serial_link.py                   # futuro transport UART/KVT streaming
├── main.py                          # arranque y composición de componentes
│
├── tests/
│   ├── test_host_protocol.py
│   ├── test_knx_tp.py
│   ├── test_kvt_tx_con.py
│   ├── test_serial_framing.py
│   └── integration/
│       ├── test_knx_virtual_rx.py
│       └── test_knx_virtual_tx.py
│
├── experiments/                     # scripts viejos conservados temporalmente
│   ├── ...
│
└── docs/
    ├── ...
```

**No generar este árbol vacío por obligación.** Es una guía de responsabilidades. Elegir nombres e imports consistentes con el checkout real, evitar modificar masivamente todo al mismo tiempo y explicar cualquier cambio respecto de esta propuesta.

### 12.3 Responsabilidades exactas de los módulos

#### `host_protocol.py` — KVT puro

Debe encargarse de `build_host_frame`, `parse_host_frame`, CRC-16/CCITT-FALSE, tipos de mensaje y representación `HostFrame`; no debe importar XKNX ni conocer GAs, DPT o DALI.

#### `knx_tp.py` — conversión de representación de telegramas

Funciones puras de bytes, sin IO ni asyncio:

```python
knx_tp_checksum(bytes_without_check) -> int
cemi_to_tp(raw_cemi) -> bytes          # para L_Data.ind estándar soportado
tp_to_cemi(raw_tp, ...) -> bytes       # para L_Data.req estándar soportado
```

Opcionalmente helpers de validación/decodificación **estructural** de control, direcciones y longitudes para diagnóstico, **sin** asignar una función DALI a la GA.

Los tests deben fijar exactamente:

```text
RX: 29 00 BC E0 10 01 00 02 01 00 81
    ↕
    BC 10 01 00 02 E1 00 81 30

TX: BC 10 FF 00 03 E1 00 81 CF
    ↕
    11 00 BC E0 10 FF 00 03 01 00 81
```

Hay una diferencia deliberada de `Message Code`: en RX viene `L_Data.ind (0x29)`, en TX se construye `L_Data.req (0x11)`. **No realizar un roundtrip que devuelva indiscriminadamente el mismo código**; los conversores cumplen servicios distintos.

#### `knx_transceiver.py` — orquestación KNX Virtual

Debe:

- Conectarse/desconectarse a la interfaz KNX Virtual mediante XKNX.
- Recibir cEMI `L_Data.ind` raw, pasarlo por `cemi_to_tp` y emitir evento/`KVT KNX_RX_IND` hacia el transporte host.
- Recibir `KVT KNX_TX_REQ` desde la futura capa host, extraer payload TP, validar TP, convertir a cEMI `L_Data.req` y enviarlo por tunneling.
- Esperar y correlacionar `L_Data.con` para construir `KVT KNX_TX_CON` con el `SEQ` del `TX_REQ` correspondiente, usando el status adecuado.
- Manejar desconexión, errores y timeouts explícitos según decisiones acordadas.
- No llamar drivers DALI ni interpretar DPT semánticamente.

Una API posible (a discutir tras mirar el código) es exponer métodos async `start()`, `stop()`, `handle_host_frame(frame)` y callbacks/colas `on_knx_receive(tp_frame)`, `on_host_output(kvt_frame)`; **no hay interfaz pública definitiva acordada**, por lo que conviene diseñar primero y después introducirla con pruebas.

#### `serial_link.py` — transporte UART de bytes (futuro)

Separar *framing* de KVT del puerto físico. En una primera fase puede recibir fragmentos arbitrarios mediante una interfaz en memoria para simular interrupciones/lecturas UART; más tarde integrarse con `pyserial` u otra librería elegida. **Velocidad UART, puerto COM, paridad, control de flujo, buffers, pinout y protocolo de reconexión aún no fueron fijados experimentalmente.** No inventar valores por defecto como si fueran un requisito de la placa.

#### `main.py`

Componer subsistemas y ciclo de vida. Debe dejar claro cuál es el proceso de transceiver, cómo se inicializa y qué ocurre si no hay KNX Virtual o si se desconecta el host. Mantenerlo pequeño y no convertirlo en un script con todo el protocolo mezclado.

### 12.4 Evitar complejidad innecesaria

El trabajo es un prototipo de ingeniería, no una plataforma KNX comercial. Evitar crear capas de abstracción, frameworks o decenas de archivos sin necesidad justificada. Priorizar **tests + módulos puros + un cliente de transporte bien definido + simulación limpia de UART**.

---

## 13. Plan de validación de software para Codex

### 13.1 Fase A — Auditoría sin cambios funcionales

**Primera tarea concreta recomendada a Codex:**

1. Inspeccionar estructura real de `KNXBridge`, versión de Python/XKNX y imports.
2. Leer `host_protocol.py`, `knx_bridge_rx_test.py`, `knx_bridge_tx_test.py` y `knx_tx_con_probe.py`.
3. Enumerar funciones reutilizables, código duplicado y posibles defectos sin modificarlos todavía.
4. Comparar lo observado en el código con este contexto. Clasificar discrepancias en: archivo ausente, nombre distinto, comportamiento distinto, limitación actual.
5. Proponer un plan pequeño de refactor y suite de tests.

### 13.2 Fase B — Tests deterministas sin KNX Virtual

Usar `pytest` o el marco de pruebas acordado con el usuario. Vectores mínimos:

| Prueba | Entrada | Resultado esperado |
|---|---|---|
| CRC KVT para RX 0/0/1 | `01 01 2A 09 00 BC 10 01 00 01 E1 00 81 33` | `CRC 0x93AE`, bytes `AE 93` |
| Build KVT | RX ON 0/0/2, seq 00 | `A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E` |
| Parse KVT | mismo frame | `type=1`, `seq=0`, payload TP idéntico |
| CRC inválido | modificar un byte sin recalcular CRC | `parse_host_frame` rechaza |
| cEMI→TP | ON `0/0/2` | `BC 10 01 00 02 E1 00 81 30` |
| cEMI→TP | OFF `0/0/2` | `BC 10 01 00 02 E1 00 80 31` |
| TP→cEMI | feedback ON `0/0/3` | `11 00 BC E0 10 FF 00 03 01 00 81` |
| TP→cEMI | feedback OFF `0/0/3` | `11 00 BC E0 10 FF 00 03 01 00 80` |
| TP check inválido | TP modificado con check viejo | rechazar con error controlado |
| TX_CON KVT | `seq=0x2A,status=0` | `A5 5A 01 03 2A 01 00 00 B7 CD` |
| cEMI confirm positiva | `2E 00 BC E0 10 FF 00 03 01 00 81` | no `CONFIRM_ERROR` |
| Frame KVT fragmentado | un frame dividido en trozos arbitrarios | solo despachar al estar completo |
| Dos frames concatenados | ambos sin separadores adicionales | extraer 2 frames independientes |
| Header roto / bytes de ruido | fragmentación + bytes inválidos | resincronizar con límites |

Agregar cuando corresponda variantes de `VERSION` incorrecta, `TYPE` desconocido, `LENGTH` inconsistente, payload mayor al límite configurado, CRC inválido, valores `SEQ=FF/00`, y protección ante cEMI TP extendidos que la V1 no soporte. **No asumir que `00` dentro del APDU indica fin de trama ni que `A5 5A` no puede aparecer dentro del payload**: es un stream delimitado por encabezado y longitud.

### 13.3 Fase C — Orquestador y confirmación

Especificar y probar con dobles/mocks:

```text
RX L_Data.ind
    → TP
    → KVT RX_IND
    → host_sink

KVT TX_REQ(seq=N, payload=TP)
    → validación TP
    → L_Data.req
    → confirm L_Data.con positiva
    → KVT TX_CON(seq=N,status=00)

KVT TX_REQ(seq=N,...)
    → L_Data.con negativa
    → KVT TX_CON(seq=N,status=01)

KVT TX_REQ(seq=N,...)
    → timeout
    → KVT TX_CON(seq=N,status=02)
```

Casos esenciales: confirmación recibida antes de que empiece la espera, confirmación tardía después de timeout, confirmación duplicada, desconexión durante envío, `SEQ` que se recicla, llegada RX concurrente con TX pendiente. En V1 conviene estudiar el comportamiento **serializado: un TX pendiente** para evitar asociar confirmaciones por orden incorrectamente.

### 13.4 Fase D — Integración con KNX Virtual

Luego de pasar los tests puros:

- Verificar KNX Virtual abierto y ETS cerrado.
- Verificar `current_address = 1.0.255` para esta instalación.
- Pulsar **D4 CH4** y observar `KNX_RX_IND` para `0/0/2`, ON y OFF.
- Simular la solicitud de feedback desde firmware falso por `0/0/3`, verificar su ruta TP→cEMI.
- Comprobar `L_Data.con` y KVT TX_CON.
- Comprobar **D4 en `AL`** en Telegram Tracer y cambio de feedback visual.
- Confirmar que **D7 CH2 permanece desvinculado** de GAs del gateway.

No convertir las pruebas manuales con GUI en dependencia obligatoria de la suite de unit tests; integraciones reales deben quedar separadas y documentadas.

### 13.5 Fase E — UART/STM32 simulada por un canal de bytes

Antes de conectar la placa física, insertar una comunicación host en memoria o virtual que entregue **fragmentos arbitrarios** de stream KVT; demostrar que la STM32 simulada recibe/emite frames completos y que el transceiver interpreta tipos y secuencias correctamente. Luego escoger puerto físico, pinout, velocidades y driver solo tras ver el hardware.

### 13.6 Fase F — Firmware y DALI

Cuando se trabaje en firmware, crear un documento/arquitectura C separado: UART RX/TX, parser KVT, validador trama KNX TP, parser APCI y mapeo por DPT, estado y driver DALI. Las órdenes ON/OFF deberán decidirse a partir de GA y payload **dentro de STM32**, no dentro de Python. Confirmar correspondencia pines/periféricos con KiCad. Definir cómo detectar éxito/error físico DALI y cuándo publicar feedback que represente estado real.

---

## 14. Plan funcional de evolución

### 14.1 V1 switching — caso mínimo ya parametrizado en KNX

```text
GA 0/0/2 — DPT 1.x — GroupValueWrite(0/1) — comando desde D4 CH4
GA 0/0/3 — DPT 1.x — GroupValueWrite(0/1) — estado hacia D4 CH4
```

Lo que falta para llamar al sistema gateway integrado: transformar un `RX_IND(0/0/2)` dentro de STM32 en un comando DALI sobre el bus físico, evaluar el estado apropiado y mandar `TX_REQ(0/0/3)`. Esa parte **no** está probada por los tests Python.

### 14.2 Dimming — fase posterior

Hay recursos preexistentes en el tablero KNX Virtual, entre otros **D4 CH2 `0/0/4` (OnOff) y `0/0/5` (dimming relativo de 4 bits)**, así como **D4 CH5 `0/0/6`, `0/0/7`, `0/0/8`**. Antes de reutilizarlos, revisar objetos y enlaces actuales en ETS, posibles actuadores virtuales D0/D7 y necesidad de desvincularlos si ocupan el canal elegido para el gateway.

Distinguir con precisión:

- **Switching DPT 1.x:** valor binario de encendido/apagado.
- **Dimming relativo DPT 3.x:** órdenes de incremento/decremento/stop, con codificación y semántica específicas; **no** es equivalente a un valor absoluto porcentual.
- **Dimming absoluto DPT 5.001**, si se incorpora: nivel normalizado de 1 byte; requiere una GA/objeto apropiado y mapping explícito a DALI.

Estas familias son referencias conceptuales para diseño futuro, **no** funcionalidades ya implementadas. No usar las GAs `0/0/4`–`0/0/8` como si su mapping a DALI estuviese acordado.

### 14.3 Feedback verdadero y estado persistente

Se habló de que reiniciar la placa idealmente restablezca el estado anterior en la medida compatible con el hardware/sistema. Esto requiere una decisión de firmware y una fuente de verdad clara: estado real de dispositivo DALI, caché local y política de recuperación. No asumir que la confirmación de TX KNX (`L_Data.con`) equivale a haber guardado o aplicado un estado de iluminación.

### 14.4 UI de estado (solo observación)

La UI propia de PC, **si se construye**, debe mostrar estados —ON/OFF, porcentaje de brillo, estado DALI, errores, conexión, etc.— pero **no añadir controles que originen las órdenes principales de la demo**. Las órdenes siguen proviniendo de dispositivos de KNX Virtual y/o entradas locales legítimas en la STM32. UI, logs y diagnóstico son observadores, no sustitutos de la lógica de gateway.

---

## 15. Decisiones abiertas: deben tratarse explícitamente

Esta lista evita que Codex rellene huecos con suposiciones inadvertidas:

1. **Transporte UART físico:** puerto COM, cable/convertidor, niveles reales, pines TX/RX y GND, baudrate, paridad, stop bits, flow control.
2. **Parámetros del parser KVT:** tamaño máximo de payload, longitudes máximas, estrategias de timeout por frame, resync y política de rechazo.
3. **Modelo `KNX_TX_CON`:** status `0x01` y `0x02` diseñados, pero faltan pruebas reales/negativas; política ante errores de IP o desconexiones.
4. **Correlación cEMI ↔ KVT:** un TX pendiente a la vez versus concurrencia, confirmaciones obsoletas, prioridad de ACK/eventos.
5. **Tratamiento de retransmisiones:** reintentos, idempotencia, retransmisiones de comandos absolutos, detección de duplicados y significado de `SEQ`.
6. **Manejo de cEMI con Additional Information y otras tramas:** soportar o rechazar explícitamente; no dar falsa cobertura.
7. **KNX TP extendido:** no hay prueba ni compromiso de soporte completo todavía.
8. **Identidad KNX propia:** no se validó una IA distinta de `1.0.255` para emisor vía tunneling; no inventar una `1.0.10` funcional.
9. **Topología KNX futura:** elegir canales de dimming, feedback adicional y asignaciones definitivas sin reactivar accidentalmente D7/D0 como sustitutos.
10. **Firmware STM32:** parser, scheduler, memoria, buffers, IRQ/DMA, protocolos DALI, estados de error y tests en placa.
11. **Mapping KNX↔DALI:** GAs por luz, short/group addresses DALI, unidades y curvas de regulación, detección de estado.
12. **Almacenamiento/reinicio:** persistencia de valores, resincronización de estados tras reset y frente a cambios externos en DALI.
13. **UI:** arquitectura de telemetría y origen de los datos de estado; modo solo lectura.
14. **Repositorios:** estado real de Git/GitHub, ramas, documentación y convenciones de código. No declarar sincronización con GitHub sin inspección.
15. **Requerimientos físicos:** revisar archivos KiCad/PCB/memoria de hardware antes de afirmar que el aislamiento, pines o alimentación fueron validados.

---

## 16. Decisiones acordadas que NO deben revertirse sin consulta

| Tema | Decisión actual | Justificación |
|---|---|---|
| KNX simulado | KNX Virtual + ETS | No contamos con una red física TP1 para este ensayo |
| Acceso desde PC | XKNX KNXnet/IP Tunneling | Conexión y RX/TX ya demostrados |
| Función de Python | Transceiver/interfaz virtual | Separa acceso a bus de inteligencia del gateway |
| Payload hacia STM32 | Trama KNX TP lógica completa | Firmware se responsabiliza de interpretar KNX |
| Protocolo host | KVT binario, `A5 5A`, V1, CRC16 | UART necesita framing, tipos e integridad |
| Interpretación de GA/DPT | STM32 | Mantiene gateway embebido como cerebro |
| Mapping KNX↔DALI | STM32 | Python no debe decidir función DALI |
| Conmutación KNX | `0/0/2` comando, `0/0/3` estado | Configurado y probado con D4 CH4 |
| D7 CH2 | Desvinculado de ambas GAs | Evita que KNX Virtual actúe por cuenta del gateway |
| Dirección de emisión en prototipo | `1.0.255` del túnel | Es la IA observada y usada en pruebas |
| TX confirm | `L_Data.con` → KVT `TX_CON` | Se requiere distinguir solicitud de confirmación |
| UI de PC | Solo visualización de estados | No convertirla en controlador paralelo |
| Forma de trabajar | Avanzar por capas y probar cada capa | Evita mezclar bugs de transporte, KNX, DALI y hardware |

---

## 17. Historia de decisiones y documentos antiguos: cómo reconciliar el contexto

Se redactaron dos guías extensas en fases anteriores:

- `Guia_KNX_Virtual_DALI_SmartHome_Bridge.md`: guía conceptual del sistema, ETS, KNX, DPT, cEMI, pub/sub, mapping, UI y arquitectura general.
- `Desarrollo_Interfaz_KNX_Virtual_Python_SmartHome_Bridge.md`: historia de la implementación Python inicial, XKNX, recepción cEMI, reconstrucción TP y primera versión de KVT.

Esas guías son útiles para entender el **porqué** de decisiones, pero contienen propuestas que fueron **superadas por ensayos posteriores**. Este archivo maestro **tiene precedencia** respecto de sus apartados antiguos cuando exista conflicto en el estado de la implementación.

**Ejemplos importantes de evolución:**

1. En un principio se discutió transmitir texto/KNX semántico o transportar cEMI hacia STM32. La decisión aplicada y probada finalmente fue **transportar una representación KNX TP completa dentro de KVT**.
2. Los primeros botones y capturas usaban GA `0/0/1`. La demostración propia del gateway se fijó luego en **`0/0/2` comando y `0/0/3` feedback**, tras desvincular D7 CH2.
3. Una propuesta anterior mencionó una IA lógica `1.0.10` para la STM32. **No fue validada**; la interfaz tunneling efectivamente utilizó **`1.0.255`**.
4. El documento antiguo de desarrollo terminaba con TX y feedback pendientes. **Posteriormente se validaron TX crudo, feedback visual y `L_Data.con → KVT TX_CON`**. El estado actualizado está en las secciones 7–11 de este documento.
5. Las funciones de ON/OFF generadas dentro de Python en tests son **simulaciones temporales de STM32**, no un cambio de frontera arquitectónica.

Si hay discrepancia entre un documento histórico y el código real, **inspeccionar pruebas y git history** antes de decidir qué versión es correcta.

---

## 18. Comandos reproducibles y operaciones de diagnóstico

### 18.1 Inicio de entorno

```powershell
cd C:\Users\herna\Documents\KNXBridge
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.venv\Scripts\Activate.ps1
python --version
python -m pip show xknx
```

### 18.2 Ensayos históricos

```powershell
python knx_test.py
python knx_cemi_test.py
python host_protocol_test.py
python knx_bridge_rx_test.py
python knx_feedback_test.py
python knx_bridge_tx_test.py
python knx_tx_con_probe.py
```

**No ejecutar todos sin criterio.** Cada script hace cosas diferentes y varios **envían telegramas a KNX Virtual** que alteran el estado de feedback. Para comparar resultados, anotar versión y estado del simulador, cerrar ETS y usar el Telegram Tracer. `knx_bridge_rx_test.py` es listener permanente y puede requerir `Ctrl+C`.

### 18.3 Captura KNX Virtual / ETS

El XML exportado de ETS, `prueba.xml`, demostró la coincidencia de cEMI RAW que Python capturaba para ON/OFF en `0/0/1`. Se puede usar como fixture histórico si se incorpora en `tests/fixtures/`.

Para las capturas de TX/feedback, los elementos importantes fueron:

```text
KNX Virtual abierto
ETS cerrado
D4 CH4 — cuarta fila
Telegram Tracer (Installation)
GA 0/0/3 en AL de D4
Feedback rojo de D4
XKNX current_address = 1.0.255
```

### 18.4 Cómo informar resultados de ejecución

En cada PR o iteración, Codex debería entregar:

```text
Cambio realizado:
  Qué archivo(s), función(es) y comportamiento(s) cambiaron.

Qué se preservó:
  Contrato KVT, topología y frontera Python/STM32.

Tests ejecutados:
  Comandos exactos, resultados, entorno.

Tests NO ejecutados:
  Especialmente pruebas en KNX Virtual, UART o DALI, si no hay acceso.

Limitaciones conocidas:
  Qué casos se siguen sin soportar.

Próximo paso sugerido:
  La pieza más pequeña que aporta valor, no un rediseño masivo.
```

---

## 19. Primera tarea recomendada para iniciar la nueva sesión con Codex

**No empezar codificando dimming.** En la próxima sesión del repositorio, pedir:

> Leé `PROJECT_CONTEXT_SmartHomeBridge_Codex.md` completo y luego inspeccioná los archivos reales del repositorio. Confirmá qué scripts mencionados existen y qué implementación de `host_protocol.py` se está usando. Sin alterar todavía el comportamiento, armá una tabla de responsabilidades duplicadas, riesgos y pruebas actuales. Después proponé un plan de refactor en incrementos pequeños para extraer `knx_tp.py` y `knx_transceiver.py`, conservar el protocolo KVT byte a byte y automatizar los vectores KNX/KVT probados. La interpretación de GAs, DPT y DALI debe permanecer fuera de Python y dentro del futuro firmware STM32. No hagas cambios hasta explicarme el plan.

Una vez aprobado el plan, implementar primero **funciones puras + pruebas de regresión**, continuar con **captura de cEMI/confirmación** y finalmente integrar **transporte host en memoria/UART**. Esto dará una base comprobable antes de implementar firmware.

---

## 20. Resumen ejecutivo final / fuente de verdad

**Arquitectura:**

```text
        KNX Virtual / ETS6 Demo
                   │
                   │ KNXnet/IP tunneling (127.0.0.1:3671)
                   │ cEMI
                   ▼
          Python / XKNX 3.20.0
        Virtual KNX Transceiver
                   │
             cEMI ↔ KNX TP
                   │
       KVT v1 (A5 5A + framing + CRC16)
                   │
              UART (pendiente)
                   ▼
            STM32F103C8T6
      KNX parser + DPT + mapping + DALI
                   │
              Interfaz DALI
                   ▼
           Dispositivo DALI real
```

**Caso KNX de demostración:**

```text
D4 CH4 (IA 1.0.1)  → GA 0/0/2 = orden ON/OFF
Gateway             → GA 0/0/3 = feedback ON/OFF → D4 CH4
Interfaz KNX/IP usada para TX: IA 1.0.255
D7 CH2 NO debe consumir 0/0/2 ni emitir 0/0/3
```

**Estado exacto:**

```text
[✓] KNXnet/IP ↔ Python
[✓] Recepción cEMI / L_Data.ind
[✓] cEMI → KNX TP
[✓] KVT KNX_RX_IND
[✓] Protocolo KVT con CRC16 probado
[✓] KVT KNX_TX_REQ
[✓] KNX TP → cEMI L_Data.req
[✓] Feedback 0/0/3 recibido por D4
[✓] L_Data.con positivo capturado
[✓] KVT KNX_TX_CON(seq=2A,status=00) construido y parseado
[ ] TX_CON con confirmación negativa y timeout completamente probados
[ ] Correlación robusta de múltiples solicitudes
[ ] Refactor y suite automatizada de regresión
[ ] Puerto UART físico / parser streaming robusto
[ ] STM32 física como extremo KVT
[ ] Firmware parser KNX y mapping KNX↔DALI
[ ] Prueba completa con dispositivo DALI real
[ ] Dimming, canales adicionales, UI de estados
```

**Regla definitiva para Codex:** preservar la arquitectura, **usar evidencia real para afirmar que algo funciona**, transformar los prototipos Python en software modular comprobable y mantener toda la **inteligencia KNX↔DALI en la STM32**.

---

*Fin del contexto maestro. Si cambian la topología de ETS, el contrato KVT, las funciones asignadas a la STM32, las versiones de software o los resultados de pruebas, actualizar este documento junto con el código y los tests correspondientes.*
