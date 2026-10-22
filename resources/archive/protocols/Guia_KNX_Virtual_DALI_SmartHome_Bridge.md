# Guía conceptual y arquitectura KNX Virtual ↔ SmartHome Bridge ↔ DALI

## 1. Objetivo de esta guía

Este documento resume y organiza todo lo aprendido durante la puesta en marcha de **KNX Virtual**, **ETS6** y el análisis de telegramas KNX, y fija la arquitectura acordada para el proyecto **SmartHome Bridge**.

El objetivo no es solamente describir qué botones se presionaron en ETS o KNX Virtual, sino construir un modelo conceptual claro de:

- qué es KNX y cómo se comunica una instalación KNX;
- qué papel cumple ETS;
- qué simula KNX Virtual;
- qué son las direcciones individuales, las direcciones de grupo y los objetos de comunicación;
- qué es un DPT;
- qué es un telegrama KNX y qué significan TPCI, APCI y cEMI;
- cómo funciona KNXnet/IP Tunneling;
- qué diferencia existe entre una orden y un estado;
- cómo se relaciona el lado KNX con una red DALI;
- dónde debe vivir el mapeo KNX ↔ DALI;
- qué debe hacer el programa de PC y qué debe hacer la STM32;
- cómo incorporar una interfaz gráfica sin convertirla en el origen de los comandos;
- qué parte de un transceiver KNX estamos simulando realmente.

La conclusión arquitectónica principal es la siguiente:

> **KNX Virtual simula el ecosistema KNX; el programa de PC abstrae la interfaz física/KNXnet-IP y transporta telegramas cEMI por UART; la STM32 interpreta KNX, realiza el mapeo KNX ↔ DALI y controla la red DALI real.**

---

# 2. Qué es KNX

**KNX** es un estándar de automatización de edificios orientado a sistemas distribuidos. Permite integrar funciones como iluminación, climatización, persianas, sensores, visualización, seguridad y gestión energética.

Una idea fundamental es que una instalación KNX **no necesita un controlador central** que mantenga toda la lógica y todo el estado de la red.

En una instalación típica existen múltiples dispositivos autónomos:

```text
Pulsadores
Sensores
Actuadores
Termostatos
Pantallas
Interfaces
Gateways
```

Todos pueden intercambiar información a través del bus KNX.

Un ejemplo mínimo sería:

```text
Pulsador KNX                  Actuador KNX
    1.0.1                         1.0.2
       │                             │
       └────────── BUS KNX ──────────┘
```

El pulsador no necesita preguntarle a un servidor central qué debe hacer. Está parametrizado para transmitir determinados telegramas cuando ocurre un evento. El actuador está parametrizado para reaccionar a los telegramas correspondientes.

Esta naturaleza distribuida es una de las claves para entender todo lo demás.

---

# 3. ETS: Engineering Tool Software

## 3.1 Qué es ETS

**ETS — Engineering Tool Software** es la herramienta oficial de KNX Association para diseñar, configurar, parametrizar y poner en servicio instalaciones KNX.

ETS no es:

- el protocolo KNX;
- un dispositivo KNX;
- el controlador central de la instalación;
- un programa que deba estar permanentemente ejecutándose para que los dispositivos funcionen.

ETS es fundamentalmente una **herramienta de ingeniería y commissioning**.

Con ETS se puede:

- crear la topología del proyecto;
- agregar dispositivos;
- asignar direcciones individuales;
- configurar parámetros de dispositivos;
- visualizar y enlazar objetos de comunicación;
- crear direcciones de grupo;
- asociar DPT a objetos o direcciones de grupo;
- descargar la configuración a los dispositivos;
- monitorizar el bus;
- enviar telegramas de prueba;
- diagnosticar una instalación.

## 3.2 Qué ocurre al hacer `Download`

Cuando se ejecuta una descarga desde ETS, ETS transfiere la parametrización del proyecto al dispositivo correspondiente.

Conceptualmente:

```text
Proyecto ETS
 ├── dirección individual
 ├── parámetros
 ├── objetos de comunicación
 ├── direcciones de grupo
 └── configuración de aplicación
              │
              │ Download
              ▼
       Dispositivo KNX
```

Una vez programados los dispositivos, ETS puede desconectarse y la instalación continúa operando.

Por eso la comunicación normal no debe imaginarse como:

```text
Pulsador → ETS → Actuador
```

sino como:

```text
Pulsador ─────── BUS KNX ───────► Actuador
                   │
                   └─────────────► ETS puede observar
```

---

# 4. Qué es KNX Virtual

**KNX Virtual** es una herramienta de KNX Association que simula una instalación KNX.

En lugar de disponer físicamente de:

```text
pulsador KNX real
      │
      │ TP1
      ▼
actuador KNX real
```

se dispone de dispositivos software conectados a un bus KNX simulado.

En la prueba utilizada aparecieron, entre otros:

```text
D4 → pulsadores / KliX
D7 → switching actuator
D0 → dimming actuator
D2 → blinds/shutter actuator
```

Después de descargar desde ETS el proyecto de demostración, los dispositivos virtuales quedaron parametrizados y comenzaron a intercambiar telegramas igual que los dispositivos KNX que representan.

## 4.1 Interfaz de KNX Virtual

KNX Virtual expone una interfaz **KNXnet/IP Tunneling** para permitir que ETS u otro cliente KNX acceda al bus simulado.

La configuración por defecto utilizada es:

```text
IP:     127.0.0.1
Puerto: 3671
Transporte IP: UDP
```

`127.0.0.1` es la dirección de loopback, es decir, la misma PC.

La comunicación observada fue por tanto:

```text
ETS
 │
 │ KNXnet/IP Tunneling sobre UDP/IP
 ▼
KNX Virtual
 │
 ▼
bus KNX simulado
```

---

# 5. Dirección individual KNX

Una **Individual Address** identifica a un dispositivo KNX concreto dentro de la topología.

Se suele escribir con puntos:

```text
Área.Línea.Dispositivo
```

Por ejemplo:

```text
1.0.1
1.0.2
1.0.3
```

En la demostración:

