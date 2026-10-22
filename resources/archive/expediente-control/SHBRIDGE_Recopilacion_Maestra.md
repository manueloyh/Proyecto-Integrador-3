# SHBRIDGE / SmartHome Bridge — Recopilación maestra del proyecto DALI

Fecha de corte: 15 de septiembre de 2026. Proyecto Integrador 3, Universidad ORT Uruguay.

Este documento reúne la información recuperada de las conversaciones, los documentos de trabajo, el anteproyecto, los archivos KiCad, las listas de materiales, las revisiones de montaje, el cronograma y la captura KNX. Conserva las decisiones actuales y explica cómo se llegó a ellas. Los archivos originales recuperados acompañan esta recopilación en el paquete de fuentes.

**Alcance de la recopilación:** es exhaustiva respecto del material recuperado, pero no constituye una exportación íntegra de todos los chats. Algunas conversaciones sólo están disponibles como fragmentos. Cuando falta una confirmación, un resultado de ensayo o la versión definitiva del pedido, se indica expresamente. La existencia de un archivo llamado «FINAL», una aprobación anterior del asistente o una propuesta de arquitectura no prueban por sí solas que se haya fabricado, comprado o ensayado esa versión.

Se usan estas distinciones: **decisión** es una elección explícita del proyecto; **archivo** es un dato comprobado en un documento o diseño recuperado; **histórico** es una alternativa o versión anterior; **pendiente** es una cuestión cuyo cierre no aparece; **inferencia** es una conclusión de esta consolidación al contrastar fuentes. Los códigos F y C remiten al registro de fuentes del final.

## Índice

1. Identidad, objetivo y estado reconstruido.
2. Evolución de la idea y decisiones de alcance.
3. Arquitectura y responsabilidades.
4. Alimentación y dominios eléctricos.
5. Microcontrolador, pines y conectores.
6. Entradas universales.
7. Fuente del bus e interfaz DALI.
8. KiCad, PCB, auditorías y fabricación.
9. BOM y evolución de componentes.
10. KNX Virtual, ETS y prueba registrada.
11. cEMI, telegrama KNX y transceiver simulado.
12. Mapeo, estados y UI.
13. Firmware, pruebas y pendientes.
14. Anteproyecto, equipo, cronograma y criterios de éxito.
15. Decisiones que no deben perderse y discrepancias abiertas.
16. Registro de fuentes e inventario de archivos.

## 1. Identidad, objetivo y estado reconstruido

El proyecto aparece como **SmartHome Bridge**, **SHBRIDGE V1.0** y **SHBRIDGE1.0**. Corresponde a Proyecto Integrador 3 de Ingeniería en Electrónica y Telecomunicaciones de la Universidad ORT Uruguay. El anteproyecto de septiembre identifica a Agustina Crosa, Hernán Ochoteco y Manuel Oyharzabal, con Nicolás Cremona y Diego Sáez como tutores. [F05]

La definición que mejor reúne el hardware y las decisiones recientes es: **gateway embebido entre una red KNX simulada y una red DALI real, con entradas locales convencionales para controlar también la iluminación desde la propia placa**. El microcontrolador interpreta los mensajes y las entradas, mantiene las correspondencias entre funciones y dispositivos, genera comandos DALI y procesa respuestas o estados. [F01, F05, F06, C03]

La parte DALI incluye desarrollo electrónico propio: regulación y limitación de la alimentación de bus, interfaz de transmisión, interfaz de recepción, aislamiento funcional y PCB. El lado KNX se representa por software y comunicación digital con el microcontrolador. **No se conecta un bus KNX TP1 físico a esta V1.** La certificación KNX o DALI-2 y la implementación de todas las funciones de ambos estándares están fuera del alcance académico. [F01, F05]

| Área | Estado que permite afirmar la evidencia |
|---|---|
| Hardware | Diseño KiCad y archivos de fabricación recuperados; liberación histórica como V1 de laboratorio. |
| Validación física | No se recuperaron mediciones de una placa ensamblada ni una demostración DALI real. |
| Pedido JLCPCB | Preparación de BOM/CPL/Gerbers, revisiones y consulta de producción sobre D3 documentadas; no se recuperó el cierre completo del pedido. |
| Simulación KNX | ETS6 Demo y KNX Virtual utilizados; captura de dos telegramas ON/OFF disponible. |
| Python/STM32 | Arquitectura discutida; no se recuperó un programa Python de este puente ni firmware STM32 ejecutable que demuestre integración. |
| Transceiver de referencia | Se pidió estudiar NCN5121 el 14/09, después de la guía cEMI. Investigación completa posterior no recuperada. |
| Documentación | Anteproyecto, guía conceptual, handoffs, auditorías, BOM y Gantt disponibles. |

**Tres asuntos requieren especial atención al retomar:** el hardware de J7 se diseñó sólo para RX, mientras la arquitectura reciente exige retorno al PC; el pedido real podría incorporar transistores distintos de los que aún figuran en la BOM del 07/09; y el paquete de ensamblaje excluye seis borneras pese a la preferencia de no realizar soldaduras manuales. Son discrepancias identificadas, no cambios aplicados por esta recopilación. [F08–F12, C02, C03]

## 2. Evolución de la idea y decisiones de alcance

### 2.1 Origen: teclas convencionales e interfaz propia

La conversación conservada de los días 22–24 de agosto partió de aprovechar teclas mecánicas de una vivienda y desarrollar una interfaz propia para el control domótico. Se pidió diseñar la electrónica desde cero, entender la utilidad para el usuario, elaborar una lista de compras y practicar diseño de PCB, inicialmente con Altium. También se quiso distribuir trabajo interesante entre electrónica, protocolos y firmware. El interés en hardware propio y controles convencionales precede al gateway KNX↔DALI. [F00]

Se estudiaron el puente rectificador, los aisladores, el transistor de transmisión, el zener de recepción, la protección TVS y una posible alternativa con varistor, los filtros y el comportamiento térmico. Entre las propuestas tempranas aparecieron PC817, 6N137/TLP2362, MJE340, MPSA42, IRF840 y P6KE24CA/P6KE30CA. **Son antecedentes exploratorios; no componen la BOM de SHBRIDGE V1.0.** La transcripción contiene recomendaciones y afirmaciones técnicas que luego se acotaron o sustituyeron; se conserva como registro, no como una especificación validada. [F00]

El 24/08 se aclaró una duda fundamental: la instalación doméstica convencional no aporta automáticamente los dos conductores de comunicación DALI. La intención de no modificar el cableado motivó una rama alternativa inalámbrica con ESP32, ESP-NOW/MQTT/Zigbee, alimentación local y receptor junto a la luminaria. Después se pidió volver a la hipótesis de una instalación DALI y explorar un banco de pruebas sin conectar una vivienda. Esa rama inalámbrica no debe confundirse con la V1 finalmente elegida. [F00]

Se preguntó por productos comparables y aparecieron ejemplos de acopladores de pulsadores o entradas DALI de Simon, Helvar, Lunatone, Siemens y Sunricher. El registro conserva sus nombres y enlaces, pero esta recopilación no actualiza sus catálogos, precios ni prestaciones. La existencia de productos comerciales se trató como contexto para justificar el aprendizaje de electrónica, firmware y protocolos; no hay un estudio económico que demuestre menor costo de SHBRIDGE. [F00]

### 2.2 Reformulación del 27 de agosto

El pedido de investigación del 27/08 definió con más precisión la intención: transformar interruptores, pulsadores, potenciómetros y otras entradas en mensajes DALI o KNX, con recepción de respuestas y diagnóstico. Se excluyó expresamente reducir la idea a «switch → ESP32 → relé → Wi-Fi». El objetivo inicial era un MVP de laboratorio, sin controlar todavía una casa real. [F04]

Se plantearon preguntas sobre control devices, control gear, buses físicos, alimentación, polaridad, direccionamiento, grupos, escenas, dimming, estados, ETS, simuladores y certificación. También se pidió distinguir el cable entre un contacto y la placa, la comunicación entre nodos, la comunicación con la luminaria y la eventual conexión con una aplicación. [F04]

Otra necesidad explícita fue evitar contradicciones entre la posición de un interruptor físico y el estado real de una luz modificada desde otro origen. Se distinguieron estado físico de la tecla, orden deseada, estado informado por el actuador y sincronización tras cambios remotos o resets. En un potenciómetro, su posición mecánica puede quedar desactualizada respecto del nivel remoto. No se recuperó una política final de arbitraje para resolver ese caso. [F04]

### 2.3 Del circuito AN1465 a la referencia TI

El 03/09 se elaboró una BOM exploratoria basada en **Microchip AN1465**, con componentes originales, alternativas actuales y disponibilidad local. Incluía una NUCLEO-G0B1RE como candidata, ESP32 como alternativa, TCLT1000, PC817, 6N137, MMBT2222A/PN2222A, PZT2222A/BD139 y distintos puentes y zeners. Las referencias de aquella tabla no coinciden con las referencias actuales del esquema. [F13]

El diseño final del front-end y fuente DALI pasó a apoyarse en **Texas Instruments TIDA-010963**, con LM317, limitador con FMMT620, ISOM8110 y PSSI2021. La Bluepill STM32F103C8T6 quedó elegida como módulo de procesamiento. AN1465 y DALI Click permanecen como antecedentes y material de consulta. [F01–F03, F14]

### 2.4 Cronología resumida

| Fecha | Hito recuperado | Lectura actual |
|---|---|---|
| 22–24/08/2026 | Teclas mecánicas, PCB propia, DALI, estudio de componentes y rama inalámbrica. | Origen de la idea; no BOM final. |
| 27/08/2026 | Investigación estructurada de SmartHome Bridge y MVP bidireccional. | Base de requisitos. |
| 03/09/2026 | BOM AN1465/local y Blueprint corregido. | Documentación temprana. |
| 03/09/2026 | Se declara que la fuente DALI propia es parte del proyecto, desde DC aislada externa. | Decisión de alcance vigente. |
| 05/09/2026 | Handoff de arquitectura: Bluepill, tres entradas, dos fuentes, TIDA; KNX sólo RX. | Base del hardware, con alcance KNX histórico. |
| 06/09/2026 | Auditoría inicialmente «NO FABRICABLE» por Q3. | Veredicto sustituido el mismo día. |
| 06/09/2026 | Liberación «FABRICABLE como prototipo de laboratorio». | Cierre documental vigente de esa revisión. |
| 06–07/09/2026 | BOM revisada, metadatos KiCad, Gerbers y sucesivas versiones CPL. | Preparación para fabricación. |
| 10/09/2026 | Anteproyecto y Gantt; se insiste en integrar las entradas locales al relato. | Gateway más control local. |
| 10/09/2026 | Se propone y aprueba en una respuesta el NSS1C201LT1G/C152544 para Q2/Q3/Q4. | No se recuperó confirmación de su aplicación al pedido. |
| 14/09/2026 | Prueba ETS/KNX Virtual; ON/OFF en `prueba.xml`. | Evidencia experimental del lado virtual. |
| 14/09/2026, 17:27 UTC | Se guarda la guía basada en cEMI por UART. | Versión anterior a la decisión siguiente. |
| 14/09/2026, después de la guía | Preferencia por telegrama KNX, Python como interfaz/transceiver simulado. | Dirección arquitectónica más reciente. |
| 14/09/2026, 18:23 UTC | Pedido de estudiar NCN5121 antes de cerrar arquitectura y escribir Python. | Último paso concreto recuperado de esa discusión. |

## 3. Arquitectura y responsabilidades

La estructura funcional reciente relaciona el ecosistema virtual KNX con la red física DALI mediante el microcontrolador. El programa de PC hace de interfaz de transporte y adaptación de representación. **La interpretación funcional y el mapeo KNX↔DALI pertenecen a la STM32.** [F06, C03]

```mermaid
flowchart TB
    E["ETS: configuración y diagnóstico"] --> K["KNX Virtual"]
    K <-->|"KNXnet/IP"| P["Python: interfaz KNX virtual"]
    P <-->|"UART: contrato pendiente de cierre"| M["STM32: parser, mapeo y estados"]
    L["Contactos, reóstatos y señal analógica"] --> I["Acondicionamiento de entradas"]
    I --> M
    M <-->|"TX y RX digitales"| F["PHY DALI aislado"]
    F <--> B["Bus y dispositivos DALI reales"]
    S["24 V externos y fuente DALI propia"] --> B
    P --> V["UI de visualización de estados"]
```

El diagrama representa el objetivo funcional; no afirma que el enlace UART bidireccional o el software estén ya implementados. [F06, F12]

| Bloque | Responsabilidad acordada |
|---|---|
| ETS | Crear/configurar el proyecto KNX, asignar direcciones, vincular objetos y observar telegramas. |
| KNX Virtual | Representar dispositivos y el medio KNX del banco. |
| Python | Conexión KNXnet/IP, adaptación a la interfaz digital de la STM32, framing serial y soporte de la UI. |
| STM32 | Leer entradas, interpretar KNX, consultar su tabla de mapeo, construir DALI, procesar respuestas y elaborar estados KNX. |
| PHY DALI | Adaptar niveles eléctricos y aislar los dominios; no hace Manchester por sí solo. |
| Fuente DALI | Establecer la tensión de bus y limitar la corriente durante niveles bajos. |
| Driver/control gear | Ejecutar la operación de iluminación y responder consultas soportadas. |
| UI | Mostrar estados publicados; no originar órdenes de control. |

