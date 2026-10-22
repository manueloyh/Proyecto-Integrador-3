# Desarrollo de la interfaz KNX Virtual ↔ Python para SmartHome Bridge

## 1. Objetivo de este documento

Este documento recopila y organiza todo el trabajo realizado desde el momento en que se decidió comenzar la implementación en Python del lado KNX del proyecto **SmartHome Bridge**.

El objetivo de esta etapa no fue todavía implementar el gateway KNX↔DALI completo ni comenzar el firmware de la STM32, sino construir y validar, paso a paso, una **interfaz KNX virtual** capaz de:

1. conectarse a **KNX Virtual** mediante **KNXnet/IP Tunneling**;
2. recibir telegramas KNX reales generados por dispositivos del simulador;
3. acceder al mensaje cEMI crudo antes de que una librería lo interprete semánticamente;
4. reconstruir a partir de cEMI una representación del telegrama KNX TP;
5. encapsular ese telegrama dentro de un protocolo host propio pensado para una futura comunicación UART con la STM32;
6. verificar la integridad de ese protocolo host mediante CRC;
7. mantener en todo momento la separación de responsabilidades entre:
   - el simulador KNX;
   - el software Python;
   - la futura STM32;
   - la red DALI.

La filosofía general fue avanzar en capas, validando cada una antes de pasar a la siguiente.

---

# 2. Arquitectura general que se definió

La arquitectura acordada para el proyecto separa claramente el lado KNX simulado del gateway embebido real.

```text
                    ECOSISTEMA KNX SIMULADO

                ┌────────────────────┐
                │    KNX Virtual     │
                │                    │
                │ pulsadores         │
                │ dimmers            │
                │ actuadores         │
                │ futuros displays   │
                └─────────┬──────────┘
                          │
                    KNXnet/IP
                          │
                          ▼
                ┌────────────────────┐
                │       Python       │
                │                    │
                │ interfaz KNX       │
                │ virtual            │
                │                    │
                │ cEMI ↔ KNX TP      │
                │ KVT Host Protocol  │
                └─────────┬──────────┘
                          │
                         UART
                          │
                          ▼
                ┌────────────────────┐
                │       STM32        │
                │                    │
                │ parser KNX         │
                │ DPT                │
                │ mapping KNX↔DALI   │
                │ lógica gateway     │
                └─────────┬──────────┘
                          │
                       PHY DALI
                          │
                          ▼
                     Red DALI real
```

La decisión más importante es la siguiente:

> **Python no debe realizar el mapping KNX↔DALI.**

Python actúa como una interfaz/transceiver virtual del lado KNX. La interpretación funcional del telegrama y la traducción hacia DALI deben vivir en la STM32.

Esto mantiene a la STM32 como el verdadero cerebro del gateway.

---

# 3. Fundamento de diseño: por qué Python no debe enviar KNX “semántico”

Al principio se consideró una opción sencilla: que Python recibiera un telegrama KNX y enviara por UART algo como:

```text
KNX;1.0.1;0/0/1;WRITE;1
```

Eso hubiera sido cómodo, pero tiene un problema arquitectónico importante.

En ese esquema, Python ya habría hecho casi toda la interpretación de KNX:

- habría extraído la dirección de origen;
- habría extraído la Group Address;
- habría reconocido `GroupValueWrite`;
- habría separado el valor útil;
- habría eliminado toda la estructura original del telegrama.

La STM32 recibiría el mensaje prácticamente resuelto.

Eso reduce demasiado el peso técnico del firmware embebido y hace que Python sea más que una interfaz de acceso al medio.

Por eso se tomó una decisión distinta:

> **La STM32 debe recibir el telegrama KNX con una representación suficientemente cercana a la trama TP y debe ser ella quien lo interprete.**

Python puede hacer adaptación de medio y de formato, pero no debe decidir qué significa funcionalmente `0/0/1` ni qué comando DALI corresponde a esa dirección.

---

# 4. Analogía con un transceiver KNX digital real

La arquitectura se justificó comparándola con transceivers comerciales KNX, como un **TP-UART** o un **NCN5121**.

En una implementación física real, conceptualmente tendríamos:

```text
Bus KNX TP1
     │
     │ señal eléctrica
     ▼
Transceiver digital KNX
     │
     │ interfaz host UART/SPI
     ▼
Microcontrolador
```

El transceiver se ocupa del medio físico y de parte del procesamiento de bajo nivel. El microcontrolador recibe información digital sobre las tramas KNX y ejecuta la lógica de aplicación.

Nuestro prototipo reemplaza ese frente físico por software:

```text
KNX Virtual
     │
     │ KNXnet/IP
     ▼
Python
     │
     │ protocolo host por UART
     ▼
STM32
```