```text
1.0.1 → D4
1.0.2 → D7
1.0.3 → D0
1.0.4 → D2
```

La pregunta que responde una dirección individual es:

> **¿Quién es este dispositivo?**

La dirección individual es especialmente importante para tareas como:

- commissioning;
- programación;
- descarga de parámetros;
- diagnóstico;
- servicios dirigidos específicamente a un dispositivo.

No es, sin embargo, la forma principal en la que se implementan las funciones normales de automatización entre dispositivos KNX.

---

# 6. Direcciones de grupo KNX

## 6.1 Idea fundamental

Una **Group Address (GA)** no identifica principalmente a un dispositivo físico. Identifica una **función lógica compartida** de la instalación.

Ejemplo:

```text
0/0/1 = Luz oficina - comando ON/OFF
```

La pregunta que responde una Group Address es:

> **¿Sobre qué función está hablando este telegrama?**

Esto es completamente distinto de una dirección individual.

```text
1.0.1   → quién es el dispositivo
0/0/1   → de qué función se está hablando
```

## 6.2 Analogía con publish/subscribe

La analogía con un sistema **publish/subscribe** es muy útil.

Una dirección de grupo se puede pensar como un canal o `topic` lógico:

```text
              0/0/1
        "Luz oficina ON/OFF"

Pulsador A ─────┐
                │
Pulsador B ─────┼──────► Actuador
                │
Panel ──────────┘
```

No existe necesariamente un broker central como en MQTT, pero la intuición funcional es similar:

- uno o más objetos pueden transmitir sobre la dirección;
- uno o más objetos pueden estar interesados en recibirla;
- los emisores no necesitan conocer la dirección individual de cada receptor.

## 6.3 Control específico de un dispositivo

Si se desea controlar una función de un único actuador, no es necesario enviar normalmente una orden directa a su Individual Address.

Se puede crear una dirección de grupo cuyo único **objeto receptor** sea el objeto que se desea controlar.

Ejemplo:

```text
0/0/1 = Luz A ON/OFF

D4 Switch                  [emisor]
     │
     └────── 0/0/1 ──────► D7 Channel 1 Switch [único receptor]
```

Entonces un telegrama dirigido a `0/0/1` solamente provoca una acción en ese objeto receptor.

La formulación correcta no es tanto “la dirección de grupo pertenece a un único dispositivo”, sino:

> **La dirección de grupo puede tener un único objeto receptor aunque tenga uno o más emisores.**

## 6.4 Uno a muchos y muchos a uno

Una GA puede implementar distintos patrones.

### Varios emisores, un receptor

```text
Pulsador entrada ──┐
                   ├──── 0/0/1 ────► Luz oficina
Pulsador escritorio┘
```

### Un emisor, muchos receptores

```text
                         ┌──► Luz A
"Apagar todo" ── 1/0/1 ─┼──► Luz B
                         └──► Luz C
```

### Varios emisores y varios receptores

También es posible, siempre que la semántica de la GA sea coherente.

---

# 7. Formato de las direcciones de grupo

Una Group Address es internamente un valor de **16 bits**.

ETS puede mostrarla en distintos estilos. El estilo de tres niveles suele representarse como:

```text
Main Group / Middle Group / Subgroup
```

Ejemplo:

```text
2/3/17
```

La jerarquía sirve para organizar el proyecto. No representa por sí misma una ruta física por el bus.

Puede adoptarse, por ejemplo, una convención como:

```text
Main Group:
0 = iluminación
1 = climatización
2 = persianas

Middle Group:
0 = planta baja
1 = primer piso

Subgroup:
1 = comando
2 = estado
3 = nivel
```

Entonces:

```text
0/1/1
```

podría representar:

```text
Iluminación / Primer piso / Comando
```

Pero esta organización es una decisión de ingeniería del proyecto.

La diferencia visual es importante:

```text
1.2.15 → Individual Address, con puntos
1/2/15 → Group Address, con barras
```

---

# 8. Objetos de comunicación o Group Objects

Los dispositivos KNX disponen de **Group Objects** —objetos de comunicación— que representan las funciones que pueden intercambiar información con el bus.

Un pulsador puede tener objetos como:

```text
Object 0 → Switch
Object 1 → Dimming
Object 2 → Blind movement
Object 3 → LED status
```

Un actuador puede tener:

```text
Object 0 → Channel 1 Switch
Object 1 → Channel 1 Status
Object 2 → Channel 1 Brightness
Object 3 → Channel 2 Switch
...
```

ETS enlaza esos objetos con Group Addresses.

Ejemplo:

```text
D4                                      D7

Object "Switch"                         Object "Channel 1 Switch"
      │                                          │
      └────────────── 0/0/1 ────────────────────┘
```

Lo que realmente se configura no es “D4 está conectado directamente a D7”, sino:

```text
Objeto de D4 ↔ Group Address ↔ Objeto de D7
```

Los objetos tienen además flags de comunicación —por ejemplo Communication, Read, Write, Transmit, Update— que determinan qué operaciones realizan o aceptan.

---

# 9. Datapoint Types — DPT

## 9.1 Por qué hacen falta

El telegrama transporta bits, pero esos bits necesitan una interpretación.

Un valor binario `1` podría significar:

```text
ON
TRUE
ENABLE
DOWN
CLOSE
ALARM
```

El **Datapoint Type (DPT)** define el formato y la semántica del dato.

Un ejemplo clásico es:

```text
DPT 1.001 — Switch
0 = Off
1 = On
```

Otros DPT permiten representar:

- regulación relativa;
- porcentajes;
- temperaturas;
- valores de dos bytes;
- estados enumerados;
- fechas y horas;
- etc.

## 9.2 Relación entre DPT y Group Address

ETS puede asociar el DPT a los Group Objects y también a la propia Group Address.

Por ejemplo:

```text
0/0/1
DPT 1.001
Nombre: Luz oficina - comando ON/OFF
```

Gracias al contexto del proyecto, ETS puede mostrar el dato como `On` o `Off` en lugar de presentar únicamente el valor binario.

## 9.3 El DPT no viaja necesariamente explícito en cada telegrama

Este punto es crítico para el gateway.

Un telegrama puede permitir extraer:

```text
Destination = 0/0/1
APCI        = GroupValueWrite
Raw value   = 1
```

pero no incluye necesariamente una descripción del tipo:

```text
DPT = 1.001
Nombre = Luz oficina
Destino DALI = Short Address 0
```

Ese contexto debe formar parte de la configuración del sistema.

En nuestro diseño, la STM32 tendrá que relacionar la Group Address con el tipo de dato y con la acción DALI correspondiente.

---

# 10. Telegramas KNX

Un **telegrama KNX** es la unidad de información transmitida por la red KNX.

Conceptualmente contiene información como:

```text
Control
Origen
Destino
Longitud
Información de transporte
Operación de aplicación
Datos
```

Para el caso estudiado, el significado funcional fue:

```text
Source      = 1.0.1
Destination = 0/0/1
Operation   = GroupValueWrite
Value       = 1
```

La lectura natural sería:

> **El dispositivo 1.0.1 publica el valor 1 sobre la función 0/0/1 mediante una escritura de grupo.**

---

# 11. Operaciones GroupValueWrite, GroupValueRead y GroupValueResponse

En la capa de aplicación aparecen servicios de grupo especialmente relevantes.

## 11.1 GroupValueWrite

Indica que un valor se escribe/publica sobre una Group Address.

Ejemplo:

```text
Destination = 0/0/1
GroupValueWrite
Value = 1
```

Interpretación:

```text
Actualizar la función 0/0/1 al valor 1.
```

## 11.2 GroupValueRead

Solicita el valor asociado a una función de grupo.

Conceptualmente:

```text
¿Cuál es el valor actual de 0/0/2?
```

## 11.3 GroupValueResponse

Es la respuesta a un `GroupValueRead`, emitida por un objeto configurado para responder.

Conceptualmente:

```text
0/0/2 actualmente vale 1.
```

La existencia de estas operaciones no implica un servidor central de estado. La respuesta proviene de los objetos configurados para responder a esa función.

---

# 12. TPCI y APCI

## 12.1 TPCI

**TPCI — Transport Protocol Control Information** contiene información asociada a la capa de transporte KNX.

Entre otras funciones, permite distinguir mecanismos de transporte y servicios asociados a conexión o secuenciación cuando corresponde.

Para las comunicaciones de grupo simples utilizadas en la demostración, esta capa queda mayormente oculta por la pila KNX.

## 12.2 APCI

**APCI — Application Protocol Control Information** identifica la operación de aplicación.

Por ejemplo:

```text
GroupValueWrite
GroupValueRead
GroupValueResponse
```

Por tanto, el valor por sí solo no basta. Es necesario conocer también qué operación se está realizando.

```text
APCI + Data
```

responde a:

```text
¿Qué operación se ejecuta y con qué valor?
```

---

# 13. Qué es cEMI

## 13.1 Definición

**cEMI — common External Message Interface** es una representación normalizada y **independiente del medio físico** para intercambiar mensajes KNX entre interfaces, pilas de comunicación y software.

Una buena forma de entenderlo es:

```text
KNX TP1 físico
     │
     │ señal eléctrica / telegrama del medio
     ▼
Interfaz KNX
     │
     │ representación normalizada
     ▼
    cEMI
     │
     ▼
software / KNXnet-IP / ETS
```

No debe confundirse con la señal eléctrica del bus TP1.

> **cEMI representa un mensaje KNX para intercambio entre componentes software/hardware; no es una captura literal de todos los fenómenos físicos de TP1.**

## 13.2 cEMI dentro de KNXnet/IP

En KNXnet/IP Tunneling, un mensaje KNX puede viajar encapsulado de forma conceptual como:

```text
┌──────────────────────────────────────────┐
│ UDP/IP                                   │
│                                          │
│  ┌────────────────────────────────────┐  │
│  │ KNXnet/IP                          │  │
│  │                                    │  │
│  │  ┌──────────────────────────────┐  │  │
│  │  │ cEMI                         │  │  │
│  │  │ telegrama KNX representado   │  │  │
│  │  └──────────────────────────────┘  │  │
│  └────────────────────────────────────┘  │
└──────────────────────────────────────────┘
```

La norma KNXnet/IP describe cEMI como una estructura genérica para mensajes KNX independientes del medio, utilizada para encapsular mensajes KNX dentro de paquetes IP.

---

# 14. Captura experimental realizada

ETS registró dos telegramas durante la prueba del pulsador virtual.

## 14.1 ON

```text
29 00 BC E0 10 01 00 01 01 00 81
```

## 14.2 OFF

```text
29 00 BC E0 10 01 00 01 01 00 80
```

La única diferencia entre ambos mensajes es el último byte:

```text
ON  → 81
OFF → 80
```

Esto permite ver claramente que:

- el emisor es el mismo;
- la Group Address es la misma;
- la operación es la misma;
- cambia únicamente el valor de la función.

---

# 15. Descomposición del cEMI observado

Tomemos:

```text
29 00 BC E0 10 01 00 01 01 00 81
```

Una lectura estructural simplificada es:

| Bytes | Campo |
|---|---|
| `29` | Message Code |
| `00` | Additional Information Length |
| `BC` | Control Field 1 |
| `E0` | Control Field 2 |
| `10 01` | Source Address |
| `00 01` | Destination Address |
| `01` | Data Length |
| `00 81` | APDU: TPCI + APCI + Data |

## 15.1 `0x29` — `L_Data.ind`

`0x29` corresponde a una primitiva **L_Data.ind**.

La idea de `indication` es que la capa de enlace está indicando hacia capas superiores la recepción de una trama de datos.

En una transmisión desde un host hacia el bus pueden aparecer otras primitivas, por ejemplo `L_Data.req`.

## 15.2 `0x00` — Additional Information Length

Indica que en este caso no existe un bloque adicional de información cEMI antes de los campos principales de la trama.

## 15.3 `0xBC` — Control Field 1

Contiene flags de enlace, por ejemplo información asociada a:

- tipo de trama;
- repetición;
- prioridad;
- otros controles de enlace.

Para el gateway no es necesario asignar una semántica de aplicación a este byte, pero el parser debe comprender la estructura si se decide procesar cEMI en la STM32.