Se busca demostrar tres caminos: KNX→DALI, entradas locales→DALI y respuesta/estado DALI→KNX. La fuente de bus alimenta la comunicación DALI; no sustituye la alimentación de potencia de una luminaria o su driver. El control de una lámpara convencional mediante un relé fue una comparación conceptual, no una etapa incorporada a esta PCB. [F04–F06]

## 4. Alimentación y dominios eléctricos

### 4.1 Dos fuentes externas

La V1 usa dos alimentaciones independientes: USB de 5 V para el dominio MCU y una fuente externa aislada de aproximadamente 24 V DC para el dominio DALI. Quedaron descartados para esta revisión el LM2596 24→5, la alternativa Fly-Buck PMP22822, MAXREFDES111 y un DC/DC aislado interno para alimentar el MCU. El handoff también menciona MAXREFDES1170/111 como referencias históricas; esa nomenclatura no se resuelve por inferencia. [F01]

El USB de la carrier, **J5 Molex 105017-0001**, se usa sólo como entrada de alimentación. D+, D− e ID están sin conexión funcional. No es la interfaz USB de datos del puente Python. El camino comprobado es `J5.1 VBUS → JP7 → U1.18 5V`. La Bluepill produce los 3,3 V de su propia electrónica y de las entradas de la carrier. Los pads U1.20 y U1.38 pertenecen a +3.3V. [F01–F03, F12]

JP7 permite desconectar el VBUS de la carrier. Si se usa el USB propio de la Bluepill, se había establecido abrir JP7 para evitar poner dos fuentes de 5 V en paralelo. El conector no incorpora selección automática ni bloqueo de corriente inversa. El ST-Link es una herramienta externa de programación por SWD; su eventual alimentación debe coordinarse con la fuente seleccionada. [F03]

### 4.2 Masas y redes que no son intercambiables

| Red | Significado |
|---|---|
| `GND` | Masa del dominio MCU. |
| `GND_DALI` | Negativo de la alimentación externa y del circuito regulador/limitador DALI. |
| `24V_DALI` | Entrada positiva de la fuente externa. |
| `DALI_A` | Una línea del bus; vinculada a la salida del LM317 en el diseño. |
| `DALI_B` | Otra línea del bus; retorno a través del limitador. **No es un sustituto de GND_DALI.** |
| `PHY_POS` / `PHY_NEG` | Polos internos rectificados del transceptor después de D3; los nombres efectivos pueden variar en la netlist. |

Unir DALI_B a GND_DALI anularía la función del limitador de retorno. Unir GND con GND_DALI eliminaría la separación entre MCU y bus. Las auditorías históricas no encontraron esas uniones en el diseño revisado. El aislamiento descrito es funcional; no se deduce una certificación de seguridad de la placa a partir del rating aislante de un componente. [F02–F03]

### 4.3 Estados de alimentación previstos

| Alimentación | Comportamiento previsto en el diseño |
|---|---|
| Sólo USB, JP7 cerrado | MCU y 3,3 V activos; no se genera la alimentación DALI desde USB. |
| Sólo 24 V | Fuente de bus activa; MCU sin alimentación intencional, transmisor local sin excitación. |
| Ambas fuentes | Condición nominal de funcionamiento. |
| USB carrier con JP7 abierto | J5 no alimenta el pin 5 V del módulo. Puede haber otra fuente activa. |
| MCU apagado y señal externa activa | Posible alimentación por las protecciones de entrada; no es una condición validada. |

La secuencia de laboratorio acordada exige MCU alimentado antes de aplicar señales analógicas o UART externas, y retirar esas señales antes de apagarlo. Las masas de instrumentos pueden unir dominios aunque el PCB no lo haga; ese punto forma parte de las condiciones de ensayo ya documentadas. [F03]

## 5. Microcontrolador, pines y conectores

Se usa una **Bluepill STM32F103C8T6**, enchufable sobre dos tiras hembra de 20 posiciones. El footprint aparece como `KICADSTM32:YAAJ_BluePill_1`. El paso es 2,54 mm y la separación entre filas es 15,24 mm. El módulo real, su orientación, regulador y accesibilidad a USB/SWD deben cotejarse al recibirlo; el símbolo no acredita el fabricante real del módulo. [F01–F03, F12]

### 5.1 Mapa de señales

| Función | Pin STM32 | Pad del footprint U1 | Situación |
|---|---|---:|---|
| Entrada universal 1 | PA0 | 25 | `IN_MCU1` |
| Entrada universal 2 | PA1 | 26 | `IN_MCU2` |
| Entrada universal 3 | PA4 | 29 | `IN_MCU3` |
| DALI TX | PA8 | 5 | Activo bajo; reposo alto. |
| DALI RX | PB10 | 35 | Recepción invertida respecto del bus. |
| KNX simulado RX | PA3 / USART2_RX | 28 | Conectado a J7 mediante R20. |
| Posible USART2_TX | PA2 | 27 | Sin conexión funcional en la carrier recuperada. |
| Debug TX reservado | PA9 / USART1_TX | 6 | Sin conexión funcional en la carrier. |
| Debug RX reservado | PA10 / USART1_RX | 7 | Sin conexión funcional en la carrier. |
| 5 V | Alimentación | 18 | Desde JP7. |
| 3,3 V | Alimentación | 20 y 38 | Generados por Bluepill. |
| GND | Masa | 19, 39 y 40 | Dominio MCU. |
| SWDIO / SWCLK | PA13 / PA14 | Fuera de las dos filas del símbolo | Conector SWD propio de la Bluepill. |

La tabla se contrastó con los pads del PCB recuperado del 07/09. La asignación de PA8 permite emplear recursos temporales adecuados para DALI; PB10 se previó como entrada de flancos/EXTI. **DALI no se implementa como una UART convencional:** el firmware se ocupa de Manchester y temporización. [F01–F03, F12]

### 5.2 Conectores externos

| Referencia | Uso | Pin 1 | Pin 2 |
|---|---|---|---|
| J1 | Entrada universal 1 | GND MCU | IN_RAW1 |
| J2 | Entrada universal 2 | GND MCU | IN_RAW2 |
| J3 | Entrada universal 3 | GND MCU | IN_RAW3 |
| J4 | Entrada 24 V DALI | GND_DALI | 24V_DALI |
| J6 | Bus DALI | DALI_A | DALI_B |
| J7 | KNX_SIM_RX | GND MCU | Señal UART hacia R20 |

J1/J2/J3/J4/J6/J7 usan el footprint Phoenix MKDS de dos vías y paso 5,08 mm. La opción de compra documentada es **Phoenix MKDS 1,5/2-5,08**, con referencia de fabricante 1715721 y código C5183929. Se miraron alternativas locales de 5,08 mm. No se aprobó cambiar a 5,00 mm sólo por similitud de aspecto. [F02, F08–F09]

### 5.3 Retorno KNX pendiente

J7 tiene dos bornes y se conecta a PA3 a través de **R20=1 kΩ**. **R21=10 kΩ** mantiene el reposo alto desde 3,3 V. La interfaz es UART lógica de 3,3 V, no RS-232 ni KNX TP. El protocolo serial y su velocidad no estaban cerrados en el handoff de hardware. [F01]

La afirmación antigua «no falta una línea TX de KNX» correspondía a un alcance de sólo recepción. El anteproyecto y la discusión reciente recuperan bidireccionalidad. **Inferencia de integración:** para enviar estados al PC hay que concretar una salida física desde el MCU. PA2 consta libre en la carrier, pero no se encontró una decisión final que lo conecte a un adaptador ni un conector dedicado. Tampoco el Micro-USB J5 resuelve ese retorno: sólo alimenta. Se registra esta diferencia sin imponer un rediseño. [F02, F05–F06, F12]

## 6. Entradas universales

Los tres canales permiten elegir entre contacto seco, reóstato de aproximadamente 10 kΩ o señal externa ya acondicionada de 0–3,3 V. Cada conector tiene dos conductores: señal y GND. No se suministra un tercer hilo de excitación a un potenciómetro convencional. [F01, F03]

| Canal | Conector | Pull-up de contacto | Pull-up de reóstato | Resistencia serie | Selector | Filtro opcional | Pin |
|---|---|---|---|---|---|---|---|
| 1 | J1 | R1=10 kΩ | R2=1 kΩ | R3=1 kΩ | JP1 | JP2 + C1=1 µF | PA0 |
| 2 | J2 | R4=10 kΩ | R5=1 kΩ | R6=1 kΩ | JP3 | JP4 + C2=1 µF | PA1 |
| 3 | J3 | R7=10 kΩ | R8=1 kΩ | R9=1 kΩ | JP5 | JP6 + C3=1 µF | PA4 |

### 6.1 Configuración vigente de jumpers

| Modo | JP1 / JP3 / JP5 | Resultado |
|---|---|---|
| Contacto seco | Puente 1–2 | Pull-up 10 kΩ; abierto cerca de 3,3 V y cerrado cerca de 0 V. |
| Reóstato 0–10 kΩ a masa | Puente 2–3 | Pull-up 1 kΩ; recorrido nominal 0 a aproximadamente 3,0 V. |
| Analógica 0–3,3 V | Sin puente | Sin pull-up de la carrier; entrada a través de la resistencia serie. |

JP2/JP4/JP6 habilitan el capacitor de filtro. Un jumper de modo no equivale al jumper de filtro. No se deben colocar simultáneamente dos puentes en un selector de tres pines. Los siete shunts que figuran como accesorios disponibles no significan que todos deban estar instalados a la vez. [F03, F09]

### 6.2 Reóstato y ADC

Para el modo elegido, el comportamiento nominal es:

\[
V_{ADC}=3,3\,\frac{R_{ext}}{1000+R_{ext}}
\]

Con 0 Ω se obtiene aproximadamente 0 V; con 10 kΩ, aproximadamente 3,0 V. La relación entre resistencia y tensión no es lineal. El firmware debe utilizar la curva correspondiente si quiere relacionar la posición con un nivel de iluminación. La tabla de una auditoría inicial asociaba el reóstato al pull-up de 10 kΩ; la revisión de alcance la corrigió expresamente a 1 kΩ. Con 10 kΩ de pull-up y reóstato de 10 kΩ el extremo sería aproximadamente 1,65 V: se conserva como comparación histórica, no como modo seleccionado. [F02–F03]

### 6.3 Filtro RC y corrección de una duda histórica

El handoff planteó que C1/C2/C3 podrían haber quedado en paralelo con R3/R6/R9. La auditoría posterior siguió las conexiones y confirmó que los jumpers conectan el capacitor **desde el nodo del MCU hacia GND**. No quedó registrado un error de ese tipo que obligara a cambiar las pistas. [F01–F03]

Con una fuente de baja impedancia, 1 kΩ y 1 µF dan aproximadamente 1 ms de constante temporal y 159 Hz de frecuencia de corte. La resistencia equivalente cambia con el modo y la fuente externa, por lo que no se debe asumir 1 ms para todos los casos. Se dejó pendiente elegir tiempo de adquisición ADC, asentamiento, filtrado y debounce en firmware. Estos cálculos son nominales; el valor efectivo del MLCC también puede variar. [F02–F03]

## 7. Fuente del bus e interfaz DALI

### 7.1 Referencia y división de funciones

La referencia principal es **TIDA-010963, Digital Addressable Lighting Interface 103 Reference Design Based on MSPM0**. Se recuperaron su guía `tidufb0.pdf` y su esquemático `slvrbr6.pdf`. El proyecto toma la electrónica como referencia, pero utiliza STM32 en lugar del MCU TI. El soporte de funciones de la referencia no demuestra que SHBRIDGE tenga el mismo firmware, temporización o validación. [F01–F03, F14]

El front-end tiene regulación, limitación de corriente, puente, TX y RX. La fuente mantiene el bus alto y los transmisores lo llevan a bajo por hundimiento de corriente. La fuente debe tolerar ese funcionamiento. **El bus no debe conectarse como una carga ordinaria a una fuente rígida sin la limitación correspondiente.** Esta propiedad explica por qué el limitador y su disipación forman parte central del proyecto. [F02, F05]

### 7.2 Entrada y LM317

La secuencia es `J4 24 V → D2 → capacitores de entrada → U2 LM317 → capacitores de salida → bus y limitador de retorno`.

| Elemento | Especificación en la BOM JLC del 07/09 |
|---|---|
| D2 | 1N5819HW-7-F, Schottky 40 V / 1 A, SOD-123. |
| C4 / C7 | 22 µF, 35 V, X5R, 0805. |
| C5 / C8 | 10 µF, 50 V, X5R, 0805. |
| C6 / C9 | 100 nF, 50 V, X7R, 0805. |
| U2 | LM317DCYR, SOT-223/DCY. |
| R11 | 240 Ω entre OUT y ADJ. |
| R10 | 3,3 kΩ entre ADJ y GND_DALI. |