La analogía es funcional, no literal.

Python **no emula exactamente un NCN5121 ni un TP-UART concreto**. Es decir, no copiamos bit a bit el protocolo host propietario de un transceiver comercial. Lo que reproducimos es la misma separación de responsabilidades:

- un bloque externo resuelve el acceso al bus;
- el microcontrolador recibe una representación digital del telegrama;
- el microcontrolador interpreta KNX y ejecuta la aplicación.

---

# 5. Diferencia entre KNX TP, cEMI y KNXnet/IP

Antes de escribir código se aclaró una distinción fundamental.

## 5.1 Telegrama KNX TP

Es la estructura lógica que representa el telegrama que circula por una red KNX TP.

Simplificadamente:

```text
Control
Source Address
Destination Address
Routing / Length
APDU
Checksum
```

Ejemplo reconstruido durante las pruebas:

```text
BC 10 01 00 01 E1 00 81 33
```

---

## 5.2 cEMI

cEMI significa **common External Message Interface**.

Es una representación estándar utilizada entre interfaces, software y pilas KNX.

No debe confundirse con los bytes exactos transmitidos físicamente por el par trenzado TP1.

El cEMI capturado durante nuestra prueba de ON fue:

```text
29 00 BC E0 10 01 00 01 01 00 81
```

En esta representación aparecen metadatos que no forman parte directamente de la trama TP física, por ejemplo:

```text
29 = L_Data.ind
00 = Additional Information Length
```

---

## 5.3 KNXnet/IP

KNXnet/IP transporta información KNX mediante IP.

En nuestro caso concreto:

```text
KNX Virtual
    ↓
KNXnet/IP Tunneling
    ↓
127.0.0.1:3671
    ↓
Python / XKNX
```

Por tanto, la pila conceptual es:

```text
Telegrama KNX
     ↓
cEMI
     ↓
KNXnet/IP
     ↓
UDP/IP
```

---

# 6. Preparación del entorno Python

## 6.1 Instalación

Se instaló:

```text
Python 3.13.15
```

Se eligió trabajar con un entorno virtual para evitar mezclar dependencias del sistema con las del proyecto.

La carpeta de trabajo quedó en:

```text
C:\Users\herna\Documents\KNXBridge
```

Se creó el entorno:

```powershell
python -m venv .venv
```

PowerShell inicialmente bloqueó la activación de scripts por la política de ejecución.

El error fue:

```text
running scripts is disabled on this system
```

Se resolvió únicamente para la sesión actual con:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
```

Esto fue una decisión deliberada para no modificar permanentemente la política del sistema.

Luego se activó:

```powershell
.venv\Scripts\Activate.ps1
```

El prompt pasó a mostrar:

```text
(.venv)
```

---

# 7. Librería XKNX

Se instaló:

```text
xknx 3.20.0
```

XKNX se utiliza únicamente para resolver la parte KNXnet/IP que no tiene sentido reimplementar desde cero en esta etapa:

- conexión de tunneling;
- manejo de sockets;
- secuencias KNXnet/IP;
- keep-alive;
- tratamiento de paquetes de red;
- conversión interna hacia objetos KNX.

No se pretende usar XKNX para el mapping KNX↔DALI.

---

# 8. Primera prueba: KNX Virtual → Python

## 8.1 Objetivo

La primera prueba fue deliberadamente mínima.

Queríamos comprobar únicamente:

```text
D4 en KNX Virtual
      ↓
telegrama KNX
      ↓
KNXnet/IP Tunneling
      ↓
Python
```

Sin UART, sin STM32, sin DALI.

---

## 8.2 Primer script

Se creó:

```text
knx_test.py
```

La idea era conectar explícitamente a:

```text
127.0.0.1:3671
```

con:

```python
connection_config = ConnectionConfig(
    connection_type=ConnectionType.TUNNELING,
    gateway_ip="127.0.0.1",
    gateway_port=3671,
)
```

Luego se registró un callback para telegramas recibidos.

---

# 9. Primer problema encontrado: daemon_mode

La primera versión del código usó:

```python
daemon_mode=True
```

Eso produjo en Windows:

```text
Windows does not support signals
Press Ctrl+C to stop
```

seguido de excepciones `CancelledError` al interrumpir el programa.

El problema conceptual fue que `daemon_mode=True` hace que `xknx.start()` mantenga el proceso esperando una señal de interrupción en vez de devolver el control al programa de la forma que necesitábamos.

Se corrigió eliminando `daemon_mode=True`.

La secuencia correcta quedó:

```python
await xknx.start()

try:
    await asyncio.Event().wait()
finally:
    await xknx.stop()