## 15.4 `0xE0` — Control Field 2

Incluye, entre otros, información relativa a:

- tipo de dirección destino —individual o de grupo—;
- contador de saltos o `hop count`;
- formato extendido cuando corresponde.

En nuestro caso, el destino se interpreta como Group Address.

## 15.5 `10 01` — Source Address

```text
0x1001 → 1.0.1
```

Es el dispositivo D4 que originó el telegrama.

## 15.6 `00 01` — Destination Address

Como el campo de control indica destino de grupo:

```text
0x0001 → 0/0/1
```

Es la función KNX que se está actualizando.

## 15.7 `01` — Data Length

Indica la longitud de la unidad de datos de acuerdo con el formato cEMI utilizado.

## 15.8 `00 81` — TPCI + APCI + Data

La APDU empaqueta información de transporte, aplicación y los datos útiles.

Para este caso el resultado funcional es:

```text
APCI  = GroupValueWrite
Value = 1
```

Mientras que en:

```text
00 80
```

se obtiene:

```text
APCI  = GroupValueWrite
Value = 0
```

Un dato pequeño como un DPT de un bit puede viajar embebido en los bits bajos de la APDU en lugar de ocupar un byte independiente dedicado exclusivamente al payload.

---

# 16. KNXnet/IP Tunneling

KNXnet/IP permite transportar información KNX mediante una red IP.

En nuestro banco de pruebas:

```text
KNX Virtual
      │
      │ KNXnet/IP Tunneling
      │ UDP 127.0.0.1:3671
      ▼
Cliente KNX en la PC
```

El concepto de `tunneling` puede visualizarse como un túnel entre un cliente KNX/IP y una interfaz que da acceso al dominio KNX.

En una instalación física podría existir:

```text
PC con ETS
   │ Ethernet/IP
   ▼
Interfaz KNX/IP
   │ KNX TP1
   ▼
Dispositivos KNX
```

En nuestro prototipo:

```text
PC / cliente
   │ KNXnet/IP
   ▼
KNX Virtual
   │ bus TP simulado
   ▼
Dispositivos virtuales
```

---

# 17. Ausencia de un controlador central KNX

Una de las conclusiones conceptuales más importantes es que **KNX no exige un controlador central que mantenga el estado completo de la instalación**.

No debemos imaginar por defecto algo como:

```text
central_state = {
    light_1: ON,
    light_2: OFF,
    brightness_1: 70%
}
```

Los estados están distribuidos entre los objetos de los dispositivos que los producen o consumen.

Por eso puede existir:

```text
Pulsador → comando
Actuador → estado
Pantalla → visualización
Gateway → traducción
```

sin que ninguno sea “el cerebro central de KNX”.

---

# 18. Comando y estado son conceptos distintos

Supongamos:

```text
0/0/1 = Luz oficina - comando
0/0/2 = Luz oficina - estado
```

El comando puede ser:

```text
GroupValueWrite
Destination = 0/0/1
Value = 1
```

que significa:

```text
Quiero que la luz quede ON.
```

El estado puede ser:

```text
GroupValueWrite o GroupValueResponse
Destination = 0/0/2
Value = 1
```

que significa:

```text
La luz se encuentra ON.
```

No son la misma información.

## 18.1 Por qué el feedback puede ser útil

Si únicamente hay un pulsador y un actuador, publicar un estado quizá no aporte demasiado.

Pero cobra sentido cuando existen:

- LEDs en pulsadores;
- paneles táctiles;
- visualizadores;
- lógica distribuida;
- supervisión;
- varios puntos de control;
- cambios originados desde DALI;
- entradas físicas locales de nuestra propia placa.

Por ejemplo:

```text
Switch físico de la PCB
       ↓
     STM32
       ↓
      DALI
       ↓
Luminaria cambia
       ↓
STM32 informa el nuevo estado a KNX
       ↓
Pantalla actualiza su indicador
```

---

# 19. Las órdenes absolutas no necesitan conocer el estado previo

Para un comando absoluto:

```text
ON
OFF
Set brightness = 70%
```

el emisor no necesita conocer necesariamente el estado actual.

Por ejemplo:

```text
Pulsador KNX
    │
    │ GroupValueWrite 0/0/1 = 1
    ▼
Gateway
    ▼
DALI
```

El pulsador no necesita preguntar antes si la luminaria está encendida.

Está indicando el estado deseado.

## 19.1 Órdenes relativas

Una orden como:

```text
DIM UP
DIM DOWN
```

sí se ejecuta respecto del estado actual, pero el emisor no tiene por qué conocer ese estado: puede ordenar “subir” y dejar que el receptor aplique la modificación.

## 19.2 Toggle

Una operación lógica `toggle` presenta otro problema:

```text
si está OFF → ON
si está ON  → OFF
```

En ese caso alguien debe disponer de una representación suficientemente correcta del estado actual para decidir la acción siguiente.

Esto explica por qué el feedback puede ser importante en sistemas con múltiples puntos de control.

---

# 20. Relación entre KNX y DALI

KNX y DALI son **dominios diferentes**.

No se deben imaginar como dispositivos conectados directamente al mismo bus.

La arquitectura conceptual es:

```text
Red KNX  ←→  Gateway  ←→  Red DALI
```

En nuestro prototipo:

```text
KNX Virtual ←→ PC ←→ STM32 ←→ PHY DALI ←→ Red DALI real
```

## 20.1 Los actuadores DALI no necesitan ser dispositivos KNX

Una luminaria DALI puede tener, por ejemplo:

```text
DALI Short Address = 0
```

No necesita tener una Individual Address KNX.

Lo que hacemos es **representar sus funciones dentro de KNX mediante Group Addresses**.

Ejemplo:

```text
KNX 0/0/1 = Luz 1 ON/OFF
```

La STM32 puede mapear:

```text
KNX 0/0/1
     ↓
DALI Short Address 0
     ↓
función ON/OFF
```

## 20.2 Una luminaria puede tener varias Group Addresses

No debe adoptarse la regla:

```text
1 Group Address = 1 dispositivo DALI
```