La salida interna nominal del regulador se calculó cerca de **18,5–18,6 V**, no exactamente 16 V. La tensión diferencial real en el bus depende del limitador y la carga y debe medirse. R11 conduce aproximadamente 5,2 mA. La carga mínima del LM317 y la regulación sin dispositivos quedaron como validaciones, no como fallos demostrados. [F02–F03]

El LM317 tiene pin 1=ADJ, pin 2=OUT, pin 3=IN y tab=OUT. La zona de cobre que ayuda a disipar está en la red de salida; no debe reasignarse a masa. La disipación previa estimada cerca del límite de corriente era aproximadamente 0,8–0,9 W para 24 V de entrada. C4–C6 ven casi 24 V después de D2; C7–C9, aproximadamente la salida regulada. La capacitancia bajo polarización no quedó caracterizada. [F02–F03]

### 7.3 Limitación de corriente y Q3

La etapa de la referencia utiliza R12=3,3 kΩ, R13=560 Ω, R14 inicialmente 3,92 Ω y Q2/Q3 FMMT620TA. Q3 conduce el retorno; Q2 detecta la caída asociada a R14 y reduce la excitación. En el PCB más reciente recuperado, **R14 ya vale 3,9 Ω**, footprint 1206 y potencia de compra de 0,25 W. [F01–F03, F10, F12]

El cálculo previo ilustrativo fue:

\[
I_{lim}\approx\frac{V_{BE}}{R_{14}}\approx\frac{0,65}{3,92}\approx0,166\;A
\]

Los 166 mA son una estimación, no una especificación medida ni un límite exacto garantizado. El valor de 250 mA que apareció al estudiar DALI es una referencia de presupuesto máximo del sistema, no el ajuste demostrado de esta placa. La dispersión y temperatura del transistor afectan el resultado. [F01–F03]

El punto térmico discutido fue Q3: bajo cortocircuito, una corriente cercana a 0,166 A con una caída del orden de 18 V produce unos **3 W instantáneos**. Durante un nivel bajo con caída en el transceptor, el cálculo histórico bajaba a unos **2,6 W**. Es distinto del transistor Q4 que hunde el bus. [F02–F03]

La primera auditoría trató esa condición como bloqueo y propuso sustituir Q3 por una solución con mayor disipación. La revisión del 06/09 retiró la obligación de cambiar a BD139 y permitió conservar FMMT620TA para una V1 de laboratorio con ensayos escalonados. No certificó corto permanente ni tráfico intenso sostenido. [F03]

La revisión conservó una estimación de energía para orientar las pruebas: medio bit de aproximadamente 416,7 µs; dos semibits bajos pueden dar 833,3 µs continuos; una trama de 16 bits más inicio contiene aproximadamente 7,08 ms en bajo. Con 2,6 W durante bajo, son unos 18 mJ por trama, equivalentes a aproximadamente 18 mW a una trama/s, 184 mW a diez y 552 mW a treinta, sin incluir respuestas y otros transitorios. **Esos números no son tasas máximas autorizadas ni resultados medidos.** [F03]

Hay una salvedad posterior: el 10/09 una respuesta aprobó NSS1C201LT1G/C152544 como sustituto de Q2/Q3/Q4, pero no se recuperó la selección definitiva del pedido. Los cálculos y la liberación descritos arriba se hicieron para FMMT620TA. Si el lote usa otro transistor, esa evidencia no se transfiere automáticamente. [C02, F15]

### 7.4 Puente D3 y polaridad

El diseño original usó DF10S1. La alternativa de compra documentada pasó a **onsemi DF10S, C96025**. El orden de pines adoptado es:

| Pin D3 | Función | Conexión |
|---|---|---|
| 1 | Positivo rectificado | PHY positivo, colector de Q4 y alimentación del RX. |
| 2 | Negativo rectificado | Retorno del PHY. |
| 3 | AC | DALI_B. |
| 4 | AC | DALI_A. |

La igualdad del nombre «DF10S» no garantiza pinout entre fabricantes. La BOM revisada rechaza la sustitución automática por **Diodes Incorporated DF10S/C5245154**, cuyo orden de pines documentado difiere. Entre alternativas históricas de la misma familia onsemi se anotaron DF01S/C124477, DF04S/C232846 y DF06S/C105154, condicionadas a disponibilidad y cotejo exacto. [F08–F09]

El puente permite al transceptor rectificar la polaridad del par. La fuente propia se conecta a A/B y queda permanentemente asociada al bus cuando recibe 24 V. Esta configuración no autoriza a conectar indiscriminadamente una segunda fuente DALI o un bus externo a la placa apagada. Los jumpers de desconexión de fuente de la referencia TI se eliminaron intencionalmente para esta V1. [F01–F03]

### 7.5 Transmisión

`PA8 → R17=560 Ω → U3 ISOM8110 → R15=560 Ω / R16=1,2 kΩ → Q4 → bus`.

En U3, el pin 1 está a 3,3 V y el pin 2 llega a PA8 mediante R17. Al llevar PA8 a bajo se activa el aislador; su salida excita Q4. El pinout de U3/U4 es 1=A, 2=K, 3=E, 4=C. Q4 originalmente FMMT620TA tiene 1=B, 2=E, 3=C. [F01–F03]

| PA8 | Acción TX |
|---|---|
| HIGH | Transmisor liberado; reposo. |
| LOW | U3 activo, Q4 conduce, bus llevado a bajo. |

El firmware debe precargar PA8 en alto antes de configurarlo como salida. No se impuso un pull-up externo por defecto, porque la revisión no demostró un fallo nominal de reset. Se mantuvo la necesidad de observar arranque, reset y conexión USB en banco. El nivel bajo en el conector incluye las caídas del puente y del transistor; no equivale necesariamente a 0 V exactos. [F03]

### 7.6 Recepción

El camino es `bus → D3 → D4 → U5 PSSI2021 → U4 ISOM8110 → PB10`. D4 es **BZX84C3V0LT1G**, zener de 3 V; forma parte del umbral en serie, no un regulador genérico de 3,3 V a masa. Su pinout es 1=ánodo, 2=NC, 3=cátodo. [F01–F03]

U5 es **PSSI2021SAY,115**, SOT-353/SC-70-5, con símbolo personalizado:

| Pin U5 | Función y conexión |
|---|---|
| 1 | NC. |
| 2 | IOUT hacia el pin 1 de U4. |
| 3 | GND del lado rectificado, PHY negativo. |
| 4 | REXT; conectado por R19=560 Ω al nodo VS. |
| 5 | VS; conexión directa al nodo posterior al zener. |

Una corrección explícita fue que **VS no lleva R19 en serie**: R19 conecta VS con REXT. La corriente del receptor se estimó como `0,617/560 + 15 µA ≈ 1,12 mA`. Esa corriente no es el límite del bus. [F01–F03]

Del lado MCU, U4.3 va a GND y U4.4 a PB10, con **R18=3,3 kΩ** a 3,3 V. R18 no vale 560 Ω; esa confusión se corrigió durante el diseño. [F01]

| Estado del bus | PB10, con MCU alimentado |
|---|---|
| Alto | Bajo por activación de U4. |
| Bajo o sin tensión de bus | Alto por R18. |

El margen RX sigue sujeto a ensayo: VOL, tiempo de subida/bajada y distorsión, especialmente con la corriente baja del receptor. No se tomó el CTR típico como garantía. ISOM8111DFGR/C42331823 aparece como alternativa de familia con mayor CTR en una tabla histórica, pero no hay confirmación de que se haya elegido para el montaje. [F03, F09]

### 7.7 Conceptos DALI que guiaron el proyecto

El estudio distinguió el controlador de aplicación, las entradas y los control gear o drivers. Un único controlador puede comunicarse con varios drivers en el mismo par. En la discusión se utilizó el direccionamiento de hasta 64 control gear, direcciones cortas 0–63, grupos y broadcast. Un driver no debe confundirse automáticamente con una luminaria completa. [F04–F06, C01]

Se priorizaron encendido, apagado y nivel de iluminación. También se consideraron lectura de nivel, estado, ausencia de respuesta y fallos. La respuesta DALI permite obtener información que el controlador solicitó; no se debe describir todo cambio como una notificación espontánea del driver. El mecanismo exacto de consulta y publicación queda en la implementación. [F05–F06]

El hardware no contiene un decodificador Manchester independiente. Se previeron generación de semibits, detección de flancos, ventanas de respuesta y máquinas de estado en el MCU. El empleo de una referencia compatible con DALI-103 no demuestra que ya se hayan implementado colisiones, arbitraje multi-controlador o todas las funciones de DALI-2. [F01, F05, F14]

## 8. KiCad, PCB, auditorías y fabricación

### 8.1 Archivos y jerarquía

La raíz del proyecto es `SHBRIDGE1.0.kicad_sch`, acompañada por `.kicad_pcb` y `.kicad_pro`. La jerarquía auditada y la del paquete BOM_READY comprende:

| Hoja funcional | Archivo activo |
|---|---|
| Inputs | `01_Inputs.kicad_sch` |
| MCU | `02_MCU.kicad_sch` |
| DALI Interface | `03_DALI_Interface.kicad_sch` |
| Power Supply | `04_POWER.kicad_sch` |

También existen archivos llamados `04_DALI_PSU.kicad_sch`, pero la auditoría dejó explícito que no formaban parte de esa jerarquía activa. Una modificación en ellos no cambiaba automáticamente el diseño utilizado. Se conservan como antecedentes, sin tratarlos como la fuente de alimentación actual. [F02–F03, F10]

El paquete `SHBRIDGE1.0_BOM_READY.zip` incorporó campos ocultos Manufacturer, MPN, LCSC y Assembly a los 55 componentes de BOM. Su README señala que R14 ya era 3,9 Ω en los archivos recibidos; la operación no cambió su valor eléctrico. La raíz, PCB y proyecto se conservaron sin cambios y las modificaciones de metadatos se concentraron en las cuatro hojas hijas. No se modificaron redes, pistas, placement o contorno por esa operación. [F10]

### 8.2 Geometría y construcción

| Parámetro | Registro recuperado |
|---|---|
| Capas | Dos capas de cobre. |
| Material de pedido | FR-4 Standard TG135–140. |
| Espesor | 1,6 mm. |
| Contorno final documentado | Aproximadamente 121 × 95 mm. |
| Gerber job | 121,05 × 95,05 mm según la auditoría del paquete, con trazo de perfil de 0,05 mm. |
| Máscara / serigrafía | Verde / blanca en la configuración de pedido compartida. |
| Agujeros mecánicos | Cuatro NPTH de 3,2 mm para paso M3. |
| Cobre a borde | Regla de 0,5 mm en la auditoría. |
| Señales | Pista 0,25 mm, clearance 0,20 mm. |
| MCU_POWER | Pista 0,50 mm, clearance 0,20 mm. |
| DALI_POWER | Pista 0,80 mm, clearance 0,25 mm. |
| Vías registradas | 0,6/0,3; 0,8/0,5; 1,0/0,4 mm, diámetro/taladro. |
| Masa MCU | Zona GND en B.Cu. |
| Dominio DALI | Zonas GND_DALI en ambas caras y zona DALI_A en F.Cu para ayudar al LM317. |

Aparece una dimensión anterior de aproximadamente 125 × 98 mm en un fragmento histórico. La documentación de fabricación posterior utiliza 121 × 95 mm; no se combinan ambas como si fueran la misma revisión. [F02, F08, C02]

La revisión histórica midió aproximadamente 2,163 mm de separación mínima entre dominios en F.Cu y 1,613 mm en B.Cu, y 4,5 mm entre pads enfrentados del aislador. No encontró cruces del keepout de U3/U4. Son resultados del archivo y revisión citados, no mediciones de una placa ni valores recalculados para cada versión posterior. [F02]

El PCB leído para esta recopilación contiene **67 footprints**: 55 referencias de componentes más TP1–TP8 y H1–H4. La expresión histórica «55 componentes» no incluía esos elementos exclusivos de PCB. Los testpoints son pads de cobre, no piezas THT que haya que comprar. [F02, F12]

### 8.3 Puntos de prueba

| Testpoint | Señal en el PCB recuperado |
|---|---|
| TP1 | 24V_DALI. |
| TP2 | GND_DALI. |
| TP3 | LM317_OUT / DALI_A. |
| TP4 | 5 V del lado Bluepill, después de JP7. |
| TP5 | +3.3V. |
| TP6 | GND MCU. |
| TP7 | DALI_TX. |
| TP8 | DALI_RX. |

### 8.4 Qué se comprobó y qué no

La auditoría documenta KiCad CLI 10.0.6, exportación de netlist, contraste de pines con pads, ERC y DRC con zonas recalculadas. Reportó cero errores eléctricos y una advertencia de biblioteca personalizada; cero errores DRC y cero conexiones pendientes, con advertencias de courtyard en U3/U4. Los doce elementos extra correspondían a ocho testpoints y cuatro agujeros. [F02]

Otras capturas y resúmenes describen cero errores/cero warnings después de ignorar avisos previstos, o doce advertencias de elementos exclusivos de PCB más las de U3/U4. El significado consistente es **ausencia de errores y conexiones pendientes según las revisiones reportadas**, con diferencias de entorno y filtros de advertencias. No se presenta una cifra única de warnings como válida para todas las versiones. En esta recopilación se leyeron los archivos; no se volvió a ejecutar ERC/DRC ni una auditoría de aptitud para fabricación. [F02–F03, C02]