```

Esta corrección fue importante porque dejó claro que el bucle de vida de XKNX debía controlarlo nuestro programa.

---

# 10. Resultado de la primera prueba

Al pulsar `1` y `0` en D4 se obtuvo:

```text
Origen:   1.0.1
Destino:  0/0/1
Payload:  GroupValueWrite(1)
```

seguido de:

```text
Origen:   1.0.1
Destino:  0/0/1
Payload:  GroupValueWrite(0)
```

Esto validó:

```text
KNX Virtual
    ↓
KNXnet/IP
    ↓
XKNX
    ↓
Python
```

Pero todavía XKNX ya había interpretado el mensaje.

Es decir, estábamos viendo el resultado semántico, no el cEMI crudo.

---

# 11. Segunda etapa: interceptar cEMI crudo

## 11.1 Motivación

Para que Python se comporte como una interfaz/transceiver virtual, necesitábamos bajar un nivel.

La salida de alto nivel:

```text
1.0.1 → 0/0/1 → GroupValueWrite(1)
```

es demasiado procesada.

Queríamos acceder a:

```text
29 00 BC E0 10 01 00 01 01 00 81
```

antes de que XKNX la interpretara.

---

## 11.2 Intercepción de CEMIHandler

En XKNX 3.20.0 se identificó el método:

```python
CEMIHandler.handle_raw_cemi(raw_cemi)
```

Ese método recibe el cEMI como `bytes` antes de convertirlo a estructuras internas.

Se decidió interceptarlo temporalmente con monkey patching durante las pruebas.

La lógica fue:

```python
_original_handle_raw_cemi = CEMIHandler.handle_raw_cemi
```

Luego:

```python
def handle_raw_cemi_debug(self, raw_cemi: bytes):
    print(" ".join(f"{byte:02X}" for byte in raw_cemi))
    _original_handle_raw_cemi(self, raw_cemi)
```

Y finalmente:

```python
CEMIHandler.handle_raw_cemi = handle_raw_cemi_debug
```

El método original sigue ejecutándose, por lo que XKNX continúa funcionando normalmente.

---

# 12. Resultado de la captura cEMI

Para ON:

```text
29 00 BC E0 10 01 00 01 01 00 81
```

Para OFF:

```text
29 00 BC E0 10 01 00 01 01 00 80
```

Esto coincidió exactamente con los telegramas capturados previamente mediante ETS.

Por lo tanto quedaron validadas dos cosas:

1. XKNX estaba recibiendo el mismo cEMI que ETS;
2. nuestro software podía interceptarlo antes de la interpretación semántica.

---

# 13. Conversión cEMI → telegrama KNX TP

## 13.1 Motivación

Se decidió no enviar cEMI a la STM32.

La razón es que cEMI es una interfaz software normalizada, no la representación más natural para simular la salida de un frente físico KNX.

Se prefirió que Python hiciera una conversión estructural hacia una representación del telegrama TP.

La división de responsabilidades quedó:

```text
Python:
KNXnet/IP → cEMI → KNX TP → UART

STM32:
UART → parser KNX → DPT → mapping → DALI
```

---

## 13.2 Ejemplo de transformación

cEMI ON:

```text
29 00 BC E0 10 01 00 01 01 00 81
```

Telegrama TP reconstruido:

```text
BC 10 01 00 01 E1 00 81 33
```

La transformación conceptual fue:

```text
cEMI:
29 00 | BC E0 | 10 01 | 00 01 | 01 | 00 81

TP:
BC | 10 01 | 00 01 | E1 | 00 81 | 33
```

---

## 13.3 Eliminación de metadatos cEMI

Los bytes:

```text
29 00
```

no forman parte de la representación TP que queremos entregar al micro.

`29` representa `L_Data.ind` en cEMI.

`00` indica que no hay Additional Information.

---

## 13.4 Combinación de Control Field 2 y Length

En cEMI teníamos:

```text
E0
```

como Control Field 2, y:

```text
01
```

como longitud.

En la representación TP estándar se combinaron:

```text
E0 + 01 → E1
```

mediante:

```python
routing_length = (ctrl2 & 0xF0) | (data_length & 0x0F)
```

---

## 13.5 Check byte KNX

Se calculó:

```python
checksum = 0xFF

for byte in tp_without_checksum:
    checksum ^= byte
```

Para ON:

```text
BC 10 01 00 01 E1 00 81
```

se obtuvo:

```text
33
```

Por tanto:

```text
BC 10 01 00 01 E1 00 81 33
```

Para OFF:

```text
BC 10 01 00 01 E1 00 80 32
```

---

# 14. Resultado de la conversión cEMI → TP

El script mostró:

```text
========== cEMI RAW ==========
29 00 BC E0 10 01 00 01 01 00 81