La regla más correcta es:

```text
1 Group Address = 1 función KNX
```

Una misma luminaria puede tener:

```text
0/0/1 → comando ON/OFF
0/0/2 → estado ON/OFF
0/1/1 → regulación relativa
0/1/2 → nivel de brillo
0/2/1 → estado de fallo
```

Todas pueden terminar relacionadas con el mismo equipo DALI.

---

# 21. Mapeo KNX ↔ DALI

El corazón lógico del gateway es una tabla que relacione funciones KNX con entidades y funciones DALI.

Ejemplo conceptual:

| KNX GA | DPT / función | Target DALI | Acción |
|---|---|---|---|
| `0/0/1` | Switch | Short Address 0 | ON/OFF |
| `0/0/2` | Status | Short Address 0 | estado |
| `0/1/1` | Dimming | Short Address 0 | regulación |
| `0/1/2` | Brightness | Short Address 0 | nivel |
| `0/3/1` | Switch | Short Address 1 | ON/OFF |
| `1/0/1` | Switch | DALI Group 0 | ON/OFF grupo |

También puede mapearse una Group Address KNX a un **DALI Group**:

```text
KNX 1/0/1
    ↓
DALI Group 0
    ↓
Luminarias 0, 1 y 2
```

Esto permite representar funciones colectivas como “iluminación general”.

---

# 22. El mapeo debe estar en la STM32

Esta es una decisión arquitectónica fundamental del proyecto.

El programa de PC **no debe decidir** que:

```text
0/0/1 → DALI SA0
```

porque entonces gran parte de la inteligencia del gateway estaría fuera del sistema embebido.

El gateway real es nuestra placa, por lo que la STM32 debe ejecutar:

```text
telegrama KNX
      ↓
parseo KNX
      ↓
Group Address + APCI + dato
      ↓
consulta tabla de mapping
      ↓
función DALI correspondiente
      ↓
comando DALI
```

Esto preserva el valor técnico del firmware.

---

# 23. Por qué NO queremos enviar “KNX semántico” desde Python

Una alternativa sencilla sería que Python interpretara todo y enviara:

```text
KNX;1.0.1;0/0/1;WRITE;1
```

Eso sería fácil de depurar, pero significaría que Python ya habría realizado:

- parseo de cEMI;
- extracción de source;
- extracción de destination;
- interpretación del APCI;
- extracción del valor.

La STM32 recibiría un mensaje prácticamente resuelto.

Para una prueba rápida podría ser válido, pero para nuestro objetivo académico es preferible que la STM32 tenga más responsabilidad KNX.

---

# 24. Estrategia elegida: transportar cEMI hacia la STM32

La estrategia recomendada es que el programa de PC actúe como una **interfaz KNX virtual**.

El programa recibe KNXnet/IP y extrae el cEMI, pero no interpreta el significado funcional del telegrama para realizar el mapping.

```text
KNX Virtual
      ↓
KNXnet/IP
      ↓
Python
      ↓
extrae / transporta cEMI
      ↓ UART
STM32
```

La STM32 recibe algo como:

```text
29 00 BC E0 10 01 00 01 01 00 81
```

Y realiza:

```text
cEMI
 ↓
L_Data.ind
 ↓
Source = 1.0.1
 ↓
Destination = 0/0/1
 ↓
APCI = GroupValueWrite
 ↓
Value = 1
 ↓
Mapping KNX/DALI
 ↓
DALI
```

Esto conserva en el microcontrolador la parte lógica realmente interesante del gateway.

---

# 25. Qué estamos simulando respecto de un transceiver KNX

Es importante ser técnicamente precisos.

Una implementación física hipotética podría ser:

```text
KNX TP1
   ↓
Transceiver KNX / TP-UART
   ↓ UART / interfaz host
STM32
```

En nuestro prototipo se reemplaza esa parte por:

```text
KNX Virtual
   ↓
KNXnet/IP
   ↓
Programa PC
   ↓ UART
STM32
```

La PC abstrae el acceso al medio KNX y entrega mensajes KNX al microcontrolador.

Sin embargo:

> **No estamos simulando byte por byte el protocolo host de un TP-UART comercial ni los fenómenos eléctricos de TP1.**

La afirmación técnicamente adecuada es:

> **El programa de PC implementa una interfaz KNX virtual que abstrae el medio físico y la interfaz/transceiver KNX TP1, y entrega a la STM32 telegramas mediante una representación cEMI transportada sobre UART.**

Esto conserva una frontera lógica similar a la de un sistema real sin afirmar que el protocolo UART utilizado sea idéntico al de un circuito TP-UART específico.

---

# 26. El UART necesita framing propio

Aunque decidamos transportar cEMI “en bruto”, UART es un flujo de bytes y necesitamos saber dónde empieza y termina cada mensaje.

No conviene simplemente concatenar telegramas sin estructura.

Una posibilidad sencilla para el prototipo es:

```text
SOF | LENGTH | cEMI | CHECK
```

Por ejemplo:

```text
AA | 0B | 29 00 BC E0 10 01 00 01 01 00 81 | CRC
```

Otra alternativa es utilizar un mecanismo de framing como COBS o SLIP.

Este framing **no modifica el telegrama KNX**: solamente permite transportarlo de forma segura a través de un stream UART.

La capa sería:

```text
UART framing
    │
    └── payload = cEMI completo
```

La decisión final puede tomarse durante el desarrollo de firmware.

---

# 27. Sentido KNX → DALI

El flujo definitivo será aproximadamente:

```text
Dispositivo KNX Virtual
        ↓
GroupValueWrite / otro servicio
        ↓
KNX Virtual
        ↓
KNXnet/IP Tunneling
        ↓
Programa PC
        ↓
extrae cEMI
        ↓
UART
        ↓
STM32
        ↓
parser cEMI/KNX
        ↓
Group Address + APCI + Data
        ↓
Mapping KNX → DALI
        ↓
DALI PHY
        ↓
Red DALI
```

Ejemplo:

```text
KNX:
Source      = 1.0.1
Destination = 0/0/1
APCI        = GroupValueWrite
Value       = 1

STM32 mapping:
0/0/1 → DALI Short Address 0 → ON/OFF

Resultado:
DALI SA0 → encender
```