La vista 3D se utilizó para revisar la disposición, el USB al borde y la inserción de Bluepill. Se mencionó ausencia de modelo 3D para D4 y R14. Esa ausencia no demuestra una huella incorrecta, pero tampoco valida el montaje. La revisión debe distinguir símbolo, MPN, encapsulado del fabricante y footprint. [F01, C02]

### 8.5 Archivos de fabricación y montaje

Se recuperaron Gerbers, drill, BOM y archivos de posiciones tanto nativos de KiCad como adaptados a JLCPCB. El paquete de auditoría enumera F.Cu, B.Cu, F.Mask, B.Mask, F.Silkscreen, B.Silkscreen y Edge.Cuts, además del Gerber job. El taladrado separa PTH y NPTH; el informe del paquete registra 58 vías, 71 pads THT circulares y dos ranuras metalizadas, junto a cuatro agujeros NPTH de 3,2 mm. Estos conteos provienen de su auditoría de fabricación. [F08]

Las variantes de nombre incluyen `SHBRIDGE1.0_GERBERS.zip`, `SHBRIDGE1.0-B_Cu.zip`, `gerbers.zip`, `gerbers.7z` y el contenedor `SHBRIDGE1.0_JLCPCB_UPLOAD_PACKAGE.zip`. El texto del pedido menciona **SHBRIDGE1.0_GERBERS_Y3**. No se encontró un archivo independiente con ese último nombre que permita demostrar qué bytes se subieron finalmente. [F08, C02]

### 8.6 Rotaciones: conservar la revisión y el contexto

Las siguientes cifras se leyeron de los CSV recuperados. **No constituyen una instrucción para cambiar hoy el pedido:** las convenciones de orientación pueden diferir entre KiCad, el CPL y el modelo de JLCPCB.

| Ref. | CPL inicial / libro JLC FINAL | CPL CORRECTED | CPL REV2 | CPL REV3 |
|---|---:|---:|---:|---:|
| D3 | 0° | 0° | 270° | 270° |
| U2 | 180° | 180° | 0° | 0° |
| U3 | 0° | 0° | 270° | 270° |
| U4 | 180° | 180° | 90° | 90° |
| U5 | 180° | 180° | 0° | 0° |
| Q2 | 0° | 0° | 180° | 180° |
| Q3 | 0° | 0° | 180° | 180° |
| Q4 | 180° | 180° | 180° | 0° |

La memoria de la revisión visual registra D3/U3/U4/U5/U2/Q2/Q3 como revisados y una corrección de **Q4 a 180°**. Como el último CSV recuperado lleva Q4 a 0°, no puede asumirse que ese archivo sea idéntico a la orientación final aceptada en la plataforma. Falta el cierre visual y la correspondencia exacta entre el archivo y el pedido. [F11, C02]

### 8.7 Estado del pedido y consulta D3

La configuración compartida incluye FR-4, dos capas, 121 × 95 mm, cinco PCB, un diseño, entrega como placas individuales, 1,6 mm, verde, serigrafía blanca, vías tented y producto Industrial/Consumer electronics. La interfaz indicaba dos días de fabricación de PCB en ese momento; no equivale al plazo total de montaje y envío. [C02]

Se pidió guardar el pedido sin pagar durante su preparación. Se conversó sobre pasar de cinco a dos unidades en la etapa de montaje/panelización y aparece una referencia a USD 20, pero el material disponible no permite reconstruir el concepto exacto y el total final. También se consultó la opción de stencil y se solicitaron códigos promocionales. No se conserva evidencia suficiente para afirmar qué descuento se aplicó o qué opción final se pagó. [C02]

JLCPCB envió una consulta para confirmar la polaridad y colocación de **D3** en una imagen 2D antes de continuar la producción. El texto del correo aparece en el historial. **No se recuperó la respuesta definitiva al correo ni la imagen completa de producción que cierre esa consulta.** No se ha enviado ninguna autorización de producción durante esta recopilación. [C02]

## 9. BOM y evolución de componentes

### 9.1 Cómo interpretar las listas

Hay al menos cuatro etapas: BOM exploratoria AN1465/local del 03/09; checklist `BOM_SmartHome_Bridge.xlsx` del 05/09; BOM V1 y revisión en inglés del 06/09; y paquete JLC del 07/09. Después aparece la discusión de sustitución de transistores del 10/09. Por tanto, «última BOM recuperada» y «última decisión conversada» no son lo mismo. [F08–F09, F13, C02]

Se pidió una BOM sobria en inglés, con códigos de compra y montaje real en JLCPCB. Las preferencias fueron evitar soldar manualmente, priorizar piezas Basic/Extended disponibles y no depender de estrategias de abastecimiento que no resolvieran el pedido. «Mouser tiene stock» no se trató como sinónimo de compra local en Uruguay ni de stock disponible para el ensamblador. Las cifras de stock aquí son históricas; no se hizo un nuevo relevamiento comercial. [F08–F09, C02]

### 9.2 BOM del paquete JLC del 07/09

La siguiente tabla reproduce los 22 grupos de la BOM recuperada. Su alcance es esa versión documental. El cambio conversado de Q2/Q3/Q4 se detalla después.

| Referencias | Cant./placa | Descripción | Encapsulado | MPN | Código | Montaje anotado |
|---|---|---|---|---|---|---|
| C1,C2,C3 | 3 | 1 uF, 50 V, X7R, ±10% | 0805 | CL21B105KBFNNNE | C28323 | JLC SMT |
| C4,C7 | 2 | 22 uF, 35 V, X5R, ±20% | 0805 | C2012X5R1V226MT000E | C338080 | JLC SMT |
| C5,C8 | 2 | 10 uF, 50 V, X5R, ±10% | 0805 | GRM21BR61H106KE43L | C440198 | JLC SMT |
| C6,C9 | 2 | 100 nF, 50 V, X7R, ±10% | 0805 | CC0805KRX7R9BB104 | C49678 | JLC SMT |
| D2 | 1 | 1N5819HW Schottky diode, 40 V, 1 A | SOD-123 | 1N5819HW-7-F | C82544 | JLC SMT |
| D3 | 1 | DF10S bridge rectifier, onsemi pinout | SDIP-4L | DF10S | C96025 | JLC SMT |
| D4 | 1 | BZX84C3V0LT1G, 3.0 V Zener | SOT-23 | BZX84C3V0LT1G | C236175 | JLC SMT |
| J5 | 1 | Micro-USB Type-B receptacle | Micro-USB-B SMD | 1050170001 | C136000 | JLC SMT |
| JP1,JP3,JP5 | 3 | 1x3 pin header, 2.54 mm pitch | THT 1x3 P2.54mm | PZ254-1-03-Z-8.5 | C3012205 | JLC Wave Solder |
| JP2,JP4,JP6,JP7 | 4 | 1x2 pin header, 2.54 mm pitch | THT 1x2 P2.54mm | PZ254-1-02-Z-8.5 | C2894925 | JLC Wave Solder |
| Q2,Q3,Q4 | 3 | FMMT620TA NPN transistor | SOT-23 | FMMT620TA | C74081 | JLC SMT |
| R1,R4,R7,R21 | 4 | 10 kΩ, 0805, ±1%, 0.125 W | 0805 | 0805W8F1002T5E | C17414 | JLC SMT |
| R2,R3,R5,R6,R8,R9,R20 | 7 | 1 kΩ, 0805, ±1%, 0.125 W | 0805 | 0805W8F1001T5E | C17513 | JLC SMT |
| R10,R12,R18 | 3 | 3.3 kΩ, 0805, ±1%, 0.25 W | 0805 | SG73S2ATTD3301F | C4118231 | JLC SMT |
| R11 | 1 | 240 Ω, 0805, ±1%, 0.125 W | 0805 | 0805W8F2400T5E | C17572 | JLC SMT |
| R13,R15,R17,R19 | 4 | 560 Ω, 0805, ±1%, 0.125 W | 0805 | 0805W8F5600T5E | C28636 | JLC SMT |
| R14 | 1 | 3.9 Ω, 1206, ±1%, 0.25 W | 1206 | FRQ1206F3R90TS | C49010136 | JLC SMT |
| R16 | 1 | 1.2 kΩ, 0805, ±1%, 0.125 W | 0805 | 0805W8F1201T5E | C17379 | JLC SMT |
| U2 | 1 | LM317 adjustable regulator | SOT-223 / DCY | LM317DCYR | C51466 | JLC SMT |
| U3,U4 | 2 | ISOM8110 optocoupler emulator | DFG / SOIC-4 | ISOM8110DFGR | C22431318 | JLC SMT |
| U5 | 1 | PSSI2021 programmable current source | SOT-353 / SC-70-5 | PSSI2021SAY,115 | C179453 | JLC SMT |
| SCK1,SCK2 | 2 | 1x20 female header, 2.54 mm pitch, 8.5 mm body | THT 1x20 P2.54mm | 254PM-1x20P-V | C53202183 | JLC Wave Solder |

### 9.3 Cambios entre versiones

| Elementos | Antecedente | Selección posterior recuperada |
|---|---|---|
| C1/C2/C3 | 1 µF/25 V, C116352 en BOM inicial. | 1 µF/50 V X7R, C28323 en JLC. |
| C4/C7 | C2012X5R1V226M125AC/C2179409, sin stock JLC en consulta del 06/09. | C2012X5R1V226MT000E/C338080, 22 µF/35 V 0805. |
| C5/C8 | 10 µF/35 V en la descripción inicial. | 10 µF/50 V 0805, C440198; anotado como Basic en la consulta histórica. |
| R10/R12/R18 | 3,3 kΩ, normalmente 0,125 W; C26010 en BOM inicial. | KOA SG73S2ATTD3301F/C4118231, 3,3 kΩ y 0,25 W. |
| R14 | 3,92 Ω/1206, RM12F3R92CT/C4093988, abastecimiento sin cerrar. | 3,9 Ω/1206, FOJAN FRQ1206F3R90TS/C49010136. |
| D3 | DF10S1 en el diseño inicial. | DF10S onsemi/C96025 en la compra preparada. |
| Headers y sockets | Modelos Harwin y montaje manual/abastecimiento pendiente. | HCTL y LXWCONN elegidos para soldadura de ola en las listas revisadas. |
| Q2/Q3/Q4 | FMMT620TA/C74081 en todas las BOM finales recuperadas. | NSS1C201LT1G/C152544 aprobado en una respuesta del 10/09; aplicación al pedido no confirmada. |

El README de BOM_READY aclara que el cambio de R14 ya estaba hecho cuando se agregaron los metadatos, y no fue una modificación automática de esa operación. [F10]

### 9.4 Transistor propuesto después de la BOM

El fragmento del 10/09 a las 21:46 UTC propuso **NSS1C201LT1G, C152544** como reemplazo de Q2/Q3/Q4. La respuesta siguiente, a las 21:48 UTC, expresó su aprobación y recomendó seleccionarlo. Se mencionaron 6.351 unidades de stock JLC en aquella respuesta, sin un comprobante actual de reserva. [C02]

Se recuperó `C152544.pdf`, correspondiente a NSS1C201L/NSV1C201L de onsemi. La primera página distingue 100 V de VCEO, 2 A de corriente continua y 3 A de pico; no corresponde resumir «3 A» como corriente continua garantizada. La presencia de este datasheet demuestra qué candidato se estudió, pero no demuestra qué transistor quedó montado. [F15]

No se encontró una BOM exportada posterior con ese MPN ni una confirmación del usuario de la selección final. Se conserva la aprobación histórica del asistente como tal, sin convertirla en una nueva auditoría eléctrica. El cambio afecta especialmente la interpretación de los ensayos térmicos de Q3 y del límite dependiente de Q2. [C02]

### 9.5 Soldaduras y elementos excluidos

La BOM revisada en inglés declara que las piezas soldadas se elegirían para SMT o soldadura de ola, con la Bluepill y los shunts como piezas enchufables. Sin embargo, la hoja **Manual and User Fit** de `SHBRIDGE1.0_JLCPCB_FINAL.xlsx` deja **J1/J2/J3/J4/J6/J7 para soldadura manual posterior**. [F08–F09]

El paquete final preparado contiene 50 designadores de montaje: 48 referencias existentes del PCB más **SCK1/SCK2**, agregadas para los dos sockets del módulo. Excluye U1 y las seis borneras. Los sockets son designadores de montaje añadidos sobre las filas del footprint U1; no son dos footprints independientes en KiCad. El README exigía confirmar que JLC pudiera tratarlos como piezas THT especiales. [F08, F10]

**Discrepancia abierta:** no hay evidencia suficiente de cómo se resolvió el montaje de las borneras y sockets para cumplir el requisito de no soldar. No se debe dar por aceptada la soldadura manual sólo porque la hoja la enumere. Tampoco se debe afirmar que la placa llegaría totalmente montada sin el desglose final del pedido. [F08–F10, C02]

Otros elementos previstos: una Bluepill enchufable; hasta siete shunts estándar de 2,54 mm; cuatro juegos de fijación M3, preferentemente aislantes según las condiciones de laboratorio; y un ST-Link como herramienta externa. [F08–F09]