======= KNX TP TELEGRAM ======
BC 10 01 00 01 E1 00 81 33
```

Y para OFF:

```text
========== cEMI RAW ==========
29 00 BC E0 10 01 00 01 01 00 80

======= KNX TP TELEGRAM ======
BC 10 01 00 01 E1 00 80 32
```

Esto confirmó que Python ya estaba realizando una función propia del transceiver virtual, no simplemente usando XKNX como monitor.

---

# 15. Necesidad de un protocolo host Python ↔ STM32

Una vez reconstruido el telegrama TP surgió la siguiente pregunta:

> ¿Cómo enviarlo por UART a la STM32?

No es conveniente mandar únicamente:

```text
BC 10 01 00 01 E1 00 81 33
```

sin encapsulación.

La STM32 necesita saber:

- dónde comienza un mensaje;
- qué tipo de mensaje es;
- cuánto mide;
- a qué secuencia pertenece;
- si llegó correctamente.

Por eso se diseñó un protocolo host propio.

---

# 16. KVT Host Protocol v1

Nombre provisional:

```text
KVT Host Protocol v1
```

KVT = **KNX Virtual Transceiver**.

La estructura definida es:

```text
┌──────┬──────┬─────────┬──────┬─────┬────────┬──────────────┬─────────┐
│SYNC1 │SYNC2 │ VERSION │ TYPE │ SEQ │ LENGTH │   PAYLOAD    │  CRC16  │
└──────┴──────┴─────────┴──────┴─────┴────────┴──────────────┴─────────┘
```

Con:

```text
SYNC1   = 0xA5
SYNC2   = 0x5A
VERSION = 0x01
```

---

# 17. Justificación de cada campo

## 17.1 SYNC1 / SYNC2

```text
A5 5A
```

Permiten resincronizar el receptor si comienza a leer a mitad de una transmisión o si hubo pérdida de bytes.

La STM32 podrá implementar una máquina de estados que busque:

```text
A5 → 5A → header
```

---

## 17.2 VERSION

```text
0x01
```

Permite evolucionar el protocolo sin romper compatibilidad.

---

## 17.3 TYPE

Tipos reservados:

```text
0x01 = KNX_RX_IND
0x02 = KNX_TX_REQ
0x03 = KNX_TX_CON
0x04 = ERROR
0x05 = STATUS
```

La nomenclatura está inspirada en la filosofía de servicios de interfaces KNX digitales:

- RX indication;
- TX request;
- TX confirmation.

No se pretende copiar un transceiver comercial concreto.

---

## 17.4 SEQ

Un byte de secuencia:

```text
00 → 01 → 02 → ... → FF → 00
```

Sirve para correlacionar solicitudes y confirmaciones.

Especialmente:

```text
KNX_TX_REQ(seq=N)
      ↕
KNX_TX_CON(seq=N)
```

---

## 17.5 LENGTH

Se definió como:

```text
uint16_t little-endian
```

Ejemplo para un payload de 9 bytes:

```text
09 00
```

El uso de dos bytes simplifica la implementación y deja margen para crecimiento.

---

## 17.6 PAYLOAD

Para `KNX_RX_IND` y `KNX_TX_REQ` el payload es el telegrama KNX TP completo, incluido su check byte KNX.

Ejemplo:

```text
BC 10 01 00 01 E1 00 81 33
```

---

## 17.7 CRC16

Se eligió:

```text
CRC-16/CCITT-FALSE
```

Parámetros:

```text
Polynomial = 0x1021
Init       = 0xFFFF
RefIn      = false
RefOut     = false
XorOut     = 0x0000
```

El CRC cubre:

```text
VERSION | TYPE | SEQ | LENGTH | PAYLOAD
```

No incluye los bytes de sincronización.

---

# 18. Dos niveles de integridad diferentes

Una decisión deliberada fue conservar tanto:

1. el check byte KNX dentro del payload;
2. el CRC16 del protocolo host.

La estructura conceptual queda:

```text
KVT Host Frame
│
├── Header
│
├── KNX TP payload
│      └── KNX checksum
│
└── Host CRC16
```

Cada uno protege una capa diferente.

### Check byte KNX

Valida la coherencia de la trama KNX.

### CRC16 host

Valida la comunicación Python ↔ STM32.

---

# 19. Implementación del protocolo host

Se creó:

```text
host_protocol_test.py
```

con funciones conceptualmente separadas:

```python
build_host_frame(...)
parse_host_frame(...)
```

Luego se extrajo el código reutilizable a:

```text
host_protocol.py
```

---

# 20. `build_host_frame()`

Su responsabilidad es:

```text
TYPE + SEQ + PAYLOAD
        ↓