---

# 28. Sentido DALI → KNX

El gateway debe poder realizar también el camino inverso.

Ejemplo:

```text
DALI SA0 informa estado ON
       ↓
STM32
       ↓
Mapping DALI → KNX
       ↓
GA de estado = 0/0/2
       ↓
STM32 construye telegrama KNX/cEMI
       ↓
UART
       ↓
Python
       ↓
KNXnet/IP Tunneling
       ↓
KNX Virtual
```

La decisión de que:

```text
DALI SA0 status → KNX 0/0/2
```

pertenece a la **STM32**.

Python debe transportar el mensaje, no decidir su semántica.

### 28.1 Diferencia entre recepción y transmisión cEMI

Hay una distinción importante en los códigos de mensaje cEMI. En la captura del bus, ETS recibió:

```text
0x29 → L_Data.ind
```

porque se trataba de una **indicación de una trama recibida desde el dominio KNX**. Para introducir una nueva trama en el bus desde el lado host, la representación cEMI utilizada normalmente corresponde a una solicitud de transmisión:

```text
0x11 → L_Data.req
```

Por tanto, el camino bidireccional no consiste en copiar siempre un `L_Data.ind` en ambos sentidos. La STM32/parser debe distinguir la semántica de recepción y de transmisión, y el adaptador de PC debe encapsular correctamente el `L_Data.req` dentro del servicio KNXnet/IP Tunneling correspondiente. La gestión concreta de la dirección de origen del host/interfaz deberá validarse durante la implementación contra el comportamiento de KNX Virtual y la biblioteca utilizada.

---

# 29. Entradas locales de la placa

La PCB dispone además de entradas locales, por ejemplo:

```text
Switch
Potenciómetro
Entrada analógica
```

Estas entradas están conectadas a la STM32 y **no son dispositivos KNX físicos**.

```text
Switch ─────────┐
Potenciómetro ──┼──► STM32
Analógica ──────┘
```

Pueden provocar directamente acciones DALI:

```text
entrada local
     ↓
STM32
     ↓
DALI
```

Y, si la lógica lo requiere, la STM32 puede informar a KNX del nuevo estado:

```text
entrada local
     ↓
STM32
     ├────► DALI
     │
     └────► telegrama de estado KNX
```

Esto es especialmente útil para demostrar que un cambio puede originarse fuera de KNX pero reflejarse correctamente en la visualización KNX.

---

# 30. Interfaz gráfica de visualización

Se decidió incorporar una **UI de estado**, pero con una restricción importante:

> **La UI no generará comandos de control.**

Esto permite mantener el origen de las acciones de control dentro del ecosistema KNX Virtual o dentro de las entradas físicas de la propia placa.

La UI funcionará como un **consumidor/visualizador de estados**.

Por ejemplo:

```text
┌─────────────────────────────────────┐
│         SmartHome Bridge            │
│                                     │
│ Luz 1          ● ON                 │
│ Brillo          72 %                │
│ Estado DALI     OK                  │
│                                     │
│ Luz 2          ○ OFF                │
│ Brillo           0 %                │
│ Estado DALI     OK                  │
└─────────────────────────────────────┘
```

La UI puede mostrar:

- ON/OFF real;
- nivel de brillo;
- estados de drivers;
- fallos;
- disponibilidad del bus;
- otros estados que el gateway publique hacia KNX.

No debe implementar:

- mapping KNX ↔ DALI;
- comandos DALI;
- botones que generen las órdenes principales de la demo.

---

# 31. La UI está fuera de KNX Virtual

La interfaz gráfica será un programa propio en la PC, no una pantalla dibujada dentro de KNX Virtual.

Conceptualmente:

```text
┌────────────────────────────── PC ──────────────────────────────┐
│                                                               │
│  KNX Virtual                    Programa propio                │
│  ┌──────────────┐              ┌─────────────────────────┐    │
│  │ D4, D7, ...  │ KNXnet/IP    │ KNX interface / bridge  │    │
│  │ bus simulado │◄────────────►│ + UI de estados         │    │
│  └──────────────┘              └───────────┬─────────────┘    │
│                                            │                  │
└────────────────────────────────────────────┼──────────────────┘
                                             │ UART
                                             ▼
                                           STM32
```

La UI puede observar los telegramas relevantes recibidos por el cliente KNX del programa, pero permanece fuera de la simulación gráfica de KNX Virtual.

Esto debe explicarse con cuidado en la documentación: la UI **representa funcionalmente un consumidor de estados KNX**, pero no es necesariamente un dispositivo gráfico interno de KNX Virtual con su propia implementación de producto KNX.

---

# 32. Responsabilidades definitivas de cada bloque

## 32.1 KNX Virtual

Responsabilidades:

- simular dispositivos KNX;
- simular el bus KNX;
- generar telegramas a partir de pulsadores, dimmers y otros dispositivos virtuales;
- recibir telegramas que vuelven al dominio KNX;
- exponer la interfaz KNXnet/IP Tunneling.

No debe:

- conocer DALI;
- contener el mapping KNX ↔ DALI;
- sustituir la lógica de la STM32.

## 32.2 ETS

Responsabilidades:

- configurar la topología KNX;
- asignar Individual Addresses;
- crear Group Addresses;
- enlazar Group Objects;
- definir DPT;
- descargar la configuración;
- monitorizar y diagnosticar.

No es:

- parte obligatoria del camino de operación final;
- controlador central de la red;
- traductor KNX ↔ DALI.

## 32.3 Programa de PC / interfaz KNX virtual

Responsabilidades:

- conectarse a KNX Virtual mediante KNXnet/IP;
- recibir telegramas;
- extraer/construir cEMI cuando corresponda;
- transportar cEMI hacia/desde la STM32 por UART;
- implementar framing del enlace serial;
- alimentar la UI de estados.

No debe realizar:

- mapping KNX ↔ DALI;
- selección de Short Addresses DALI;
- lógica de control DALI;
- interpretación funcional específica del edificio que pertenezca al gateway.

## 32.4 STM32

Responsabilidades:

- recibir cEMI desde UART;
- parsear la representación KNX;
- extraer Source Address;
- extraer Destination Address;
- distinguir Individual/Group Address cuando corresponda;
- interpretar TPCI/APCI relevante;
- extraer datos;
- relacionar la Group Address con DPT/función configurada;
- ejecutar el mapping KNX ↔ DALI;
- generar comandos DALI;
- recibir e interpretar respuestas DALI;
- generar telegramas KNX de estado/respuesta;
- procesar entradas físicas locales;
- mantener la lógica principal del gateway.

## 32.5 PHY DALI

Responsabilidades:

- adaptación eléctrica entre la STM32 y el bus DALI;
- transmisión física DALI;
- recepción física DALI;
- aislamiento y condicionamiento según el diseño de la placa.

## 32.6 Dispositivos DALI

Responsabilidades:

- actuar sobre las cargas reales;
- responder a los comandos DALI;
- proporcionar información de estado cuando la funcionalidad DALI utilizada lo permita.

---

# 33. Frontera tecnológica del proyecto

Una forma especialmente clara de presentar la arquitectura es mediante lo que cada bloque **conoce** y lo que **no conoce**.

| Concepto | PC/Python | STM32 |
|---|:---:|:---:|
| UDP/IP | ✓ | ✗ |
| KNXnet/IP Tunneling | ✓ | ✗ |
| cEMI como transporte | ✓ | ✓ |
| Parseo lógico KNX | mínimo / transporte | ✓ |
| Group Address | puede observar | ✓ |
| DPT/configuración del gateway | ✗ | ✓ |
| Mapping KNX ↔ DALI | ✗ | ✓ |
| Dirección DALI | ✗ | ✓ |
| Comandos DALI | ✗ | ✓ |
| Entradas locales | ✗ | ✓ |

La intención es que la PC se mantenga lo más próxima posible a una **interfaz de transporte**, mientras que la STM32 implemente la inteligencia del gateway.

---

# 34. Arquitectura definitiva propuesta

```text
                      ECOSISTEMA KNX SIMULADO

            ┌──────────────────────────────┐
            │          KNX Virtual         │
            │                              │
            │  Pulsadores                  │
            │  Dimmers                     │
            │  otros dispositivos KNX      │
            │                              │
            │      BUS KNX simulado        │
            └──────────────┬───────────────┘
                           │
                    KNXnet/IP Tunneling
                    UDP / 127.0.0.1:3671
                           │
                           ▼
            ┌──────────────────────────────┐
            │       Programa en PC         │
            │                              │
            │  Cliente KNXnet/IP           │
            │  Extracción/construcción     │
            │  de cEMI                     │
            │  Framing UART                │
            │  UI de ESTADOS únicamente    │
            │                              │
            │  SIN mapping KNX ↔ DALI      │
            └──────────────┬───────────────┘
                           │
                    UART / cEMI framed
                           │
                           ▼
        ┌──────────────────────────────────────┐
        │          SMART HOME BRIDGE           │
        │                                      │
        │                STM32                 │
        │                                      │
        │      Parser cEMI / KNX               │
        │              │                       │
        │              ▼                       │
        │  Group Address + APCI + Data         │
        │              │                       │
        │              ▼                       │
        │   DPT / configuración funcional      │
        │              │                       │
        │              ▼                       │
        │       MAPPING KNX ↔ DALI             │
        │              │                       │
        │      ┌───────┴────────┐              │
        │      ▼                ▼              │
        │ Entradas locales   Control DALI      │
        │ switch/pot/ADC         │              │
        └────────────────────────┼──────────────┘
                                 │
                              DALI PHY
                                 │
                                 ▼
                           BUS DALI REAL
                          ┌───────┴────────┐
                          ▼                ▼
                     Driver DALI 0    Driver DALI 1
                          │                │
                       Luz A            Luz B
```

---

# 35. Flujos que debe demostrar el prototipo

La arquitectura permite validar distintos caminos.

## 35.1 KNX → DALI

```text
Pulsador KNX Virtual
        ↓
telegrama KNX
        ↓
KNXnet/IP
        ↓
PC
        ↓ cEMI/UART
STM32
        ↓ mapping
DALI
        ↓
luminaria
```

## 35.2 DALI → KNX

```text
respuesta/estado DALI
        ↓
STM32
        ↓ mapping
telegrama KNX/cEMI
        ↓ UART
PC
        ↓ KNXnet/IP
KNX Virtual
        ↓
consumidores de estado / UI
```

## 35.3 Entrada local → DALI

```text
switch/potenciómetro
        ↓
STM32
        ↓
DALI
```

## 35.4 Entrada local → DALI + actualización KNX

```text
entrada local
        ↓
STM32
      /     \
     ▼       ▼
   DALI     KNX status
              ↓
             UI
```

## 35.5 Visualización

```text
estado publicado hacia KNX
        ↓
programa PC
        ↓
UI actualiza indicador
```

La UI no origina la acción de control.

---

# 36. Topología KNX sugerida para explotar el gateway

Para evitar una demo demasiado trivial, conviene diseñar una pequeña topología funcional que explore distintas capacidades.

Un ejemplo:

```text
0/0/1 → Luz 1 comando ON/OFF
0/0/2 → Luz 1 estado ON/OFF
0/1/1 → Luz 1 regulación relativa
0/1/2 → Luz 1 nivel real
0/2/1 → Luz 1 fallo

0/3/1 → Luz 2 comando ON/OFF
0/3/2 → Luz 2 estado ON/OFF
0/4/1 → Luz 2 regulación
0/4/2 → Luz 2 nivel real

1/0/1 → Grupo iluminación general ON/OFF
1/0/2 → Estado agregado si se decide implementar
```

Esto permitiría probar:

- control individual;
- control grupal;
- ON/OFF;
- regulación;
- feedback;
- estados de fallo;
- cambios originados desde entradas locales;
- sincronización de visualización.

---

# 37. Ejemplo completo de un ciclo

Supongamos:

```text
KNX GA 0/0/1 = Luz A comando ON/OFF
KNX GA 0/0/2 = Luz A estado
DALI SA0      = Luz A
```