### 9.6 Antecedente de compras locales

La BOM del 03/09 relevó alternativas en Uruguay y precios orientativos. Esas piezas pertenecían al enfoque AN1465, no a la BOM actual. Se conserva la tabla histórica para no perder los nombres, el propósito y los importes. Los importes pueden corresponder a paquetes; no se suman como presupuesto final. [F13]

| Ref. histórica | Función | Cant. | Referencia inicial | Alternativa local | UYU anotados | Condición de aquella propuesta |
|---|---|---|---|---|---|---|
| MCU1 | Microcontrolador principal | 1 | PIC16F1947 | ESP32 DevKit / ESP32-C3 disponible localmente | 700 | Reasignar GPIO/timers/ADC; validar temporización Manchester e interrupciones |
| U1 | Aislamiento óptico de transmisión | 1 | TCLT1000 | PC817 | 25 | Recalcular corriente LED y verificar CTR/tiempos con el circuito real |
| U2 | Aislamiento óptico de recepción | 1 | TCLT1000 | 6N137 | 250 | El 6N137 requiere alimentación y red de salida distinta; rediseñar RX. PC817 puede probarse como opción económica |
| Q2 | Transistor que hunde/cortocircuita controladamente el bus | 1 | MMBT2222A-TP | PN2222A | 10 | Confirmar pinout y footprint; verificar VCE(sat), corriente de base y disipación |
| Q1 | Transistor serie del limitador de corriente | 1 | PZT2222A | BD139 | 30 | Recalcular polarización, SOA, potencia, hFE y respuesta del limitador; pinout/encapsulado distinto |
| D3 | Doble diodo de referencia del limitador | 1 | BAV99-7-F | 2 × 1N4148 | 10 | Validar Vf total a la corriente real y su efecto sobre el límite de corriente |
| D4 | Zener para umbral de recepción | 1 | MM5Z5V1 (5.1 V) | 1N4733A 5.1 V / 1 W | 16 | Confirmar polaridad, tolerancia de Vz y corriente de trabajo del opto |
| D5 | Puente rectificador para bus sin polaridad | 1 | BGX50A E6327 (obsoleto) | 4 × 1N5819 | 80 | Considerar caída total Vf y footprint; comprobar que el LOW DALI siga quedando con margen |
| R5 | Limitación de corriente LED U1 | 1 | 330 Ω | 330 Ω estándar | — | Con MCU de 3.3 V recalcular IF del opto y confirmar margen |
| R4 | Resistencia de base de Q2 | 1 | 120 Ω | 120 Ω estándar | — | Verificar corriente de base y saturación de Q2 con el opto elegido |
| R8 | Descarga/pull-down de base Q2 | 1 | 1 kΩ | 1 kΩ estándar | — | Mantener apagado rápido y definido de Q2 |
| R6 | Limitación de corriente LED RX | 1 | 2.2 kΩ | 2.2 kΩ estándar | — | Recalcular corriente del LED considerando puente + Zener + Vf del opto |
| R7 | Pull-up de salida RX | 1 | 10 kΩ a +5 V | 10 kΩ estándar | — | Verificar corriente de colector y niveles VIH/VIL del MCU |
| R2 | Resistencia de sensado/limitación de corriente | 1 | 10 Ω / 1 W en Appendix A; 12 Ω en Fig. 6 | 10 Ω o 12 Ω, 1–3 W | — | Define el límite de corriente junto con Q1/D3; medir I_lim y temperatura antes de PCB final |
| R3 | Polarización del limitador | 1 | 1 kΩ / 0.25 W | 1 kΩ estándar | — | Mantener valor inicial de referencia y validar con Q1 sustituto |
| R_SWx | Pull-up para cada tecla | 4 | No forma parte del PHY AN1465 | 10 kΩ estándar | — | Puede complementarse con pull-up interno, pero para cables largos conviene externo |
| C_SWx | Filtro anti-rebote por tecla | 4 | No forma parte del PHY AN1465 | 100 nF cerámico 50 V | 5 | Ajustar RC junto con debounce de firmware; colocar cerca del MCU |
| POT1 | Entrada analógica para dimming | 1 | No forma parte de AN1465 | Potenciómetro lineal 10 kΩ de 16 mm | 50 | Confirmar recorrido mecánico y agregar filtro ADC si hace falta |
| TB_DALI | Bornera del bus DALI | 1 | Bornera de 2 vías | KF301-2 | 20 | Confirmar footprint real antes de mandar PCB |
| TB_SW | Borneras para teclas / alimentación auxiliar | 2 | — | KF301-2 / KF301-3 | 20 | Definir cantidad final de entradas antes de cerrar PCB |

La compra sugerida en esa etapa incluía cuatro PC817, dos 6N137 sólo si se rediseñaba RX, diez PN2222A, tres BD139, diez 1N4148, cinco zeners 1N4733A, ocho 1N5819, tres puentes CDBHD1100L-G, seis TCLT1000, cinco BAV99 y tres PZT2222AT3G. **No hay evidencia de que esa lista se haya comprado y no debe usarse para poblar SHBRIDGE V1.0.** [F13]

### 9.7 Vigilancia de stock

Se encontró una tarea existente **«Vigilar stock componentes DALI»**, habilitada en la consulta del 15/09. Su recurrencia es diaria, con zona America/Montevideo, y se creó con inicio el 05/09 a las 20:50:31 UTC. El objetivo es revisar especialmente PSSI2021SAY,115, ISOM8110DFG, DF10S1 y FMMT620TA en distribuidores confiables, y avisar sólo ante cambios significativos, riesgo de falta de stock, obsolescencia o una alternativa claramente más conveniente. [A01]

La consulta registra última ejecución el 14/09 a las 20:34:27 UTC y no devuelve próxima ejecución. No se recuperó el resultado de aquella ejecución ni una reserva de componentes. La tarea conserva nombres del diseño original —DF10S1 y FMMT620TA—; no consta actualización a los candidatos posteriores. No fue modificada durante esta recopilación. [A01]

## 10. KNX Virtual, ETS y prueba registrada

### 10.1 Configuración alcanzada

Se descargó KNX Virtual desde KNX Association, se instaló ETS6 Demo y se creó un proyecto. Después se abrió/configuró el entorno de demostración. La guía y los fragmentos describen estos dispositivos: [F06, C03]

| Dispositivo virtual | Función | Dirección individual usada |
|---|---|---|
| D4 | Pulsadores / KliX | 1.0.1 |
| D7 | Actuador de conmutación | 1.0.2 |
| D0 | Actuador de regulación | 1.0.3 |
| D2 | Actuador de persiana | 1.0.4 |

Un fragmento de la configuración menciona D20/TP S2 y dirección 1.0.255 para la interfaz. La conexión sí queda acreditada directamente en `prueba.xml`: **KNXnet/IP Tunneling, UDP, 127.0.0.1:3671**, sobre la propia PC. [F07, C03]

ETS es la herramienta de ingeniería y configuración: asigna direcciones, parámetros y asociaciones de objetos. La descarga de configuración prepara el comportamiento de los dispositivos. KNX Virtual ejecuta los dispositivos simulados. No hace falta suponer un controlador central KNX que mantenga todo el estado de la instalación. [F06]

### 10.2 Direcciones, objetos y DPT

La **dirección individual**, escrita con puntos, identifica el dispositivo: por ejemplo 1.0.1. La **Group Address**, escrita con barras, representa una función compartida: por ejemplo 0/0/1 para una orden de iluminación. Un Group Object es un objeto de comunicación del dispositivo que se asocia a una o más funciones configuradas. [F06]

La analogía publish/subscribe resultó útil: un pulsador publica una orden sobre una dirección de grupo y los objetos asociados pueden consumirla. Para actuar sobre una sola lámpara se usa una función cuyo mapeo y receptores correspondan sólo a ella. La dirección de grupo no es la dirección física de esa lámpara. Puede haber varios emisores, varios receptores o una relación uno a uno según la configuración. [F06]

El **Datapoint Type** determina cómo interpretar el dato. Para ON/OFF se utilizó **DPT 1.001**. El tipo no se interpreta sólo por el valor del byte ni se transporta necesariamente como identificador explícito en cada telegrama. La STM32 necesita su configuración de función/DPT asociada a la dirección de grupo. [F06]

Las operaciones discutidas fueron `GroupValueWrite` para escribir una función, `GroupValueRead` para solicitar su valor y `GroupValueResponse` para responder. TPCI y APCI forman parte de la información de transporte/aplicación que el parser debe interpretar. [F06]

### 10.3 Evidencia de `prueba.xml`

El registro comienza el **14/09/2026 a las 15:59:56.815214 UTC** en modo LinkLayer. Contiene exactamente dos entradas Telegram, ambas con `Service="L_Data.ind"` y `FrameFormat="CommonEmi"`: [F07]

| Acción interpretada | Instante UTC | Instante Uruguay, UTC−3 | RawData |
|---|---|---|---|
| ON | 16:00:06.842229 | 13:00:06.842229 | `2900BCE010010001010081` |
| OFF | 16:00:45.5473141 | 13:00:45.5473141 | `2900BCE010010001010080` |

La lectura del primer mensaje es:

| Bytes | Campo | Interpretación para esta prueba |
|---|---|---|
| `29` | Message Code | L_Data.ind: indicación de recepción. |
| `00` | Additional Information Length | No hay bloque adicional antes de los campos principales. |
| `BC` | Control Field 1 | Control de enlace. |
| `E0` | Control Field 2 | Incluye tipo de destino de grupo y controles de red. |
| `10 01` | Source Address | 1.0.1. |
| `00 01` | Destination Address | 0/0/1 en el formato de grupo utilizado. |
| `01` | Data Length | Campo de longitud del formato observado. |
| `00 81` | APDU | GroupValueWrite, valor 1. |

Para OFF, `00 81` cambia a `00 80`, con valor 0. No cambia el origen, el destino ni la operación. El XML prueba el intercambio de esos mensajes en el banco virtual; no prueba recepción por STM32, transmisión física DALI ni respuesta de una lámpara real. [F06–F07]

## 11. cEMI, telegrama KNX y transceiver simulado

### 11.1 Distinciones que se aprendieron

**cEMI**, common External Message Interface, es una representación de mensajes KNX para intercambio entre interfaces y software, independiente del medio físico. El contenido que ETS muestra en la captura es CommonEmi. No es una captura literal de la forma eléctrica y todos los detalles de enlace del bus TP1. [F06]

KNXnet/IP transporta mensajes por IP. El programa de PC puede recibir esa encapsulación, extraer/adaptar una representación KNX y entregarla por un enlace serial. Ese enlace serial también tiene su propia forma de delimitar y controlar mensajes. Son capas distintas que no se deben tratar como bytes idénticos por defecto. [F06, C03]

Un transceiver KNX comercial incorpora una interfaz host con sus servicios y protocolo propios. Estudiarlo puede justificar la frontera elegida entre PC y MCU. Esto no implica montar ese integrado en la PCB ni reproducir todas sus funciones de forma idéntica. [C03]

### 11.2 Evolución de la decisión

| Etapa | Representación prevista | Situación |
|---|---|---|
| Anteproyecto inicial | Mensajes representativos: dirección + operación + valor. | Formulación conceptual anterior. |
| Guía guardada 14/09, 17:27 UTC | cEMI completo como payload por UART. | Propuesta documentada y luego reconsiderada. |
| Conversación posterior | Telegrama KNX, con Python a cargo de adaptar la representación externa. | Preferencia posterior explícita del usuario. |
| Paso siguiente | Investigar NCN5121 y luego definir arquitectura y Python. | Último paso concreto recuperado; contrato binario sin cierre recuperado. |

La preferencia constante es que **Python no convierta las órdenes en comandos DALI ni resuelva el mapeo por su cuenta**. Se buscó que la STM32 entendiera KNX y realizara el trabajo central del gateway. La frase «Python simula un transceiver digital» describe el papel funcional de esa interfaz; no demuestra equivalencia byte a byte con TP-UART o NCN5121. [F06, C03]

### 11.3 Framing histórico, aún no definitivo

La guía propuso un contenedor UART `SOF | LENGTH | cEMI | CHECK`, por ejemplo:

```text
AA | 0B | 29 00 BC E0 10 01 00 01 01 00 81 | CRC
```

`CRC` es un marcador conceptual en el ejemplo, no un byte ya calculado ni una definición del algoritmo. Se mencionaron COBS/SLIP como alternativas. El framing fue planteado porque UART entrega un flujo de bytes y el receptor necesita delimitar mensajes, detectar errores y recuperar sincronismo. **No debe copiarse como protocolo final después de la decisión de abandonar cEMI como payload.** [F06]

La guía también distinguió `0x29 L_Data.ind` al recibir de `0x11 L_Data.req` para una solicitud de envío. Copiar una indicación recibida y reenviarla sin adaptar el servicio no equivale a construir una transmisión correcta. No se recuperó una especificación final de checksum, delimitador, longitud, escape, ACK host, baud rate, paridad, timeout o servicios soportados. [F06, C03]

### 11.4 NCN5121