KVT Host Frame completo
```

Pasos:

1. valida que `TYPE` y `SEQ` entren en un byte;
2. calcula `payload_length`;
3. construye el cuerpo;
4. agrega LENGTH little-endian;
5. calcula CRC16;
6. agrega `A5 5A` al inicio;
7. agrega CRC little-endian al final.

Ejemplo:

```python
host_frame = build_host_frame(
    message_type=TYPE_KNX_RX_IND,
    sequence=0x2A,
    payload=knx_tp,
)
```

---

# 21. `parse_host_frame()`

Su responsabilidad es la inversa:

```text
KVT Host Frame
      ↓
validación
      ↓
HostFrame(version, type, sequence, payload)
```

Valida:

- tamaño mínimo;
- SYNC;
- versión;
- longitud esperada;
- CRC16.

Solo después entrega el payload.

Esta función representa conceptualmente la lógica que después implementará la STM32 en C.

---

# 22. Test 1 del protocolo host

Telegrama TP usado:

```text
BC 10 01 00 01 E1 00 81 33
```

Se encapsuló como:

```text
A5 5A 01 01 2A 09 00 BC 10 01 00 01 E1 00 81 33 AE 93
```

Luego se parseó nuevamente.

Resultado:

```text
Original: BC 10 01 00 01 E1 00 81 33
Recibido: BC 10 01 00 01 E1 00 81 33

TEST OK: payload recuperado sin cambios.
```

Esto validó el ida y vuelta:

```text
KNX TP
  ↓
build_host_frame()
  ↓
KVT
  ↓
parse_host_frame()
  ↓
KNX TP idéntico
```

---

# 23. Test 2: corrupción deliberada

Se alteró intencionalmente un bit del payload:

```python
corrupted[12] ^= 0x01
```

El frame original contenía:

```text
... E1 ...
```

Y el corrupto:

```text
... E0 ...
```

El CRC recibido seguía siendo:

```text
0x93AE
```

pero el CRC recalculado resultó:

```text
0xE51A
```

La salida fue:

```text
CRC incorrecto: recibido 0x93AE, calculado 0xE51A

TEST OK: CRC detecto la corrupcion.
```

Esto confirmó que un frame alterado no llegaría a la capa KNX de la STM32.

---

# 24. Integración completa en tiempo real

Una vez validados los bloques por separado, se creó:

```text
knx_bridge_rx_test.py
```

Su objetivo fue conectar todo el camino real:

```text
KNX Virtual
     ↓
cEMI
     ↓
cEMI → TP
     ↓
TP → KVT Host Frame
     ↓
parse KVT
     ↓
payload TP recuperado
```

Todavía no existe UART físico. `parse_host_frame()` actúa como una STM32 virtual mínima.

---

# 25. Flujo interno de `knx_bridge_rx_test.py`

Cuando llega un cEMI:

```python
handle_raw_cemi_bridge(self, raw_cemi)
```

se ejecuta:

### Etapa 1

```text
cEMI recibido
```

### Etapa 2

```python
tp_frame = cemi_to_tp(raw_cemi)
```

### Etapa 3

```python
host_frame = build_host_frame(...)
```

### Etapa 4

```python
parsed = parse_host_frame(host_frame)
```

### Etapa 5

se verifica:

```python
parsed.payload == tp_frame
```

Si no coincide, se genera error.

---

# 26. Gestión del número de secuencia

Se implementó:

```python
sequence = 0
```

con:

```python
def next_sequence() -> int:
    global sequence
    current = sequence
    sequence = (sequence + 1) & 0xFF
    return current
```

Esto genera:

```text
00
01
02
...
FF
00
```

---

# 27. Resultado de la integración completa

Para ON:

```text
1. cEMI recibido
29 00 BC E0 10 01 00 01 01 00 81

2. Telegrama KNX TP
BC 10 01 00 01 E1 00 81 33

3. KVT Host Frame
A5 5A 01 01 00 09 00 BC 10 01 00 01 E1 00 81 33 4C E0

4. Simulacion receptor STM32
TYPE:    0x01
SEQ:     0x00
LENGTH:  9
PAYLOAD: BC 10 01 00 01 E1 00 81 33

HOST FRAME: OK
```

Para OFF:

```text
1. cEMI recibido
29 00 BC E0 10 01 00 01 01 00 80

2. Telegrama KNX TP
BC 10 01 00 01 E1 00 80 32

3. KVT Host Frame
A5 5A 01 01 01 09 00 BC 10 01 00 01 E1 00 80 32 29 C0

4. Simulacion receptor STM32
TYPE:    0x01
SEQ:     0x01
LENGTH:  9
PAYLOAD: BC 10 01 00 01 E1 00 80 32