## 37.1 Comando

El usuario pulsa `ON` en D4.

KNX Virtual genera:

```text
Source      = 1.0.1
Destination = 0/0/1
APCI        = GroupValueWrite
Value       = 1
```

El programa de PC recibe el mensaje por KNXnet/IP, extrae su representación cEMI y la envía a la STM32.

La STM32 interpreta:

```text
0/0/1 + Write + 1
```

consulta su tabla:

```text
0/0/1 → DALI SA0 → función switching
```

y genera el comando DALI correspondiente.

## 37.2 Estado

Después de obtener el estado relevante del lado DALI, la STM32 determina:

```text
DALI SA0 = ON
```

consulta el mapping inverso:

```text
DALI SA0 status → KNX 0/0/2
```

construye el mensaje KNX/cEMI y lo envía por UART.

Python lo encapsula en KNXnet/IP y lo introduce en KNX Virtual.

La UI observa:

```text
0/0/2 = ON
```

y muestra:

```text
Luz A: ON
```

En ningún momento Python necesita saber que la luz es `DALI SA0`.

---

# 38. Qué NO debe afirmarse en la documentación

Para mantener precisión técnica, conviene evitar varias simplificaciones incorrectas.

### Incorrecto

> ETS controla la red KNX.

### Mejor

> ETS configura y pone en servicio la instalación; los dispositivos KNX pueden operar de forma distribuida sin ETS.

---

### Incorrecto

> Una Group Address identifica un dispositivo.

### Mejor

> Una Group Address identifica una función lógica compartida; uno o más Group Objects pueden asociarse a ella.

---

### Incorrecto

> cEMI es exactamente el telegrama eléctrico que circula por TP1.

### Mejor

> cEMI es una representación externa, independiente del medio, de mensajes KNX utilizada entre interfaces y pilas de comunicación.

---

### Incorrecto

> Nuestro Python simula exactamente un TP-UART.

### Mejor

> El programa de PC abstrae el acceso al medio/interfaz KNX y entrega cEMI por UART; no reproduce necesariamente el protocolo host de un transceiver TP-UART comercial.

---

### Incorrecto

> Python traduce KNX a DALI.

### Mejor

> Python transporta mensajes KNX entre KNXnet/IP y UART. El mapping y la traducción funcional KNX ↔ DALI pertenecen a la STM32.

---

### Incorrecto

> La pantalla es el controlador KNX central.

### Mejor

> La UI es un consumidor de estados utilizado para visualización y validación del feedback; no se requiere un controlador central KNX.

---

# 39. Síntesis conceptual final

Las ideas que deben quedar más firmes son las siguientes.

### KNX es distribuido

Los dispositivos intercambian telegramas sin depender necesariamente de un controlador central.

### ETS configura, no gobierna permanentemente

ETS crea y descarga la configuración, y permite diagnosticar y monitorizar.

### La Individual Address identifica al dispositivo

```text
1.0.1 → quién
```

### La Group Address identifica la función

```text
0/0/1 → qué función
```

### Los Group Objects vinculan dispositivos con funciones

```text
objeto emisor ↔ Group Address ↔ objeto receptor
```

### El DPT define la interpretación de los datos

```text
bits → significado
```

### APCI define la operación

```text
GroupValueWrite / Read / Response
```

### cEMI representa mensajes KNX de manera independiente del medio

Sirve como frontera conveniente entre KNXnet/IP y nuestra interfaz UART virtual.

### KNXnet/IP transporta KNX sobre IP

En nuestro banco:

```text
127.0.0.1:3671 / UDP / Tunneling
```

### Comando y estado no son lo mismo

```text
"quiero ON" ≠ "estoy ON"
```

### DALI no necesita convertirse en KNX

Las funciones de los equipos DALI se exponen al lado KNX mediante Group Addresses.

### El mapping vive en la STM32

La placa es el gateway real.

### Python es una interfaz de transporte

No debe contener la lógica KNX ↔ DALI.

### La UI es de solo lectura

Visualiza estados para demostrar la utilidad del feedback sin convertirse en origen de las acciones KNX.

---

# 40. Arquitectura resumida en una sola línea

```text
Dispositivo KNX Virtual
→ telegrama KNX
→ cEMI dentro de KNXnet/IP
→ interfaz Python
→ cEMI sobre UART
→ STM32 interpreta KNX
→ mapping KNX/DALI
→ PHY DALI
→ dispositivo DALI
→ respuesta/estado
→ STM32
→ telegrama KNX de estado
→ Python
→ KNX Virtual / UI de visualización
```

Esta arquitectura mantiene la simulación KNX suficientemente fiel para el alcance del proyecto, evita implementar el costoso y específico PHY KNX TP1, pero conserva en la STM32 la lógica que realmente caracteriza al **SmartHome Bridge**: comprender las funciones KNX, mapearlas al dominio DALI y realizar la traducción bidireccional.

---

# 41. Referencias técnicas útiles

- KNX Association — **ETS Explained: The KNX Engineering Tool Software**  
  https://support.knx.org/hc/en-us/articles/21037139544722-ETS-Explained-The-KNX-Engineering-Tool-Software

- KNX Association — **KNX Virtual: Interface / connect to ETS**  
  https://support.knx.org/hc/en-us/articles/23273579226770-Interface-connect-to-ETS

- KNX Association — **Group Object**  
  https://support.knx.org/hc/en-us/articles/360008521939-Group-Object

- KNX Association — **Group Addresses & Datapoint Types**  
  https://support.knx.org/hc/en-us/articles/115001366044-Group-Addresses-Datapoint-Types

- KNX Association — **Group Address panel**  
  https://support.knx.org/hc/en-us/articles/360021494460-Group-Address-panel

- KNX Association — **Group Address & Ranges**  
  https://support.knx.org/hc/en-us/articles/115001825304-Group-Address-Ranges

- ISO 22510 / KNXnet/IP — definición de cEMI como estructura de mensajes KNX independiente del medio utilizada para encapsulación sobre IP.

- Captura experimental del proyecto: `prueba.xml`, generada desde ETS Group Monitor durante las pruebas con KNX Virtual.