El 14/09/2026 a las 18:23:10 UTC se pidió investigar **NCN5121** a fondo y avanzar lentamente antes de definir arquitectura y escribir Python. Se recuperó el comienzo de la explicación que lo identifica como transceiver KNX TP1 de onsemi y separa bus TP1, interfaz host UART/SPI y microcontrolador. [C03]

No se recuperó el resto de esa investigación ni una selección cerrada de los servicios que se emularían. Por tanto, el documento no inventa bytes de control ni da por diseñado un «emulador NCN5121». El modelo queda registrado como referencia elegida para estudiar, no como componente comprado o añadido a la V1. [C03]

## 12. Mapeo, estados y UI

### 12.1 Dos redes con direccionamientos propios

Los drivers DALI físicos no necesitan transformarse en dispositivos KNX ni recibir una dirección individual KNX. El gateway relaciona una función KNX con una dirección corta, grupo o acción DALI. Una sola luminaria puede aparecer mediante varias funciones de grupo: comando, estado, regulación, nivel y fallo. [F06]

El ejemplo documentado relaciona `0/0/1` con la función ON/OFF de DALI Short Address 0; `0/0/2` publica su estado. También se propuso `1/0/1` para actuar sobre DALI Group 0. La tabla de traducción reside en la STM32. No se recuperó una tabla grabada en firmware ni el proyecto ETS exportado que pruebe todos estos mapeos. [F06]

### 12.2 Topología de funciones propuesta

| Group Address | Función propuesta | Destino/origen DALI previsto | Evidencia |
|---|---|---|---|
| 0/0/1 | Luz 1 ON/OFF | SA0 | GA presente en la captura; vínculo con SA0 sólo propuesto. |
| 0/0/2 | Luz 1 estado ON/OFF | SA0 | Propuesta. |
| 0/1/1 | Luz 1 regulación relativa | SA0 | Propuesta. |
| 0/1/2 | Luz 1 nivel | SA0 | Propuesta. |
| 0/2/1 | Luz 1 fallo | SA0 | Propuesta. |
| 0/3/1 | Luz 2 ON/OFF | SA1 | Propuesta. |
| 0/3/2 | Luz 2 estado | SA1 | Propuesta. |
| 0/4/1 | Luz 2 regulación | SA1 | Propuesta. |
| 0/4/2 | Luz 2 nivel | SA1 | Propuesta. |
| 1/0/1 | Grupo de iluminación general ON/OFF | Grupo DALI 0 en el ejemplo | Propuesta. |
| 1/0/2 | Estado agregado | Regla a definir | Opcional en la propuesta. |

No se debe dar por elegido un DPT concreto para cada fila si no está documentado. Tampoco se definió la regla de estado agregado de un grupo: por ejemplo, si representa «todos encendidos», «alguno encendido» u otra condición. [F06]

### 12.3 Orden y estado

Una orden absoluta ON u OFF no necesita que el emisor conozca el estado previo. El emisor expresa lo que desea. Una orden relativa puede ser resuelta por el receptor a partir de su estado. En un toggle, alguien debe disponer de un estado suficientemente correcto para decidir la acción contraria. [F06]

El estado observado es otro dato. Enviar ON no demuestra por sí solo que el driver recibió la orden, la ejecutó o que la fuente luminosa funciona. El feedback tiene utilidad para una pantalla, un indicador, supervisión o para reflejar cambios originados en las entradas locales. No hace falta un controlador central KNX para que existan consumidores de esa información. [F06]

Un ciclo previsto es: pulsador virtual publica una orden, Python la transporta, STM32 aplica el mapeo, el PHY transmite DALI, la STM32 obtiene el estado disponible y publica la función KNX correspondiente. El criterio exacto de consulta, actualización, timeout y pérdida de dispositivo no quedó implementado en el material recuperado. [F05–F06]

### 12.4 UI de sólo visualización

Se propuso inicialmente una pantalla/panel para mostrar que otro participante puede estar interesado en los estados de DALI. Luego se prefirió que **la UI no genere órdenes**, para mantener el origen de las acciones en los dispositivos KNX virtuales o en los controles locales previstos. [F06, C03]

La UI vive fuera de KNX Virtual, como software del PC ligado al puente. Puede representar funcionalmente un consumidor de estados KNX, pero no por eso es un producto gráfico interno de KNX Virtual ni un equipo KNX certificado. Los datos considerados fueron ON/OFF, brillo, fallos y estados que publique el gateway. No se recuperó una UI implementada. [F06]

## 13. Firmware, pruebas y pendientes

### 13.1 Reparto lógico del software

La arquitectura de firmware discutida comprende lectura de entradas y ADC, debounce, abstracción de eventos, parser serial, parser KNX, tabla de mapeo, generación DALI, recepción DALI, temporizadores, máquinas de estado, manejo de errores y registros de diagnóstico. El desarrollo se planteó incremental y con mediciones sobre hardware real. [F04–F06]

Para el primer nivel funcional se priorizaron ON/OFF y nivel. Quedó abierta la selección exacta de comandos DALI, la política de encendido —máximo, último nivel u otra—, la traducción de regulación relativa, la periodicidad de consultas y la persistencia de configuraciones. Los ejemplos de 0–100 % no son una definición final de la conversión a la codificación de nivel DALI. [F04–F06]

No se recuperaron un repositorio, código fuente STM32 de este proyecto, un `.ioc`, configuración de timers, binario compilado, programa Python del puente ni una prueba de conexión PC↔STM32. Los archivos Python de otros trabajos que aparecieron en búsquedas generales no se incorporan a SHBRIDGE. La ausencia en esta recopilación no demuestra que nunca se hayan escrito fuera del material disponible. [F02, C03]

### 13.2 Secuencia de aceptación de laboratorio conservada

Esta secuencia procede de la liberación de V1 y el anteproyecto; se registra como plan pendiente, no como ensayos realizados. [F03, F05]

1. Inspeccionar montaje, MPNs, orientaciones, soldaduras, sockets y continuidad antes de insertar U1.
2. Verificar la ruta USB/JP7, la tensión de 5 V y la orientación de la Bluepill real.
3. Probar sólo USB, sólo 24 V y luego ambas fuentes; observar ausencia de calentamiento o activación involuntaria.
4. Medir 3,3 V, salida interna del LM317 y tensión diferencial del bus en reposo y con carga.
5. Medir el límite real de corriente y el comportamiento dinámico del limitador, con ensayos controlados acordes al transistor montado.
6. Iniciar TX con tramas espaciadas; comprobar semibits, nivel bajo/alto y distorsión mediante instrumentación.
7. Verificar RX invertido, VOL de PB10 y retardos; ensayar con el MPN realmente instalado.
8. Aumentar el tráfico hasta el necesario para la demostración sólo con estabilidad eléctrica y térmica observada.
9. Probar contactos abiertos/cerrados, extremos y puntos intermedios del reóstato y señales de 0/1,65/3,3 V con MCU alimentado.
10. Validar el transporte UART y su recuperación ante mensajes incompletos o errores, una vez definido el protocolo.
11. Integrar un driver DALI comercial y observar una acción real con su respuesta disponible.
12. Demostrar KNX→DALI, entrada local→DALI y estado DALI→KNX/UI con capturas reproducibles.

El plan evita iniciar la comprobación de Q3 con un corto manual de segundos. Los capacitores de salida almacenan energía y el límite de la fuente externa no sustituye el análisis del circuito. La temperatura superficial tampoco equivale directamente a temperatura de unión. Estas condiciones ya formaban parte del dictamen de laboratorio. [F03]

### 13.3 Matriz de pendientes

| Área | Pendiente concreto | Qué falta recuperar o definir |
|---|---|---|
| Pedido | MPN real de Q2/Q3/Q4 | Exportación final o confirmación de la selección. |
| Pedido | D3 y orientación final | Imagen de producción y respuesta definitiva a JLCPCB. |
| Pedido | Borneras y sockets | Desglose de montaje aceptado que resuelva el requisito de no soldar. |
| Pedido | Cantidades y costo | PCB ensambladas, pago, cupón, envío y estado definitivo. |
| UART | Retorno MCU→PC | Pin/conexión física, adaptador y referencia de masa MCU. |
| Protocolo host | Framing del telegrama KNX | Payload, servicios, longitud, checksum/CRC, escape y resincronización. |
| KNX | NCN5121 | Completar estudio y decidir qué servicios se imitan. |
| KNX | Proyecto ETS final | Exportación `.knxproj`, GA, objetos y parámetros definitivos. |
| Firmware | Bajo nivel DALI | Timers, Manchester, ventanas y parser RX. |
| Firmware | Mapeo | Funciones/DPT, direcciones DALI, reglas de comando/estado. |
| Firmware | Mandos locales/remotos | Política de cambios, toggle, posición de potenciómetro y reinicio. |
| Hardware | Q3 | Corriente, VCE y comportamiento térmico bajo el tráfico requerido. |
| Hardware | LM317 | Tensión, estabilidad, carga mínima y temperatura. |
| Hardware | RX | Umbrales, VOL y temporización con piezas reales. |
| Hardware | MLCC | Capacitancia efectiva y respuesta bajo tensión. |
| Banco | Driver/luminaria | Modelo elegido, cantidad y disponibilidad; no se recuperó selección final. |
| Evidencia | Validación física | Capturas de osciloscopio, registros UART/DALI y resultados repetibles. |
| Documento | Coherencia | Retirar definiciones superadas y actualizar cronograma/roles donde difieran. |

## 14. Anteproyecto, equipo, cronograma y criterios de éxito

### 14.1 Identificación y roles del anteproyecto

| Integrante | Número que figura en la portada | Responsabilidad principal documentada |
|---|---:|---|
| Agustina Crosa | 282801 | Simulación, integración y validación. |
| Hernán Ochoteco | 271074 | Firmware y desarrollo de software. |
| Manuel Oyharzabal | 312820 | Diseño de hardware. |

Los tutores son Nicolás Cremona y Diego Sáez. Las tareas se describen como colaborativas, con responsables principales, sin excluir revisión conjunta de arquitectura, integración, ensayos y documentación. [F05]

Existe una discrepancia de nombres: el archivo `.gan` registra como tercer recurso **«Agustín»**, mientras el anteproyecto nombra a **Agustina Crosa**. No se modifica la fuente ni se inventa una equivalencia administrativa; se registra para corregir al actualizar el cronograma. [F05, F16]

### 14.2 Estructura documental

El PDF de septiembre contiene Problema y necesidad; Solución propuesta y arquitectura; Módulos y alcance; Plan de trabajo y roles; Entregables y criterios de éxito; Conclusiones; y un apéndice con Gantt. Tiene 27 páginas físicas, con portada, índice y numeración interna propia. [F05]

Se pidió ampliar el capítulo 2 con la explicación de DALI y KNX y desarrollar en el capítulo 3 la justificación del lado KNX simulado por serial. La fuente DALI propia se confirmó como componente central del proyecto, no como ampliación opcional. La validación final debía utilizar esa fuente aunque se pudiera utilizar otra temporalmente como referencia de laboratorio. [F05, C01]

El 10/09 se observó que el informe debía reflejar también switch, potenciómetro y entrada directa con sus circuitos de acondicionamiento. La propuesta fue incorporarlos a problema, arquitectura, alcance, plan, entregables y criterios de éxito. El PDF recuperado de ese día todavía centra el relato en el gateway; no se recuperó el documento final que acredite todas esas incorporaciones. [F05, C01]

El ZIP Blueprint del 03/09 contiene `main.tex`, portada, capítulos, apéndice, bibliografía e imágenes. Algunos capítulos recuperados, como la validación inicial y el plan de roles, contienen encabezados y comentarios de plantilla sin desarrollo. No deben citarse como ensayos realizados ni como la versión final del anteproyecto. [F17]

### 14.3 Planificación almacenada

El archivo Gantt propone un horizonte del **31/08 al 30/11/2026**. Todas las tareas conservan progreso 0 en ese archivo. Se presenta como planificación, no como estado real del trabajo: por ejemplo, el plan ubica diseño y pedido en fechas posteriores a la existencia de archivos de fabricación del 07/09. [F16]