HOST FRAME: OK
```

Esto validó la cadena completa del lado PC.

---

# 28. Qué hace XKNX y qué hace nuestro código

Es importante separar responsabilidades.

## XKNX

Resuelve:

```text
KNXnet/IP
↓
cEMI reception
```

Además puede interpretar el telegrama, pero esa interpretación solo se usa como referencia durante el desarrollo.

Por ejemplo:

```text
Origen: 1.0.1
Destino: 0/0/1
Payload: GroupValueWrite(1)
```

---

## Nuestro código

Hace:

```text
cEMI raw
   ↓
cEMI → KNX TP
   ↓
KVT Host Protocol
```

No utiliza:

- nombres de Group Addresses;
- DPT de aplicación;
- direcciones DALI;
- lógica de iluminación.

Por lo tanto la abstracción de transceiver virtual se mantiene limpia.

---

# 29. Frontera deliberada con el firmware STM32

En un momento se propuso comenzar a escribir un parser KNX que recibiera:

```text
BC 10 01 00 01 E1 00 81 33
```

y obtuviera:

```text
Source      = 1.0.1
Destination = 0/0/1
APCI        = GroupValueWrite
Value       = 1
```

Se decidió detenerse ahí porque esa lógica pertenece claramente al firmware de la STM32.

La frontera quedó:

```text
PC / PYTHON
────────────────────────────
KNXnet/IP
cEMI
cEMI ↔ KNX TP
KVT Host Protocol
UART
============================
STM32
────────────────────────────
KVT Host Parser
KNX TP Parser
APCI
DPT
Mapping KNX↔DALI
DALI
```

Esta separación se considera una decisión de arquitectura importante y se mantiene para las próximas etapas.

---

# 30. Qué falta del lado Python

Todavía no está terminada toda la interfaz virtual.

Falta implementar el camino inverso:

```text
STM32
  ↓
KNX_TX_REQ
  ↓
KVT Host Protocol
  ↓
Python
  ↓
telegrama TP
  ↓
TP → cEMI
  ↓
KNXnet/IP
  ↓
KNX Virtual
```

Y luego:

```text
KNX Virtual
  ↓
confirmación
  ↓
Python
  ↓
KNX_TX_CON
  ↓
STM32
```

Este flujo permitirá que la STM32 publique información en KNX.

---

# 31. Qué hará KNX Virtual con un telegrama generado por la STM32

KNX Virtual no sabe nada de DALI.

Si Python recibe un telegrama desde la STM32 y lo inyecta correctamente mediante KNXnet/IP, KNX Virtual lo verá simplemente como tráfico KNX entrando por su interfaz.

Ejemplo conceptual:

```text
STM32
  │
  │ estado DALI
  ▼
telegrama KNX
  │
  ▼
Python
  │
  ▼
KNXnet/IP
  │
  ▼
KNX Virtual
  │
  ▼
Group Address 0/0/2
```

Si algún dispositivo KNX virtual tiene un objeto vinculado a `0/0/2`, reaccionará.

Si ninguno está interesado en esa dirección, el telegrama existirá en el bus pero no producirá una acción visible.

---

# 32. Consecuencia: necesitamos definir la topología KNX de demostración

Esto llevó a una conclusión importante.

Antes de completar el camino STM32 → KNX conviene definir una topología KNX propia para demostrar todas las capacidades del gateway.

Ejemplo inicial:

```text
0/0/1 = Luz 1 - Command ON/OFF
0/0/2 = Luz 1 - Status ON/OFF

0/1/1 = Luz 1 - Dimming Command
0/1/2 = Luz 1 - Actual Level
```

Y roles:

```text
D4
 └── transmite 0/0/1

SmartHome Bridge
 ├── recibe 0/0/1
 └── transmite 0/0/2

Panel / display KNX
 └── recibe 0/0/2
```

Esto permite visualizar claramente la bidireccionalidad.

---

# 33. UI de estados

Se definió que la futura UI externa a KNX Virtual será **solo display**.

No generará comandos KNX.

Esto se decidió para mantener las acciones de control dentro del ecosistema KNX simulado.

La UI podrá mostrar:

- estado ON/OFF;
- nivel de dimming;
- errores;
- estado de drivers DALI;
- respuestas del gateway.

Pero no debería convertirse en una fuente de `GroupValueWrite` de control.

Esto ayuda a preservar una demostración conceptualmente limpia:

```text
Comandos:
KNX Virtual → Gateway

Estados:
Gateway → KNX Virtual / UI
```

---

# 34. Razón para agregar un dispositivo KNX consumidor de estado

Aunque la UI externa pueda mostrar estados, es conveniente que también exista dentro de KNX Virtual un dispositivo interesado en los mensajes de respuesta.

De esta forma se demuestra que:

```text
DALI
  ↓
