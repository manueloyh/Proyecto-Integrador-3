# Firmware de SmartHome Bridge

Referencia del perfil integrado **Gateway_Debug**, con el mapping DALI–KNX, el código, las decisiones de diseño y las pruebas del montaje de dos luces. El último ensayo documentado, del 26/11/2026, confirmó encendido, apagado, dimming mantenido y parada al soltar en A y B desde KNX Virtual. [Informe de validación](../../tests/results/knx-dimming-mantenido-20261126.json).

## Tabla DALI–KNX

En el proyecto ETS «KV v2.5 - demo», el pulsador virtual **D4 (1.0.1)** usa CH4 para A y CH5 para B. Las direcciones **0 y 1** son las direcciones cortas de los drivers DALI. Las direcciones **0/0/n** son direcciones de grupo de KNX.

| Luz | Dirección corta DALI | Canal y objeto ETS de D4 | Dirección de grupo KNX | DPT | Sentido | Comportamiento |
| --- | --- | --- | --- | --- | --- | --- |
| A | 0 | CH4 · objeto 31 | **0/0/2** | 1.001 · 1 bit | KNX → STM32 | ON recupera el último nivel encendido o usa el mínimo al primer encendido. OFF envía apagado al driver 0. |
| A | 0 | CH4 · objeto 32 | **0/0/14** | 3.007 · 4 bits | KNX → STM32 | Subir, bajar y detener la regulación del driver 0. |
| A | 0 | CH4 · objeto 33 | **0/0/3** | 1.001 · 1 bit | STM32 → KNX | Estado ON/OFF derivado de una lectura válida del driver 0. |
| B | 1 | CH5 · objeto 41 | **0/0/6** | 1.001 · 1 bit | KNX → STM32 | ON recupera el último nivel encendido o usa el mínimo al primer encendido. OFF envía apagado al driver 1. |
| B | 1 | CH5 · objeto 42 | **0/0/7** | 3.007 · 4 bits | KNX → STM32 | Subir, bajar y detener la regulación del driver 1. |
| B | 1 | CH5 · objeto 43 | **0/0/8** | 1.001 · 1 bit | STM32 → KNX | Estado ON/OFF derivado de una lectura válida del driver 1. |