| Tarea | Inicio previsto | Duración almacenada | Detalle |
|---|---|---|---|
| Investigación de DALI y KNX | 2026-08-31 | 10 días de planificación | Estudio de arquitectura, direccionamiento, tramas, temporización y alcance relevante de ambos estándares. |
| Estudio de documentación Microchip y circuitos de referencia | 2026-08-31 | 15 días de planificación | Revisión de notas de aplicación y circuitos de referencia para PHY DALI, aislamiento y fuente de bus. |
| Definición de arquitectura y requisitos | 2026-09-07 | 10 días de planificación | Congelar alcance: KNX simulado por serial; PHY DALI y fuente DALI propios; definición de interfaces. |
| Investigación y arquitectura de firmware | 2026-09-07 | 15 días de planificación | Diseño preliminar de máquinas de estado, temporizadores, Manchester, parser serial y mapeo KNX-DALI. |
| Diseño esquemático completo | 2026-09-14 | 10 días de planificación | Microcontrolador, alimentación, fuente DALI, PHY TX/RX, aislamiento, conectores y puntos de prueba. |
| Diseño, revisión y cierre de PCB | 2026-09-21 | 10 días de planificación | Layout, revisión ERC/DRC, revisión de footprints, separación de dominios y preparación para fabricación. |
| Preparación Gerbers, BOM y CPL | 2026-10-05 | 3 días de planificación | — |
| Pedido de PCB | 2026-10-07 | Hito | — |
| Fabricación, ensamblado y envío desde China | 2026-10-08 | 12 días de planificación | Periodo externo de fabricación, ensamblado y transporte del prototipo. |
| Recepción de PCB | 2026-10-26 | Hito | — |
| Desarrollo del simulador KNX por serial | 2026-10-05 | 10 días de planificación | Generación y recepción de mensajes representativos del lado KNX. |
| Implementación de firmware DALI base | 2026-10-05 | 15 días de planificación | Estructuras de trama, Manchester, temporización y máquinas de estado, inicialmente sin validación sobre bus real. |
| Desarrollo de lógica de traducción KNX-DALI | 2026-10-12 | 15 días de planificación | Tabla de mapeo, interpretación de comandos y generación de estados en ambos sentidos. |
| Puesta en marcha y validación eléctrica | 2026-10-26 | 10 días de planificación | Inspección, alimentación, fuente DALI, limitación de corriente y comprobación de TX/RX mediante instrumentación. |
| Ajuste de firmware sobre hardware real | 2026-11-02 | 10 días de planificación | Ajuste de temporizaciones y comportamiento a partir de mediciones reales. |
| Integración completa KNX simulado - gateway - DALI | 2026-11-09 | 10 días de planificación | — |
| Ensayos finales y criterios de éxito | 2026-11-16 | 10 días de planificación | Pruebas extremo a extremo, capturas de osciloscopio/analizador lógico y registro de resultados. |
| Documentación técnica continua | 2026-08-31 | 66 días de planificación | Registro de decisiones, cálculos, esquemáticos, firmware, modificaciones, ensayos y resultados. |
| Cierre de informe y preparación de defensa | 2026-11-16 | 10 días de planificación | — |
| Entrega final | 2026-11-30 | Hito | — |

La planificación asigna firmware principalmente a Hernán; esquema, PCB, Gerbers, pedido y puesta en marcha eléctrica a Manuel; simulación y validación al tercer recurso; y documentación e integración compartidas. Los porcentajes son cargas planificadas del archivo, no horas registradas. [F16]

### 14.4 Entregables y éxito

El anteproyecto prevé placa fabricada y ensamblada, fuente DALI propia, PHY TX/RX, firmware, entorno KNX simulado, archivos de diseño y documentación con decisiones y resultados. [F05]

Los criterios de éxito son verificar alimentaciones, tensión y limitación de bus, TX/RX con niveles y tiempos correctos, generación y reconocimiento Manchester, y actuación ON/OFF/nivel sobre un dispositivo comercial. La demostración principal debe ser repetible en ambos sentidos: KNX simulado→gateway→DALI real y respuesta/estado DALI→gateway→KNX simulado. Se esperan capturas de osciloscopio o analizador lógico y registros de mensajes. [F05]

La mención del anteproyecto a que el alcance fue presentado y validado por los docentes es una declaración del documento. No se recuperó acta o mensaje independiente de esa aprobación. La evidencia experimental disponible en esta recopilación se limita a la prueba virtual KNX; no equivale a cumplir todos los criterios. [F05, F07]

## 15. Decisiones que no deben perderse y discrepancias abiertas

### 15.1 Reglas de trabajo y decisiones vigentes

- Trabajar paso a paso, con explicaciones conceptuales antes de avanzar al código cuando se solicite.
- Mantener la V1 de laboratorio y no rediseñar desde cero ni agregar funciones por precaución sin un bloqueo concreto.
- Identificar nodo, pin, componente, causa y corrección exacta ante un error real.
- Separar símbolo, MPN, encapsulado y footprint; la apariencia de una captura o modelo 3D no basta.
- Mantener Bluepill y las dos fuentes externas; las alternativas de alimentación interna son históricas.
- Mantener GND MCU y GND_DALI separados y conservar el retorno limitado DALI_B.
- La fuente DALI propia, TX/RX y Manchester en MCU son parte del proyecto.
- El KNX TP1 físico queda fuera de V1; Python aporta la interfaz virtual.
- El mapeo KNX↔DALI reside en la STM32.
- La UI muestra estados; no genera órdenes de control.
- No confundir la guía cEMI con la decisión posterior de transportar telegrama KNX.
- Priorizar el requisito de no soldar manualmente y resolver explícitamente las exclusiones del montaje.
- Al devolver archivos de proyecto, eliminar sufijos de carga como «(1)» y «(2)» y mantener los nombres limpios, con versiones separadas cuando haga falta.

Estas reglas se reconstruyen de los handoffs y pedidos del usuario; no constituyen nuevas decisiones introducidas por esta recopilación. [F01, F03, F06, C02–C03]

### 15.2 Tabla de discrepancias resueltas y abiertas

| Tema | Información anterior | Evidencia posterior o contraste | Estado consolidado |
|---|---|---|---|
| Dictamen Q3 | No fabricable; cambiar dispositivo. | Revisión de alcance permite conservarlo en V1 de laboratorio. | Veredicto anterior sustituido; ensayo pendiente. |
| Filtro de entradas | Sospecha de capacitor en paralelo con Rserie. | Auditoría confirma filtro a masa desde nodo MCU. | Duda resuelta en esa revisión. |
| Reóstato | Tabla inicial lo ubicó con 10 kΩ de pull-up. | Revisión explícita: JP 2–3, pull-up 1 kΩ. | Conservar la tabla corregida. |
| R18 | Confusión con 560 Ω. | Handoff y BOM: 3,3 kΩ. | Valor consolidado. |
| R14 | 3,92 Ω. | PCB/BOM_READY/JLC: 3,9 Ω. | Valor ya actualizado en archivos recuperados. |
| PSSI | Resistencia confundida en serie con VS. | VS directo; R19 entre VS y REXT. | Conexión consolidada. |
| KNX retorno | Handoff de hardware decía que no se implementaba. | Anteproyecto y conversación reciente requieren retorno de estados. | Objetivo bidireccional; conexión TX pendiente. |
| Payload serial | cEMI en guía. | Preferencia posterior por telegrama KNX y estudio NCN5121. | Guía histórica; contrato definitivo no recuperado. |
| Q2/Q3/Q4 | FMMT620TA en BOM. | Respuesta del 10/09 aprueba NSS1C201LT1G. | MPN de pedido por confirmar. |
| Borneras | BOM revisada promete montaje por JLC. | JLC FINAL las excluye y anota soldadura manual. | Cierre pendiente frente al requisito del usuario. |
| Rotación Q4 | REV3 contiene 0°. | Memoria de revisión visual indica 180°. | No inferir orientación final sin su preview. |
| D3 | Revisión de diseño favorable. | JLC consulta polaridad antes de continuar. | Falta confirmación final de producción. |
| Fuente activa | Existen 04_DALI_PSU y 04_POWER. | Jerarquía auditada utiliza 04_POWER. | Usar hoja activa, no la de nombre parecido. |
| Tercer integrante | Gantt dice Agustín. | PDF dice Agustina Crosa. | Corregir consistencia documental. |
| Fechas Gantt | Diseño/pedido previstos en septiembre/octubre. | Paquete de fabricación ya existe el 07/09. | Plan almacenado desactualizado respecto de hitos documentales. |

### 15.3 Lo que esta recopilación no puede recuperar por sí sola

Faltan la totalidad de mensajes de algunos chats, imágenes de montaje concretas, el resto de la investigación NCN5121, el desglose definitivo de JLCPCB, la confirmación del transistor instalado, respuesta al correo de D3, proyecto ETS final, fuente Python/STM32 y resultados del banco DALI real. No se rellenan con suposiciones.

La próxima continuación del proyecto puede partir de este documento: estudiar la interfaz NCN5121 elegida, cerrar el contrato digital y el retorno físico, y conservar las decisiones de hardware ya adoptadas. En paralelo, el expediente de fabricación se completa con la versión efectiva del pedido y las confirmaciones pendientes. Esto expresa el estado reconstruido; no autoriza nuevos cambios de PCB, compras o producción.

## 16. Registro de fuentes e inventario de archivos

### 16.1 Fuentes principales

| Código | Fuente | Alcance utilizado |
|---|---|---|
| F00 | `Pasted markdown.md`, cargado el 03/09; transcripción de 22–24/08. | Origen, preguntas, ramas exploratorias y componentes iniciales. |
| F01 | `Se ha pegado el markdown.md`, 05/09. | Handoff de arquitectura, alimentación, entradas y DALI. |
| F02 | `Se ha pegado el markdown(1).md`, 06/09. | Auditoría independiente inicial, conexiones, PCB y advertencias. |
| F03 | `Se ha pegado el markdown(2).md`, 06/09. | Revisión de alcance que sustituye el veredicto anterior. |
| F04 | `Pasted text(20260827-211852).txt`. | Pedido detallado de investigación y requisitos iniciales. |
| F05 | `main(1).pdf`, cargado el 10/09. | Anteproyecto de septiembre, portada, alcance, roles y criterios. |
| F06 | `Guia_KNX_Virtual_DALI_SmartHome_Bridge.md`, 14/09, 17:27 UTC. | Conceptos, prueba, GA, arquitectura cEMI y UI; versión histórica. |
| F07 | `prueba.xml`, 14/09. | Registro real de dos telegramas del banco virtual. |
| F08 | `SHBRIDGE1.0_JLCPCB_FINAL.xlsx` y BOM CSV, 07/09. | Lista de compra, 50 designadores, exclusiones y auditoría de paquete. |
| F09 | `BOM_SHBRIDGE_V1.xlsx`, `BOM_SHBRIDGE_V1_REVISED_EN.xlsx` y checklist previo. | Evolución de valores, MPN, sustituciones y condiciones. |
| F10 | `SHBRIDGE1.0_BOM_READY.zip` y su README. | Jerarquía completa y alcance de actualización de metadatos. |
| F11 | CPL inicial, CORRECTED, REV2 y REV3, 07/09. | Diferencias exactas de rotaciones. |
| F12 | `SHBRIDGE1.0(1).kicad_pcb`, carga del 07/09, y archivos KiCad anteriores. | Lectura de referencias, valores y conexiones de pads. |
| F13 | `SmartHome_Bridge_BOM_DALI_Uruguay.xlsx`, 03/09. | Exploración AN1465, opciones locales e importes históricos. |
| F14 | `slvrbr6.pdf`, `tidufb0.pdf`, DALI Quick Start y DALI Click. | Referencias de fabricante/alianza conservadas en el expediente. |
| F15 | `C152544.pdf`, 10/09. | Datasheet del candidato NSS1C201L/NSV1C201L. |
| F16 | `SmartHome_Bridge_PI3.gan` y su PNG, 10/09. | Planificación, recursos y porcentajes de asignación. |
| F17 | `Anteproyecto_PI3_Blueprint_Corregida.zip`, 03/09. | Fuentes LaTeX tempranas y estructura de la plantilla. |
| C01 | Fragmentos recuperados de conversaciones DALI de 27/08, 03/09 y 10/09. | Fuente propia obligatoria, alcance y control local. |
| C02 | «Auditoría del esquemático» y «Analizar shortfall JLCPCB», fragmentos y contexto conservado. | Preparación del pedido, preferencias, sustitución del 10/09 y correo D3. |
| C03 | «Puente KNX Serial», 14/09, fragmentos y contexto conservado. | ETS, preferencias recientes, telegrama KNX y NCN5121. |
| A01 | Consulta de la tarea existente «Vigilar stock componentes DALI», 15/09. | Estado y alcance de la vigilancia; no stock de piezas. |

Los códigos C describen fragmentos recuperados, no transcripciones completas. En particular, la aprobación del NSS1C201LT1G se atribuye a una respuesta anterior del asistente; la selección final por el usuario sigue sin constar. El registro F00 conserva texto original de otra etapa, con propuestas que no forman parte de la V1.

### 16.2 Referencias técnicas ya utilizadas por el proyecto

Estos enlaces se conservan como bibliografía del expediente. No se presentan como una nueva revisión de versiones, stock o certificación.