STM32
  ↓
KNX status telegram
  ↓
KNX Virtual
  ↓
dispositivo KNX consumidor
```

Por ejemplo, un panel o indicador virtual.

Esto hace visible el sentido DALI→KNX dentro del propio ecosistema KNX.

---

# 35. Concepto de comandos y estados

Se distinguió entre:

```text
Command Group Address
```

y:

```text
Status Group Address
```

Ejemplo:

```text
0/0/1 = orden ON/OFF
0/0/2 = estado real ON/OFF
```

El comando expresa una intención.

El estado expresa una condición observada o confirmada.

Esto será especialmente importante si:

- existen controles locales en la STM32;
- el estado DALI cambia sin un comando KNX previo;
- se desea mostrar feedback real;
- se desea soportar lógica de toggle correctamente sincronizada.

---

# 36. Por qué la STM32 debe tener su propia identidad KNX lógica

Cuando D4 transmite, el origen es:

```text
1.0.1
```

Pero cuando la STM32 publique un estado en KNX, no debe fingir que ese telegrama proviene de D4.

Por eso se planteó reservar una dirección individual lógica para el gateway, por ejemplo:

```text
1.0.10 = SmartHome Bridge
```

Un telegrama de estado podría ser:

```text
Source      = 1.0.10
Destination = 0/0/2
APCI        = GroupValueWrite
Value       = 1
```

Este punto todavía debe probarse experimentalmente con KNX Virtual y KNXnet/IP Tunneling, porque la interfaz tunneling también maneja una dirección asociada al cliente.

No debe asumirse sin prueba cómo quedará exactamente la dirección de origen final.

---

# 37. Estado actual del desarrollo

A esta altura se ha validado:

```text
[✓] Python instalado y entorno virtual configurado

[✓] XKNX 3.20.0 instalado

[✓] conexión KNX Virtual ↔ Python

[✓] recepción de telegramas de D4

[✓] acceso a cEMI raw

[✓] coincidencia con capturas ETS

[✓] conversión cEMI → KNX TP

[✓] cálculo de check byte KNX

[✓] diseño KVT Host Protocol v1

[✓] build_host_frame()

[✓] parse_host_frame()

[✓] CRC16/CCITT-FALSE

[✓] detección de corrupción

[✓] integración en tiempo real:
    KNX Virtual → cEMI → TP → KVT

[✓] secuencia SEQ incremental

[ ] UART físico

[ ] STM32 real

[ ] parser KVT en C

[ ] parser KNX TP en STM32

[ ] mapping KNX↔DALI

[ ] protocolo DALI real

[ ] TP → cEMI

[ ] KNX_TX_REQ

[ ] KNX_TX_CON

[ ] transmisión STM32 → KNX Virtual

[ ] topología KNX definitiva

[ ] UI de estados
```

---

# 38. Archivos creados durante el desarrollo

La estructura conceptual actual es:

```text
KNXBridge/
│
├── .venv/
│
├── knx_test.py
│   └── primera prueba KNX Virtual → XKNX
│
├── knx_cemi_test.py
│   └── intercepta cEMI raw y prueba cEMI → TP
│
├── host_protocol_test.py
│   └── tests aislados de KVT Host Protocol
│
├── host_protocol.py
│   └── implementación reutilizable del protocolo host
│
└── knx_bridge_rx_test.py
    └── integración real KNX Virtual → cEMI → TP → KVT
```

En una siguiente limpieza convendrá modularizar aún más.

---

# 39. Posible estructura futura del software Python

Una estructura más ordenada podría ser:

```text
KNXBridge/
│
├── knx_interface/
│   ├── knx_virtual.py
│   ├── cemi.py
│   └── tp_frame.py
│
├── transport/
│   ├── host_protocol.py
│   └── serial_link.py
│
├── ui/
│   └── status_display.py
│
├── tests/
│   ├── test_host_protocol.py
│   ├── test_cemi_tp.py
│   └── test_knx_virtual_rx.py
│
└── main.py
```

Esta separación reflejaría mejor las capas del sistema.

---

# 40. Principios de diseño que se fijaron

## 40.1 Python no conoce DALI

Python no debe saber:

```text
0/0/1 → DALI SA0
```

Eso pertenece a la STM32.

---

## 40.2 La STM32 no conoce KNXnet/IP

La STM32 no necesita:

- UDP;
- sockets;
- tunneling;
- cEMI;
- localhost.

Recibe telegramas KNX TP mediante el protocolo host.

---

## 40.3 El protocolo host no interpreta KNX

KVT solo transporta bytes.

No debe convertir:

```text
0/0/1
```

en:

```text
"Luz oficina"
```

---

## 40.4 El firmware STM32 será responsable de KNX semántico

La futura STM32 deberá implementar:

```text
KVT frame
   ↓