Los grupos de mando aceptan **GroupValueWrite**. Si llega un **GroupValueRead** a un grupo de estado, Gateway puede solicitar una nueva observación DALI y enviar **GroupValueResponse** con el resultado válido. Los indicadores de D4 reciben únicamente estado binario. Este perfil no configura grupos de brillo absoluto, diagnóstico ni escenas. En ETS, las seis direcciones se separan de los actuadores virtuales D0 y D7 para que el indicador dependa del gateway. [Mapping en firmware](../../Software/firmware/stm32/App/Config/bench_mapping.h) · [Validación de los objetos y operaciones](../../Software/firmware/stm32/App/Protocol/knx_mapping.c) · [Reconstrucción en ETS](knx-virtual-serial.md#ets-si-hay-que-reconstruir-la-configuración).

### Ejemplos de traducción

- **OFF de A**. Una escritura KNX de valor 0 en 0/0/2 produce una trama DALI dirigida al driver 0, bytes **01 00**. El apagado se verifica consultando el nivel real del driver.
- **Dimming de B**. El valor **0D** en 0/0/7 inicia la subida en el perfil del demo. **05** inicia la bajada. **08** y **00** son Break y detienen el cambio de consigna. Gateway calcula sucesivos niveles válidos y el ejecutor envía tramas dirigidas de nivel de arco directo, **02 NN** para B, donde **NN** es el nivel.
- **Estado de B**. Las consultas dirigidas **03 A0** y **03 90** leen el nivel real y el estado del equipo. Una observación válida permite devolver ON/OFF por 0/0/8. [Implementación de las tramas DALI](../../Software/firmware/bench/p3/p3_commission.c).

El demo transmite pasos relativos de alrededor del 6 %. Con un recorrido de 4 s, aplicar cada paso literalmente limita el movimiento a unos 250 ms. Por eso Gateway_Debug habilita **SHB_KNX_VIRTUAL_HOLD_DIMMING=1** y trata un paso distinto de cero como inicio de una rampa acotada hasta el extremo. Al recibir Break, conserva la última consigna y el driver puede terminar su fade hasta ella. Bajar llega al mínimo encendido. Desde OFF, subir enciende desde ese mínimo y bajar conserva OFF. El código mantiene disponible la interpretación de pasos finitos para otros perfiles. [ADR 0008](../decisions/0008-dimming-mantenido-knx-virtual.md).

## Perfiles y hardware

| Perfil | Uso |
| --- | --- |
| **P3_Debug** | Scanner, diagnóstico, asignación de direcciones y pruebas de iluminación desde GDB. Para reasignar con sus comandos, hay que conectar un solo driver. [Guía P3](banco-p3.md). |
| **Local_Debug** | Prueba autónoma de switches, potenciómetro y DALI. Aísla el camino local del transporte a la PC. [Guía local](control-switch.md). |
| **Gateway_Debug** | Perfil integrado para operar el montaje. Combina las entradas locales, el puente KNX y el ejecutor DALI. [Puesta en marcha](knx-virtual-serial.md). |

| Conexión | Función en el montaje |
| --- | --- |
| **J1 / PA0** | Selecciona **B / DALI 1**. |
| **J2 / PA1** | Selecciona **A / DALI 0**. |
| **J3 / PA4 / ADC1_IN4** | Potenciómetro compartido. El giro horario aumenta el brillo. El extremo antihorario permite OFF. |
| **J7.1 y J7.2** | GND de la STM32 y señal PA3. La ESP32 conecta GND y GPIO27 respectivamente. |
| **J6** | Bus DALI de ambos drivers. PA8 transmite y PB10 recibe en el lado STM32. |

La asignación J1→B y J2→A compensa la colocación física de los switches. Las direcciones de los drivers y las direcciones de grupo KNX son independientes de esa asignación. [Perfil de placa](../../Software/firmware/board_profile.h) · [Cableado de J7](enlace-pa3.md) · [Esquemáticos](../hardware/lectura-esquematicos.md).

## Flujo detallado del firmware

### Arranque y habilitación

1. La STM32 inicia el reloj a **8 MHz** y configura el ADC, los temporizadores DALI, DMA y la recepción serie. FreeRTOS arranca las cuatro tareas.
2. **Task_DALI** inicializa los drivers por separado. Ordena OFF, verifica nivel cero, prepara el fade corto y lee presencia, límites y estado. Al verificar el perfil, informa a Gateway y habilita el canal. Un fallo en A no impide habilitar B si B pasa sus comprobaciones.
3. La PC abre el túnel y envía **HELLO**, consulta **READY** y confirma **ACTIVATE**. La STM32 vincula esa sesión con la dirección individual del túnel. READY indica que finalizaron los primeros intentos de ambos drivers. En operación normal se obtiene **init=3, failed=0** y los canales sanos quedan disponibles.

### De una orden KNX al estado del driver

1. Una pulsación corta en **BR↑ de D4 CH4** envía un GroupValueWrite con valor 1 a **0/0/2**. Python recibe el telegrama, lo encapsula en KVT y la ESP32 lo reenvía a la STM32.
2. **Task_KNX** valida la trama e identifica la dirección de grupo, la operación y el valor. El mapping produce un evento **ON de A**, asociado al driver de dirección corta 0.
3. **Task_Gateway** procesa primero las entradas locales. Para admitir ON, exige que la sesión esté activa, que A esté disponible y que su switch esté deseleccionado. Recupera el nivel guardado en RAM o usa el mínimo leído del driver al primer encendido. Guarda el nuevo **objetivo** y lo publica en el buzón DALI.
4. **Task_DALI** toma la última consigna del canal, transmite su trama dirigida y devuelve un evento **SENT**. Después consulta el nivel y el estado. Puede recibir un nivel intermedio mientras el driver hace fade. Si el driver reporta que sigue en transición, espera y vuelve a consultar dentro del plazo.
5. Con una lectura válida, **Task_Gateway** verifica que la revisión corresponda a la consigna vigente. Genera el feedback de A y **Task_KNX** lo envía por **0/0/3**. Si entretanto cambió la consigna, el resultado de la revisión anterior se descarta. B sigue el mismo recorrido con el driver 1 y sus propios grupos.

Por ejemplo, para el mismo intento A puede tener **objetivo 180**, **nivel enviado 180** y una primera consulta que reporte **176** durante la transición. El indicador KNX se alimenta de una observación válida del driver para la consigna vigente. Una confirmación de transporte, por sí sola, no acredita ese resultado.

### Control local, dimming y desconexión

- **Potenciómetro.** J2 selecciona A y J1 selecciona B. Task_Inputs publica el estado filtrado de J3 y de los contactos. Al seleccionar A, Gateway cancela su rampa KNX y calcula su consigna según la posición actual del pote. Mientras esté seleccionada, A queda bajo control local y B puede admitir órdenes KNX. Al deseleccionar A, conserva su último nivel. DALI agrupa las actualizaciones rápidas usando el último objetivo disponible.
- **Pulsación larga KNX.** Task_Gateway inicia una rampa en la dirección recibida. El recorrido lógico completo se parametriza en 4 s. Break detiene la rampa lógica y el driver puede completar su transición. Cada nueva consigna se limita al rango leído del equipo. El apagado remoto sigue siendo una orden ON/OFF.
- **Fallo o desconexión.** Si vence la sesión, se cancelan las rampas remotas y se conservan los controles locales en los canales operativos. Si falla un driver, DALI invalida ese canal y reintenta su inicialización. El puerto DALI sigue bajo un único ejecutor y una sesión KNX nueva empieza con otra época.

[Orquestación de tareas](../../Software/firmware/stm32/App/Tasks/app_tasks.c) · [Lógica del Gateway](../../Software/firmware/stm32/App/Domain/gateway.c) · [Ejecutor DALI](../../Software/firmware/stm32/App/Services/dali_executor.c).

## Arquitectura y decisiones de diseño

~~~mermaid
flowchart LR
    KV["D4 · KNX Virtual"] <-->|KNXnet/IP| PC["PC · Python y xknx"]
    PC <-->|USB serie| ESP["ESP32 · MicroPython"]
    ESP <-->|J7 · UART de un hilo| STM["STM32 · FreeRTOS"]
    L["J1 / J2 / J3"] --> STM
    STM <-->|J6 · DALI| A["Driver 0 · A"]
    STM <-->|J6 · DALI| B["Driver 1 · B"]
~~~

La PC abre el túnel KNXnet/IP y convierte entre cEMI y la representación lógica KNX TP transportada por **KVT v1**. La ESP32 reenvía los datos entre USB y J7. La STM32 interpreta los grupos, decide qué fuente controla cada luz y usa DALI para aplicar y verificar la consigna. Centralizar el estado permite mantener el control local cuando la PC se desconecta y evita reconciliar dos versiones del estado de cada luz.

El perfil usa HSE directo a **8 MHz** y FreeRTOS con tick de **1 ms**. Se eligieron cuatro tareas estáticas para acotar la memoria y concentrar el estado de cada subsistema en un único dueño.

### Qué hace cada tarea

| Tarea | Prioridad | Pila estática | Qué recibe y qué entrega |
| --- | --- | --- | --- |
| **Task_Inputs** | 2 | 192 palabras | Lee J1/J2 y atiende la conversión ADC de J3 sin bloquear. Aplica el antirrebote y el filtro al procesar las entradas cada 5 ms. Publica una instantánea por luz con el estado de selección, la posición del pote y la detección de OFF. Gateway lee la última instantánea disponible. |
| **Task_KNX** | 2 | 384 palabras | Lee el estado de la sesión PA3 y procesa los bytes KVT recibidos. Valida CRC, tipo de trama y telegrama TP. Traduce los grupos conocidos a eventos para Gateway. Para el retorno, toma una observación autorizada por Gateway, arma TX_REQ y espera su TX_CON correspondiente. |
| **Task_Gateway** | 3 | 320 palabras | Lee primero las entradas locales y el estado de la sesión. Atiende hasta ocho eventos de su cola por vuelta. Resuelve qué fuente puede controlar cada luz, mantiene el último nivel encendido y avanza las rampas según el reloj. Publica consignas por canal, descarta observaciones de revisiones anteriores y prepara el feedback válido. |
| **Task_DALI** | 3 | 512 palabras | Consume consignas y consultas. Inicializa y atiende los drivers por turnos en el mismo bus. Envía DAPC u OFF, consulta nivel y estado, da tiempo al fade y comunica a Gateway los eventos de perfil, transmisión, observación o fallo. Si Gateway todavía no puede recibir un resultado, lo conserva antes de comenzar otra operación. |

Las tres colas estáticas tienen capacidad de **24 eventos** para Gateway, **4 consultas** para DALI y **8 estados** para feedback KNX. Los buzones de entradas y objetivos mantienen el dato más reciente por canal. Esto permite que el driver siga el pote sin acumular cambios que ya perdieron vigencia. El estado de una luz se modifica en Gateway y el bus se usa desde el ejecutor DALI. [Orquestación y colas](../../Software/firmware/stm32/App/Tasks/app_tasks.c) · [Diseño y recursos RTOS](rtos-principal.md).

### Por qué se eligieron esas prioridades

FreeRTOS usa planificación **preventiva** con reparto por turnos entre tareas de igual prioridad que estén listas. Un número mayor tiene preferencia. El tick es de **1 ms** y las cuatro tareas llaman a vTaskDelay(1) después de cada vuelta. Así dejan de estar listas durante la espera y el planificador puede atender las demás. Esto permite avanzar a las tareas de prioridad 2, pero no les garantiza una latencia fija si las de prioridad 3 concentran mucho trabajo. [Configuración del proyecto](../../Software/firmware/stm32/Platform/STM32F103/FreeRTOSConfig.h) · [Prioridades y planificación en FreeRTOS](https://ecos.freertos.org/Documentation/02-Kernel/02-Kernel-features/01-Tasks-and-co-routines/03-Task-priorities).

- **Prioridad 3 para Gateway y DALI.** Gateway actualiza consignas, rampas y disponibilidad por equipo. DALI aplica esas consignas y procesa consultas en el bus compartido. Darles la misma prioridad permite que ambos avancen cuando están listos, sin establecer preferencia fija entre decidir y ejecutar.
- **Prioridad 2 para Inputs y KNX.** Alimentan a Gateway con muestras y eventos. Inputs publica la muestra más reciente y KNX procesa mensajes de un transporte por turnos. Esta elección deja que el camino de actuación se atienda primero, siempre que su trabajo por vuelta esté acotado.
- **Prioridad 0 para Idle.** El diagnóstico de pilas se ejecuta cuando hay tiempo ocioso. Originalmente DALI escaneaba las cuatro pilas en cada vuelta y demoraba la atención de PA3. Se movió a Idle para revisar una pila por turno, con un intervalo mínimo de 250 ms entre escaneos. Con el cambio se verificaron 24 intercambios PA3 correctos con el timeout original de 250 ms. [Ensayo de la corrección de latencia](../../tests/results/pa3-latencia-corregida-20261126.json).

Las prioridades de tarea organizan trabajo de CPU. La generación y captura de los semibits DALI depende de temporizadores, DMA e interrupciones, con su propia temporización. [Justificación para el informe](../../informe/capitulos/06_firmware.tex).

### Prioridad local sobre KNX

Esta es una **regla de control por luz**, implementada dentro de Task_Gateway. Gateway lee la instantánea local antes de procesar el lote de órdenes KNX. Si J2 selecciona A, cancela su rampa remota y las nuevas órdenes KNX de actuación para A se rechazan mientras dure la edición. El resultado se debe al estado de selección de A. Task_Inputs y Task_KNX tienen la misma prioridad de FreeRTOS. B sigue admitiendo órdenes remotas si está disponible y deseleccionada. Al deseleccionar A, conserva su consigna y vuelve a aceptar órdenes nuevas. [Arbitraje por canal](../../Software/firmware/stm32/App/Domain/gateway.c).

### Control local

Al seleccionar una luz, esta adopta la posición actual del potenciómetro. Puede haber un salto si su nivel anterior era distinto. Al deseleccionarla conserva su última consigna, incluido OFF. Si se seleccionan ambas, las dos siguen la perilla con sus propios límites. La selección local tiene prioridad sobre las órdenes KNX para ese canal. Los cambios del pote no actúan sobre una luz deseleccionada.

La calibración emplea ADC **30–2000**, sentido invertido por software para subir en sentido horario, media de cuatro muestras, antirrebote de **30 ms** e histéresis en torno a OFF. Después de arrancar o recuperar el canal, el contacto debe verse abierto antes de entrar en edición. La última consigna se guarda en RAM durante el funcionamiento. [Entradas y comportamiento](rtos-principal.md#entradas-y-comportamiento).

### Ejecutor DALI

Cada driver se inicializa por separado. El firmware ordena OFF, comprueba el nivel observado y lee el perfil del equipo, incluidos MIN, MAX, estado y fade. Configura el fade corto de código 1, con una referencia nominal de **0,707 s**, mediante una escritura solo si hace falta. Se eligió para suavizar los cambios discretos de brillo conservando una respuesta rápida. El perfil lee los límites de cada driver y usa un comando OFF separado.

**TIM1 y DMA** generan los semibits nominales de unos **417 µs** por PA8, una resolución menor que el tick de FreeRTOS. **TIM2 CH3** captura los flancos invertidos en PB10 y **CH4** programa el armado de recepción al terminar TX. Las tareas pueden ceder CPU sin desplazar la temporización de cada semibit. El ejecutor serializa los envíos, consulta el nivel y el estado y puede recuperar un canal sin indisponer por software al otro. **Consigna**, **nivel enviado** y **nivel observado** se distinguen durante toda la operación. [Detalles y presupuestos del ejecutor](rtos-principal.md#ejecutor-y-periferia-dali).

### Transporte, READY y fallos

J7 expone una sola señal hacia PA3. Usar UART **half duplex**, open drain, **38.400 bit/s, 8N1** permitió mantener el PCB. La ESP32 atiende un intercambio a la vez y usa un timeout de **250 ms** con la STM32. El puente USB usa serie a **115.200 bit/s**. KVT distingue indicaciones recibidas (**RX_IND**), órdenes de transmisión (**TX_REQ**), confirmaciones (**TX_CON**) y control de sesión (**STATUS/ERROR**).

El host negocia **HELLO → READY → ACTIVATE**. READY indica que terminaron los primeros intentos de inicialización en ambos canales. Para el arranque normal se espera **init=3, failed=0**. Cada canal habilita su operación según su perfil válido. Si se interrumpen los intercambios válidos, el plazo de sesión de **3 s** limita cuánto puede seguir activa la sesión remota. El cierre cancela las rampas KNX. Al relanzar el puente se crea otra época y se aceptan órdenes nuevas. Una confirmación TX_CON positiva corresponde al enlace KNX. El feedback de la luz procede del driver DALI. [Contrato de sesión y formatos](../decisions/0007-ready-error-kvt-pa3.md).

## Protocolo y traducción KNX–DALI

La traducción ocurre en la **STM32** y tiene dos pasos. Primero identifica la luz y la acción a partir del telegrama KNX. Después convierte la decisión de Gateway en una trama DALI dirigida al driver. **KVT v1** transporta el telegrama KNX lógico entre la PC y la STM32. **SB v1** es el sobre de transporte que permite intercambiar esos bytes a través de la ESP32.

| Capa | Qué lleva | Dónde se procesa |
| --- | --- | --- |
| **KNXnet/IP tunneling y cEMI** | Telegrama de grupo KNX con origen, destino, operación y valor. | KNX Virtual y Python con xknx. |
| **TP lógico dentro de KVT v1** | Trama KNX estándar con sus bytes de control, direcciones, datos y checksum. | Python adapta cEMI ↔ TP. La STM32 interpreta el TP recibido y genera el TP de feedback. |
| **SB v1 sobre USB y UART** | Una solicitud o respuesta correlacionada por secuencia y época, con datos KVT o control del enlace. | Python, ESP32 y STM32. En USB son líneas ASCII. En J7 son bytes binarios. |
| **DALI** | Tramas dirigidas de dos bytes para actuar o consultar y respuestas de un byte cuando corresponde. | La STM32 y los LCM-40DA, a través del bus que sale por J6. |

### KNX. Telegramas de grupo y formato de datos

KNX permite que dispositivos intercambien valores por **direcciones de grupo**. En este montaje, **1.0.1** identifica individualmente al pulsador virtual D4. **0/0/2** identifica la función ON/OFF de A. Un telegrama enviado a ese grupo puede llegar a los objetos asociados en ETS. El grupo de feedback es distinto, **0/0/3**, para que el indicador de A pueda reflejar el estado reportado por el gateway. Los LCM-40DA se identifican por sus direcciones cortas DALI.

El mensaje de enlace viaja por el túnel IP en formato **cEMI**. Una indicación **L_Data.ind** llega a Python cuando se recibe un telegrama. **L_Data.req** pide transmitir y **L_Data.con** informa el resultado a nivel de enlace. El cEMI de datos incluye un código de servicio, una longitud de información adicional, esa información si existe y los campos del mensaje, con bytes de control, direcciones, longitud y TPDU. Python lo adapta al siguiente formato TP lógico antes de construir KVT. En el montaje, KNX Virtual aporta el lado KNX por IP y el bus cableado de la placa es DALI. [Monitor de grupos y campos de KNX](https://support.knx.org/hc/es/articles/360018712880-Monitor-del-Bus-Monitor-de-Grupos-y-Monitor-ETS-de-Actividad-del-Bus) · [Conversión TP y cEMI](../../Software/python/KNXBridge/knx_tp.py).

~~~text
Control (1 B) | Origen individual (2 B) | Destino (2 B) |
Tipo de destino, contador de saltos y longitud (1 B) | TPDU (variable) | Checksum TP (1 B)
~~~

En el ejemplo ON de A que aparece más abajo, **BC** es el control, **10 01** codifica el origen 1.0.1 y **00 02** el destino 0/0/2. **E1** indica destino de grupo, contador de saltos 6 y longitud codificada 1. **00 81** contiene TPCI/APCI y el valor compacto de la orden. **30** completa el checksum. El firmware comprueba que el XOR de toda la trama TP, incluido ese byte, sea **FF**. El perfil de aplicación admite telegramas TP estándar de grupo para las funciones de la tabla.

| Contenido | Qué significa en este firmware |
| --- | --- |
| **APCI GroupValueWrite** | Envía un valor. En los grupos de mando, la STM32 lo interpreta como ON/OFF o dimming relativo. Para feedback espontáneo, la STM32 puede escribir el estado en un grupo de feedback. |
| **APCI GroupValueRead** | Pide el valor actual del grupo. El gateway puede solicitar una consulta DALI nueva para contestar una lectura del grupo de feedback, según la disponibilidad del canal. |
| **APCI GroupValueResponse** | Responde a una lectura de grupo. El firmware lo usa en el retorno de una consulta válida, con la misma dirección de grupo. |
| **DPT 1.001** | Un bit de estado. 0 = OFF, 1 = ON. Los datos caben en el campo compacto de la TPDU. |
| **DPT 3.007** | Cuatro bits. El bit alto indica subir o bajar y los tres inferiores codifican el paso. Paso cero significa Break. Por ejemplo, **0D** y **05** tienen el mismo paso y sentidos opuestos. **08** y **00** detienen. |

El número de DPT se configura en ETS y el mapping del proyecto determina cómo interpretar los bits de cada grupo. Por eso, un cero escrito en el grupo ON/OFF significa apagar, mientras que un cero en el de dimming relativo significa detener. [Cómo ETS interpreta el DPT](https://support.knx.org/hc/en-us/articles/360018986080-Decoding-telegrams) · [Decodificador TP](../../Software/firmware/stm32/App/Protocol/knx_protocol.c) · [Mapping de grupos](../../Software/firmware/stm32/App/Protocol/knx_mapping.c).

### DALI. Órdenes, niveles y respuestas en el bus físico

DALI usa un bus de **dos hilos** compartido por los drivers. La STM32 actúa como controlador. Puede enviar una orden a un driver por dirección corta. DALI también admite grupos y broadcast. En la operación normal del montaje, las órdenes para A y B son dirigidas y el ejecutor controla el acceso al bus. [Direccionamiento y funciones de DALI](https://www.dali-alliance.org/dali/keyfeatures.html).

~~~text
STM32 → driver     Inicio | Dirección y selector (8 bits) | Nivel u opcode (8 bits) | 2 tiempos de bit en reposo
Driver → STM32     Inicio | Dato de respuesta (8 bits)                           | 2 tiempos de bit en reposo
~~~

Es el formato de **16 bits de datos** de ida y **8 bits de datos** de vuelta usado con los LCM. DALI transmite a **1.200 bit/s**, MSB primero y con codificación **Manchester**. La transición en la mitad del bit representa su valor. Un bit dura unos **833 µs** y cada semibit unos **417 µs**. El driver contesta en una ventana posterior cuando la orden es una consulta. En el montaje, TIM1/DMA genera los semibits y TIM2 captura los flancos de la respuesta. [Tramas y temporización DALI](https://ww1.microchip.com/downloads/en/Appnotes/00811a.pdf).

En una trama dirigida por dirección corta, el primer byte se calcula como **dirección × 2 + selector**. El selector **0** indica **DAPC** (Direct Arc Power Control) y el segundo byte es el nivel. El selector **1** indica que el segundo byte es un opcode. Ese opcode puede ordenar una acción o pedir un dato.

| Operación | A, dirección 0 | B, dirección 1 | Qué hace o devuelve |
| --- | --- | --- | --- |
| DAPC, nivel 180 | **00 B4** | **02 B4** | Fija el objetivo de nivel 180, sujeto a límites y fade. 180 es un código de nivel, no un porcentaje. |
| OFF | **01 00** | **03 00** | Pide apagado. |
| QUERY ACTUAL LEVEL | **01 A0** | **03 A0** | El driver devuelve un byte de nivel. Si devuelve **B4**, reporta 180. |
| QUERY STATUS | **01 90** | **03 90** | Devuelve un byte de estado, con flags como luz encendida, fade en curso y fallos. |
| QUERY MAX / MIN LEVEL | **01 A1 / 01 A2** | **03 A1 / 03 A2** | Devuelve los límites que Gateway usa al calcular consignas. |

Enviar DAPC u OFF por sí solo registra una transmisión. Para verificar, el ejecutor consulta **ACTUAL LEVEL** y **STATUS**. Esa respuesta permite distinguir entre una transición en curso, una consigna confirmada y un fallo. Gateway usa la observación vigente para publicar el estado KNX. [Codificación y consultas en el código](../../Software/firmware/bench/p3/p3_commission.c) · [Verificación en el ejecutor](../../Software/firmware/stm32/App/Services/dali_executor.c).

### KVT v1

~~~
A5 5A | VERSION (1 B) | TYPE (1 B) | SEQ (1 B) | LENGTH (2 B, LE) | PAYLOAD (N B) | CRC16 (2 B, LE)
~~~

La versión es **01**. En el perfil usado por PA3, el payload admite hasta **32 bytes** y la trama completa hasta **41 bytes**. El CRC usa polinomio **0x1021** e inicialización **0xFFFF**. Se calcula desde VERSION hasta el final del payload. La trama KNX TP encapsulada conserva su checksum propio.

| TYPE hex | Nombre | Sentido y función |
| --- | --- | --- |
| **01** | RX_IND | PC → STM32. Indicación KNX recibida por el túnel. El payload es una trama TP lógica completa. |
| **02** | TX_REQ | STM32 → PC. Solicitud de enviar una trama TP lógica hacia KNX, por ejemplo, el feedback. |
| **03** | TX_CON | PC → STM32. Resultado de TX_REQ con el mismo SEQ. Payload de un byte: 00 confirmación positiva del enlace KNX, 01 negativa, 02 timeout. |
| **04** | ERROR | Bilateral. Lleva motivo, certeza y secuencia de referencia. Cierra la sesión operativa cuando corresponde. |
| **05** | Control y STATUS | PC → STM32 para HELLO, QUERY, ACTIVATE y CLOSE. STM32 → PC para estado de sesión, READY y máscaras de inicialización. |

[Formato KVT en C](../../Software/firmware/stm32/App/Protocol/kvt.c) · [Contrato READY/ERROR y confirmaciones](../decisions/0007-ready-error-kvt-pa3.md).

### Sobre SB v1 y enlace de un hilo

~~~
53 42 | VERSION (1 B) | OP (1 B) | SEQ (4 B, LE) | ÉPOCA (4 B, LE) | LENGTH (1 B) | PAYLOAD | CRC16 (2 B, LE)
~~~

**53 42** representa SB en ASCII. SB tiene su propia longitud, secuencia y CRC. Por USB a **115.200 bit/s** cada sobre se expresa como una línea **SB1 <hexadecimal>** terminada en salto de línea. La ESP32 pasa los bytes del sobre por J7 a **38.400 bit/s, 8N1, open drain**, con un intercambio en curso. El protocolo deja la línea libre entre turnos y la ESP32 verifica su eco antes de esperar la respuesta.

La operación **03** envía un KVT a la STM32 o hace un sondeo con payload vacío. La respuesta **83** incluye STATUS y, cuando corresponde, un TX_REQ o un ERROR KVT adicional. Python sondea para recoger mensajes que la STM32 tenga pendientes, ya que la STM32 responde por turnos. INFO **01** identifica la ESP32 y **02/82** se usa para el diagnóstico con la STM32. La secuencia SB de 32 bits correlaciona cada intercambio y la época identifica la sesión. En KVT, la secuencia de 8 bits correlaciona TX_REQ con TX_CON. Las tramas de control de sesión usan el byte bajo de la secuencia SB como SEQ KVT. [Formato SB en C](../../Software/firmware/stm32/App/Protocol/bridge_wire.c) · [Transporte USB](../../Software/python/esp32_transport.py).

### Ejemplo byte a byte. Encender A desde D4

Ejemplo de RX_IND con secuencia KVT 00. Se muestra la trama KVT ya extraída del sobre SB.

~~~text
A5 5A 01 01 00 09 00 | BC 10 01 00 02 E1 00 81 30 | FD 3E
~~~

- **A5 5A 01 01 00 09 00** es la cabecera KVT. Versión 01, tipo RX_IND 01, secuencia 00 y longitud 9 en little-endian.
- **BC 10 01 00 02 E1 00 81 30** es la trama TP lógica. **10 01** es la dirección individual de D4 (**1.0.1**), **00 02** es el grupo **0/0/2**, **81** codifica GroupValueWrite con valor **1** en este mensaje y **30** es su checksum.
- **FD 3E** es el CRC KVT **0x3EFD** en little-endian.
- El parser verifica KVT y TP. El mapping usa **0/0/2 + escritura de 1 bit** para producir ON de A. Para DPT 3.007 usa los 4 bits de dirección y paso. La dirección del grupo determina el tipo esperado por el perfil.
- Si Gateway recupera, por ejemplo, el nivel **180 (B4 hex)**, el ejecutor envía **00 B4**. Para nivel directo, el primer byte es la dirección corta desplazada un bit a la izquierda. A usa **00** y B **02**. Para órdenes como OFF y consultas se activa el bit bajo de ese primer byte. A usa **01** y B **03**. Así, OFF de A es **01 00** y su consulta de nivel real es **01 A0**. Si se trata del primer ON tras inicializar, el nivel de la trama será el mínimo leído.
- Tras una observación válida, la STM32 emite **TX_REQ** con el feedback de A a **0/0/3**. Python lo convierte a **L_Data.req** y usa la dirección individual asignada por el túnel. **L_Data.con** del enlace determina TX_CON. Si el origen fue un GroupValueRead sobre el grupo de feedback, la STM32 puede responder con **GroupValueResponse** tras una consulta DALI válida.

[Decodificación TP en STM32](../../Software/firmware/stm32/App/Protocol/knx_protocol.c) · [Transceiver de la PC](../../Software/python/KNXBridge/knx_transceiver.py) · [Codificación DALI](../../Software/firmware/bench/p3/p3_commission.c).

El perfil actual admite ON/OFF, dimming relativo y feedback binario para dos equipos. Una escena KNX de un byte requeriría ampliar el mapping y sus pruebas. DALI se maneja como un bus físico separado, con sus propias direcciones cortas y confirmación por consulta.

## Dónde está el código

| Módulo | Qué revisar |
| --- | --- |
| [main_v1.c](../../Software/firmware/stm32/Platform/STM32F103/main_v1.c) y [board.c](../../Software/firmware/stm32/Platform/STM32F103/board.c) | Arranque, reloj y periféricos. |
| [app_tasks.c](../../Software/firmware/stm32/App/Tasks/app_tasks.c) | Creación de tareas, colas, política de dimming del demo y ejecución del ciclo de cada tarea. |
| [local_inputs.c](../../Software/firmware/stm32/App/Services/local_inputs.c), [gateway.c](../../Software/firmware/stm32/App/Domain/gateway.c) y [brightness.c](../../Software/firmware/stm32/App/Domain/brightness.c) | Entradas, arbitraje, consignas por equipo y escala de brillo. |
| [dali_executor.c](../../Software/firmware/stm32/App/Services/dali_executor.c) y [helpers P3](../../Software/firmware/bench/p3/p3_commission.c) | Inicialización, direccionamiento, comandos y consultas del driver. |
| [host_pa3.c](../../Software/firmware/stm32/Platform/STM32F103/host_pa3.c), [host_control.c](../../Software/firmware/stm32/App/Services/host_control.c) y [kvt.c](../../Software/firmware/stm32/App/Protocol/kvt.c) | Canal físico PA3, apertura de sesión y framing KVT. |
| [main.py de ESP32](../../Software/firmware/esp32_bridge/main.py), [knx_serial_bridge.py](../../Software/python/knx_serial_bridge.py) y [serial_gateway.py](../../Software/python/KNXBridge/serial_gateway.py) | Reenvío entre USB y PA3, arranque del puente y coordinación del túnel. |

## Operación y evidencia

Para grabar, elegí **Gateway_Debug** en STM32CubeIDE. El ELF se llama **smarthouse_bridge_gateway.elf**. Usá el perfil **GDB Hardware Debugging → smarthouse_bridge Gateway OpenOCD**, con el servidor externo en **127.0.0.1:3333**. Si la STM32 y la ESP32 ya están programadas, el arranque diario solo requiere el montaje alimentado, KNX Virtual con el proyecto descargado y el puente Python. Para probar KNX, dejá deseleccionados ambos switches. [Comandos de carga, arranque y recuperación](knx-virtual-serial.md).

- **En placa**, se observaron cuatro tareas avanzando a 8 MHz y panic=0. El diagnóstico de pilas se trasladó a idle para que el escaneo no retrasara el enlace. Después se registraron 24 intercambios PA3 correctos con el timeout original. Una serie de 20 intercambios midió entre 82 y 101 ms desde la PC. [Ensayo de tareas](../../tests/results/gateway-reloj-tareas-avance-20261126.json) · [Ensayo de PA3](../../tests/results/pa3-latencia-corregida-20261126.json).
- **En el montaje final probado**, el control local funcionó en las dos luces y se confirmó que el brillo aumenta en sentido horario. Desde KNX Virtual se confirmó switching independiente, regulación mantenida y parada al soltar en ambos canales. [Control local](../../tests/results/pote-sentido-horario-aceptacion-20261126.json) · [Control KNX](../../tests/results/knx-dimming-mantenido-20261126.json).
- **En software**, las pruebas nativas cubren dominio, parser, ejecutor, PA3 y cuerpos de tareas. Las suites Python ejercitan la adaptación y el transporte. Los dobles verifican lógica y regresiones. Los ensayos en placa verifican el comportamiento físico en las condiciones registradas. [Cómo repetir las pruebas](rtos-principal.md#pruebas-y-siguiente-ensayo).

La campaña física completa de recuperación ante reset, desconexión USB, pérdida de sesión y fallos DALI sigue pendiente. Los 4 s del dimming y los 0,707 s del fade describen parámetros del diseño. La duración óptica no se midió.

## Escenas propuestas

La idea es asignar una dirección KNX nueva de **control de escena DPT 18.001** y usar botones propios de KNX Virtual. Para un preset fijo, la STM32 podría ordenar **GO TO SCENE** y cada driver recuperaría su nivel guardado. Si solo una luz admite control remoto, el ejecutor dirigiría el comando a ese driver para respetar la selección local. Para un efecto, la STM32 recibiría una sola activación y calcularía los cambios de nivel dentro de Gateway, con Task_DALI como único ejecutor. Para el primer ensayo, se propuso una respiración de **6 s**, un intermitente lento de **1 s encendido y 1 s apagado**, y una orden de detener y recuperar el nivel previo. Una orden manual aceptada o una selección local cancelarían el efecto en ese canal. Los tiempos son valores iniciales para probar en banco. La función y su mapping de ETS siguen por implementar. Para el primer ensayo, la respiración abarcaría aproximadamente del 20 % al 70 % del recorrido útil, con consignas cada 200 ms. CH7 y CH8 de D4 son candidatos para los botones de escena si la configuración de ETS lo permite. El diseño debe conservar el último nivel manual por separado y comprobar con reloj simulado la fase, la parada y la prioridad local. [D4 KliX](https://support.knx.org/hc/en-us/articles/4505424169874-D4-KliX) · [DPT 18.001](https://support.knx.org/hc/es/article_attachments/15392631105682).