- [TI TIDA-010963, guía](https://www.ti.com/lit/ug/tidufb0/tidufb0.pdf).
- [TI TIDA-010963, esquemático](https://www.ti.com/lit/df/slvrbr6/slvrbr6.pdf).
- [TI LM317](https://www.ti.com/lit/ds/symlink/lm317.pdf).
- [TI ISOM8110](https://www.ti.com/lit/ds/symlink/isom8110.pdf).
- [Diodes FMMT620](https://www.diodes.com/assets/Datasheets/FMMT620.pdf).
- [onsemi DF10S](https://www.onsemi.com/download/data-sheet/pdf/df10s-d.pdf).
- [Nexperia PSSI2021SAY](https://assets.nexperia.com/documents/data-sheet/PSSI2021SAY.pdf).
- [ST STM32F103C8](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf).
- [Microchip AN1465](https://ww1.microchip.com/downloads/en/Appnotes/01465A.pdf), referencia anterior.
- [KNX Virtual 2, documentación de KNX Association](https://support.knx.org/hc/en-us/sections/23243728353682-KNX-Virtual-2).

`tidt312.pdf` corresponde a PMP22822, una alternativa Fly-Buck que quedó fuera de la alimentación V1. El anteproyecto propuesto por la materia también se conserva en `PI3_Proyectos_Propuestos_2026.pptx.pdf`. No se confunden con el circuito final de SHBRIDGE.

### 16.3 Archivos recuperados y organización del paquete

El paquete conserva los originales recuperados en carpetas separadas por fecha y revisión. Se eliminan sufijos de carga «(1)», «(2)», etc. de los nombres de los archivos sueltos entregados, sin reemplazar una versión con otra. Los archivos comprimidos originales se mantienen byte por byte, incluido su contenido interno. El inventario registra los nombres originales para conservar la trazabilidad. Se incluye además un manifiesto con SHA-256 para identificar cada archivo.

Se conservaron **58 archivos fuente**; esta cifra incluye revisiones y duplicados documentales. Los archivos internos de los ZIP no se cuentan de nuevo.

| N.º | Nombre original | Fecha de incorporación | Ruta dentro del paquete |
|---|---|---|---|
| 1 | 03_DALI_Interface(1).kicad_sch | 2026-09-06 | `fuentes/2026-09-06/001/03_DALI_Interface.kicad_sch` |
| 2 | 03_DALI_Interface(2).kicad_sch | 2026-09-07 | `fuentes/2026-09-07/002/03_DALI_Interface.kicad_sch` |
| 3 | 03_DALI_Interface.kicad_sch | 2026-09-06 | `fuentes/2026-09-06/003/03_DALI_Interface.kicad_sch` |
| 4 | 04_DALI_PSU(1).kicad_sch | 2026-09-07 | `fuentes/2026-09-07/004/04_DALI_PSU.kicad_sch` |
| 5 | 04_DALI_PSU.kicad_sch | 2026-09-06 | `fuentes/2026-09-06/005/04_DALI_PSU.kicad_sch` |
| 6 | Anteproyecto_PI3_Blueprint_Corregida.zip | 2026-09-03 | `fuentes/2026-09-03/006/Anteproyecto_PI3_Blueprint_Corregida.zip` |
| 7 | Arquitectura del SmartHome Bridge KNX-DALI.png | 2026-09-10 | `fuentes/2026-09-10/007/Arquitectura_del_SmartHome_Bridge_KNX-DALI.png` |
| 8 | BOM_SHBRIDGE_V1.xlsx | 2026-09-06 | `fuentes/2026-09-06/008/BOM_SHBRIDGE_V1.xlsx` |
| 9 | BOM_SHBRIDGE_V1_REVISED_EN(1).xlsx | 2026-09-06 | `fuentes/2026-09-06/009/BOM_SHBRIDGE_V1_REVISED_EN.xlsx` |
| 10 | BOM_SHBRIDGE_V1_REVISED_EN.xlsx | 2026-09-06 | `fuentes/2026-09-06/010/BOM_SHBRIDGE_V1_REVISED_EN.xlsx` |
| 11 | BOM_SmartHome_Bridge(1).xlsx | 2026-09-05 | `fuentes/2026-09-05/011/BOM_SmartHome_Bridge.xlsx` |
| 12 | BOM_SmartHome_Bridge.xlsx | 2026-09-05 | `fuentes/2026-09-05/012/BOM_SmartHome_Bridge.xlsx` |
| 13 | C152544.pdf | 2026-09-10 | `fuentes/2026-09-10/013/C152544.pdf` |
| 14 | dali-quick-start-guide_public-v1_1_april-2023.pdf | 2026-09-05 | `fuentes/2026-09-05/014/dali-quick-start-guide_public-v1_1_april-2023.pdf` |
| 15 | DALI_click_v101_Schematic.pdf | 2026-09-05 | `fuentes/2026-09-05/015/DALI_click_v101_Schematic.pdf` |
| 16 | gerbers.7z | 2026-09-07 | `fuentes/2026-09-07/016/gerbers.7z` |
| 17 | gerbers.zip | 2026-09-07 | `fuentes/2026-09-07/017/gerbers.zip` |
| 18 | Guia_KNX_Virtual_DALI_SmartHome_Bridge.md | 2026-09-14 | `fuentes/2026-09-14/018/Guia_KNX_Virtual_DALI_SmartHome_Bridge.md` |
| 19 | main(1).pdf | 2026-09-10 | `fuentes/2026-09-10/019/main.pdf` |
| 20 | Pasted markdown.md | 2026-09-03 | `fuentes/2026-09-03/020/Pasted_markdown.md` |
| 21 | Pasted text(20260827-211852).txt | 2026-08-27 | `fuentes/2026-08-27/021/Pasted_text(20260827-211852).txt` |
| 22 | PI3_Proyectos_Propuestos_2026.pptx.pdf | 2026-08-27 | `fuentes/2026-08-27/022/PI3_Proyectos_Propuestos_2026.pptx.pdf` |
| 23 | prueba.xml | 2026-09-14 | `fuentes/2026-09-14/023/prueba.xml` |
| 24 | Se ha pegado el markdown(1).md | 2026-09-06 | `fuentes/2026-09-06/024/Se_ha_pegado_el_markdown.md` |
| 25 | Se ha pegado el markdown(2).md | 2026-09-06 | `fuentes/2026-09-06/025/Se_ha_pegado_el_markdown.md` |
| 26 | Se ha pegado el markdown.md | 2026-09-05 | `fuentes/2026-09-05/026/Se_ha_pegado_el_markdown.md` |
| 27 | SHBRIDGE1.0(1).csv | 2026-09-07 | `fuentes/2026-09-07/027/SHBRIDGE1.0.csv` |
| 28 | SHBRIDGE1.0(1).kicad_pcb | 2026-09-07 | `fuentes/2026-09-07/028/SHBRIDGE1.0.kicad_pcb` |
| 29 | SHBRIDGE1.0(2).csv | 2026-09-07 | `fuentes/2026-09-07/029/SHBRIDGE1.0.csv` |
| 30 | SHBRIDGE1.0(3).csv | 2026-09-07 | `fuentes/2026-09-07/030/SHBRIDGE1.0.csv` |
| 31 | SHBRIDGE1.0(4).csv | 2026-09-07 | `fuentes/2026-09-07/031/SHBRIDGE1.0.csv` |
| 32 | SHBRIDGE1.0(5).csv | 2026-09-07 | `fuentes/2026-09-07/032/SHBRIDGE1.0.csv` |
| 33 | SHBRIDGE1.0(6).csv | 2026-09-07 | `fuentes/2026-09-07/033/SHBRIDGE1.0.csv` |
| 34 | SHBRIDGE1.0-all-pos(1).csv | 2026-09-07 | `fuentes/2026-09-07/034/SHBRIDGE1.0-all-pos.csv` |
| 35 | SHBRIDGE1.0-all-pos(2).csv | 2026-09-07 | `fuentes/2026-09-07/035/SHBRIDGE1.0-all-pos.csv` |
| 36 | SHBRIDGE1.0-all-pos.csv | 2026-09-07 | `fuentes/2026-09-07/036/SHBRIDGE1.0-all-pos.csv` |
| 37 | SHBRIDGE1.0-B_Cu.zip | 2026-09-07 | `fuentes/2026-09-07/037/SHBRIDGE1.0-B_Cu.zip` |
| 38 | SHBRIDGE1.0.csv | 2026-09-07 | `fuentes/2026-09-07/038/SHBRIDGE1.0.csv` |
| 39 | SHBRIDGE1.0.kicad_pcb | 2026-09-06 | `fuentes/2026-09-06/039/SHBRIDGE1.0.kicad_pcb` |
| 40 | SHBRIDGE1.0.kicad_pro | 2026-09-06 | `fuentes/2026-09-06/040/SHBRIDGE1.0.kicad_pro` |
| 41 | SHBRIDGE1.0.kicad_sch | 2026-09-06 | `fuentes/2026-09-06/041/SHBRIDGE1.0.kicad_sch` |
| 42 | SHBRIDGE1.0_BOM_READY.zip | 2026-09-06 | `fuentes/2026-09-06/042/SHBRIDGE1.0_BOM_READY.zip` |
| 43 | SHBRIDGE1.0_GERBERS.zip | 2026-09-07 | `fuentes/2026-09-07/043/SHBRIDGE1.0_GERBERS.zip` |
| 44 | SHBRIDGE1.0_JLCPCB_BOM.csv | 2026-09-07 | `fuentes/2026-09-07/044/SHBRIDGE1.0_JLCPCB_BOM.csv` |
| 45 | SHBRIDGE1.0_JLCPCB_CPL.csv | 2026-09-07 | `fuentes/2026-09-07/045/SHBRIDGE1.0_JLCPCB_CPL.csv` |
| 46 | SHBRIDGE1.0_JLCPCB_CPL_CORRECTED.csv | 2026-09-07 | `fuentes/2026-09-07/046/SHBRIDGE1.0_JLCPCB_CPL_CORRECTED.csv` |
| 47 | SHBRIDGE1.0_JLCPCB_CPL_REV2(1).csv | 2026-09-07 | `fuentes/2026-09-07/047/SHBRIDGE1.0_JLCPCB_CPL_REV2.csv` |
| 48 | SHBRIDGE1.0_JLCPCB_CPL_REV2.csv | 2026-09-07 | `fuentes/2026-09-07/048/SHBRIDGE1.0_JLCPCB_CPL_REV2.csv` |
| 49 | SHBRIDGE1.0_JLCPCB_CPL_REV3.csv | 2026-09-07 | `fuentes/2026-09-07/049/SHBRIDGE1.0_JLCPCB_CPL_REV3.csv` |
| 50 | SHBRIDGE1.0_JLCPCB_FINAL.xlsx | 2026-09-07 | `fuentes/2026-09-07/050/SHBRIDGE1.0_JLCPCB_FINAL.xlsx` |
| 51 | SHBRIDGE1.0_JLCPCB_UPLOAD_PACKAGE.zip | 2026-09-07 | `fuentes/2026-09-07/051/SHBRIDGE1.0_JLCPCB_UPLOAD_PACKAGE.zip` |
| 52 | slvrbr6.pdf | 2026-09-05 | `fuentes/2026-09-05/052/slvrbr6.pdf` |
| 53 | SmartHome_Bridge_BOM_DALI_Uruguay.xlsx | 2026-09-03 | `fuentes/2026-09-03/053/SmartHome_Bridge_BOM_DALI_Uruguay.xlsx` |
| 54 | SmartHome_Bridge_PI3.gan | 2026-09-10 | `fuentes/2026-09-10/054/SmartHome_Bridge_PI3.gan` |
| 55 | SmartHome_Bridge_PI3.png | 2026-09-10 | `fuentes/2026-09-10/055/SmartHome_Bridge_PI3.png` |
| 56 | tidt312(1).pdf | 2026-09-05 | `fuentes/2026-09-05/056/tidt312.pdf` |
| 57 | tidt312.pdf | 2026-09-05 | `fuentes/2026-09-05/057/tidt312.pdf` |
| 58 | tidufb0.pdf | 2026-09-05 | `fuentes/2026-09-05/058/tidufb0.pdf` |

### 16.4 Material localizado sólo por metadatos

| Archivo | Fecha | Cobertura |
|---|---|---|
| Diagrama de comunicación KNX-DALI con microcontrolador.png | 2026-09-10 | Localizado; contenido no incorporado como archivo adicional. |
| Arquitectura del puente domótico KNX-DALI.png | 2026-09-10 | Localizado; contenido no incorporado como archivo adicional. |
| DALI_click_v101_Schematic(1).pdf | 2026-09-05 | Localizado; contenido no incorporado como archivo adicional. |
| dali-quick-start-guide_public-v1_1_april-2023(1).pdf | 2026-09-05 | Localizado; contenido no incorporado como archivo adicional. |
| tidufb0(1).pdf | 2026-09-05 | Localizado; contenido no incorporado como archivo adicional. |
| Flujos bidireccionales KNX-DALI.png | 2026-09-10 | Localizado; contenido no incorporado como archivo adicional. |
| Diagrama de flujo KNX y DALI.png | 2026-09-10 | Localizado; contenido no incorporado como archivo adicional. |
| Diagrama de flujo KNX-DALI bidireccional.png | 2026-09-08 | Localizado; contenido no incorporado como archivo adicional. |

Los metadatos de un archivo o el título de una conversación no prueban su contenido ni una validación técnica. Se listan para facilitar una recuperación posterior, sin utilizarlos para inventar decisiones del proyecto.

### 16.5 Alcance de la revisión realizada para esta recopilación

Se leyeron las notas de arquitectura, las dos auditorías y la guía KNX; se extrajeron el anteproyecto, las tablas de BOM, el Gantt y los archivos de posiciones; se contrastaron referencias y pads del PCB; se identificó la captura XML; y se revisaron versiones documentales y fragmentos de conversación. Se preservaron las fuentes en un paquete separado.

No se modificó la electrónica, no se ejecutó firmware, no se realizaron mediciones físicas, no se cambió el pedido y no se autorizó producción. Las decisiones posteriores a los documentos se señalan expresamente para que esta recopilación sirva como continuidad del trabajo y no vuelva a introducir alternativas descartadas.