KNX TP parser
   ↓
Group Address / APCI / Data
   ↓
DPT configurado
   ↓
Mapping KNX↔DALI
   ↓
DALI
```

---

## 40.5 La UI no será controlador

La UI será observadora de estado.

No generará comandos de control para no sacar las acciones fuera del ecosistema KNX.

---

# 41. Decisiones técnicas pendientes

Todavía deben resolverse:

1. formato exacto de `KNX_TX_CON`;
2. códigos de error;
3. política frente a timeout;
4. si `STATUS` transportará estado de la interfaz;
5. estrategia para reconexión KNXnet/IP;
6. comportamiento si KNX Virtual no está disponible;
7. dirección individual lógica del SmartHome Bridge;
8. construcción TP → cEMI;
9. tratamiento de tramas KNX extendidas;
10. soporte de Additional Information cEMI;
11. límites reales de tamaño del payload;
12. framing UART físico cuando exista la STM32;
13. velocidad UART;
14. buffers circulares / DMA en firmware;
15. política de retransmisión host si fuera necesaria.

Para la versión inicial no es necesario resolver todos estos puntos antes de probar hardware.

---

# 42. Hilo de razonamiento completo

La evolución de la arquitectura puede resumirse así.

## Primera idea

```text
KNX Virtual → Python → mensaje semántico → STM32
```

Ventaja:

- fácil.

Problema:

- Python interpreta demasiado KNX;
- la STM32 pierde peso funcional.

---

## Segunda idea

```text
KNX Virtual → Python → cEMI → STM32
```

Ventaja:

- más bajo nivel.

Problema:

- cEMI es una interfaz software, no la representación que mejor aproxima el telegrama TP.

---

## Arquitectura adoptada

```text
KNX Virtual
   ↓
KNXnet/IP
   ↓
Python
   ↓
cEMI
   ↓
reconstrucción TP
   ↓
KVT Host Protocol
   ↓
UART
   ↓
STM32
```

Esta arquitectura permite:

- justificar Python como transceiver/interfaz virtual;
- mantener la interpretación KNX en el microcontrolador;
- conservar una separación de capas clara;
- desarrollar y probar el lado PC sin tener todavía la STM32;
- reemplazar posteriormente el receptor virtual por hardware real sin cambiar el diseño conceptual.

---

# 43. Próximo paso recomendado

Antes de seguir programando el camino de transmisión, conviene definir la **topología KNX definitiva de demostración**.

La razón es que cuando la STM32 publique un telegrama de estado hacia KNX Virtual necesitamos que exista un dispositivo KNX que lo consuma.

Una topología mínima recomendada sería:

```text
D4 / Pulsador
 └── TX 0/0/1 = Luz 1 Command

SmartHome Bridge
 ├── RX 0/0/1 = Luz 1 Command
 └── TX 0/0/2 = Luz 1 Status

Panel / Display KNX
 └── RX 0/0/2 = Luz 1 Status
```

Luego agregar:

```text
0/1/1 = Dimming Command
0/1/2 = Actual Level
```

Con esa topología definida se podrá implementar y verificar de manera controlada:

```text
STM32 virtual
   ↓
KNX_TX_REQ
   ↓
Python
   ↓
TP → cEMI
   ↓
KNXnet/IP
   ↓
KNX Virtual
   ↓
Panel/Display
```

---

# 44. Conclusión

La etapa Python ya dejó de ser una prueba improvisada y pasó a tener una arquitectura definida.

Se comprobó experimentalmente que:

- KNX Virtual puede ser utilizado como origen real de telegramas KNX;
- XKNX puede proporcionar la conexión KNXnet/IP necesaria;
- el cEMI raw puede interceptarse antes de la interpretación semántica;
- ese cEMI puede convertirse a una representación del telegrama KNX TP;
- el telegrama puede encapsularse en un protocolo host robusto;
- el protocolo detecta corrupción mediante CRC16;
- toda la cadena puede ejecutarse en tiempo real sin STM32 física.

La frontera arquitectónica final queda:

```text
                  PC

KNX Virtual
    │
KNXnet/IP
    │
Python
    │
    ├── cEMI
    ├── cEMI ↔ KNX TP
    ├── KVT Host Protocol
    └── futura UART

==============================
       frontera hardware
==============================

STM32
    │
    ├── KVT parser
    ├── KNX TP parser
    ├── APCI
    ├── DPT
    ├── mapping KNX↔DALI
    └── lógica DALI
```

Esta separación mantiene al software Python como una interfaz KNX virtual y reserva a la STM32 la lógica de gateway que constituye el núcleo del SmartHome Bridge.
