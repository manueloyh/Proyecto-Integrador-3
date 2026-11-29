# Puente ESP32 y primera comprobación USB

> Estado158: ambas luces responden a ON/OFF, dimming mantenido y STOP desde KNX Virtual, confirmado por el usuario. El modo mantenido está solo en STM32 (ADR0008); ESP32 conserva reenvío opaco03/83 y timeout250ms. [Guía](../../../docs/firmware/knx-virtual-serial.md). Puente COM6 activo indefinidamente por pedido del usuario.

> Estado157: main.py añade reenvío opaco03/83 para KVT/control, conservando02/82 y timeout250ms. Sin interpretación de GA/DPT/DALI/READY en ESP32. [Puente real](../../../docs/firmware/knx-virtual-serial.md), [ADR0007](../../../docs/decisions/0007-ready-error-kvt-pa3.md). Archivo cargado/verificado; switching A/B confirmado, dimming completo pendiente de configuración ETS.

> **Estado156,26/11/2026:** ESP32↔PA3 confirmado físicamente con el main.py guardado y timeout original250ms:24intercambios correctos, RX/TX sin errores; serie de20 medida desde PC en82–101ms y reinicio ESP32 verificado. La corrección está en el diagnóstico de pilas del firmware STM32; no se amplía el timeout ni se cambia ESP32 en156. [Reporte](../../../tests/results/pa3-latencia-corregida-20261126.json). READY/ERROR/KVT y KNX hacia LED aún pendientes. Las notas anteriores son históricas.

> Actualización152,26/11/2026: se leyeron main.py y esp32_bridge_wire.py de COM6 y coincidían exactamente con la versión del repo anterior a este cambio. Se confirma un defecto: crear Pin.OPEN_DRAIN después de UART reasigna su matriz de salida a GPIO. Se corrige inicializando Pin antes de UART;29 tests raíz aprobados. Después de la confirmación del usuario de G27 libre, tres pruebas en RAM pasaron el eco y main.py corregido quedó guardado y verificado por hash. Dos probes normales aislados terminan en STM32 timeout, esperado sin peer. Falta probar reconexión STM32. El usuario aclaró que G27 todavía tenía un cable durante la repetición previa. No declarar válido el peer por esa prueba.

Entrega local del 25 de noviembre de 2026 sobre ac3c402. Placa informada por el
usuario ESP32-WROOM-32, ESP32-D0WD-V3 revisión 3.1, Flash 4 MB y CP210x en COM3.

Actualización145: el usuario confirmó la respuesta USB después de la corrección144.
El peer diagnóstico STM32 está implementado y verificado en software. Su carga y
ensayo físico siguen la [guía PA3](../../../docs/firmware/enlace-pa3.md). Las secciones
de instalación siguientes conservan el procedimiento inicial. El firmware
MicroPython y los archivos ya cargados se conservan para esa prueba.

Se usa MicroPython ESP32_GENERIC v1.26.1 y main.py, con consulta USB de identidad
y prototipo de transporte por turnos. El compilador Xtensa de PlatformIO no pudo
ejecutarse en esta sesión de Windows. La alternativa MicroPython usa una imagen
oficial descargada, con checksum interno revisado por esptool y SHA256 registrado.

La respuesta USB del ESP32 solo quedó confirmada por el usuario. El extremo
STM32 de PA3 tiene un diagnóstico preparado, pendiente de banco. READY/ERROR y
su integración con el transceiver Python siguen pendientes. Este incremento no
acredita KNX hacia LED físico. La conexión a J7 sigue las etapas de la guía PA3.

## Alimentación y primera carga

Fuente de 24 V y ambos drivers desenchufados de la pared. STM32, carrier y
ST-Link sin alimentación. ESP32 conectado únicamente por micro USB a la laptop,
con conexiones de señal y potencia hacia STM32 retiradas. Cambios de cableado
únicamente con todas las fuentes retiradas.

La primera instalación de MicroPython requiere borrar la Flash del ESP32. Se
reemplaza su contenido previo. Con esptool v5 y el puerto CP210x identificado:

```powershell
python download_esp32_firmware.py
python -m esptool --chip esp32 --port COM3 erase-flash
python -m esptool --chip esp32 --port COM3 --baud 115200 write-flash 0x1000 ESP32_GENERIC-20250911-v1.26.1.bin
```

Imagen oficial
https://micropython.org/resources/firmware/ESP32_GENERIC-20250911-v1.26.1.bin

SHA256 6b5272b6edd15fc4d1627ec559a27a5d5a7b86e5ea7f8013941eb10c877edd4e
Tamaño 1734416 bytes. esptool image-info identifica ESP32, Flash 4 MB, DIO,
40 MHz y validación interna correcta del bootloader. Imagen oficial precompilada.

## Cargar la aplicación del puente

El paquete portable contiene main.py, esp32_bridge_wire.py y esp32_bridge_probe.py.
main.py procede de Software/firmware/esp32_bridge. Los otros dos proceden de software.
Desde esa carpeta, con todas las condiciones de alimentación anteriores:

```powershell
python -m pip install mpremote
python -m mpremote connect COM3 fs cp esp32_bridge_wire.py :esp32_bridge_wire.py
python -m mpremote connect COM3 fs cp main.py :main.py
python -m mpremote connect COM3 reset
python esp32_bridge_probe.py --port COM3
```

El resultado esperado es USB OK seguido de
SHB-ESP32/1;GPIO27;38400;8N1;OD. El script confirma identidad, secuencia y nonce.
El caso INFO usa únicamente USB y mantiene sin inicializar el GPIO del peer.
El usuario confirmó esa salida en su ESP32 el25/11/2026, después de la corrección144.

## Prototipo de transporte para la siguiente etapa

USB usa 115200 8N1 y líneas ASCII SB1 seguidas de una trama hexadecimal y newline.
Se conserva acceso al REPL por interrupción para actualizar la aplicación con
mpremote. La parte UART2 propuesta usa GPIO27 como RX/TX, 38400 8N1 y open drain.
GPIO27 está rotulado G27 en la foto del usuario. Velocidad, pin y envolvente son
nuevas decisiones de este incremento. El pad se configura al primer EXCHANGE: primero Pin.OPEN_DRAIN con entrada/pull-up y salida liberada; después UART hardware. No llamar Pin.init con modo de salida después de UART: ESP-IDF gpio_output_enable reasigna la matriz a GPIO y desconecta TX. El comportamiento
del pad/eco y sus tiempos deben validarse en banco antes de conectar PA3.

El PC será maestro, con una solicitud en vuelo. El puente verifica reposo alto
2 ms, con límite 20 ms. Transmite una trama, verifica su eco y espera respuesta
hasta 250 ms. El futuro peer deberá demorar al menos 10 ms su respuesta para
retirar el eco. Solo admite la respuesta con la secuencia y nonce de la petición.
Los bytes de aplicación son opacos. El código ESP32 no interpreta GAs ni DALI.

La envolvente de transporte es independiente de KVT v1. Los campos son sync
53 42, versión 1, operación uint8, secuencia uint32 LE, nonce uint32 LE, longitud
uint8 0..64, payload y CRC16 CCITT FALSE LE desde versión hasta fin del payload.
INFO 01 devuelve 81 con identidad. EXCHANGE 02 reenvía la trama completa y espera
82. Error E2 lleva un byte de causa, 1 petición inválida, 2 bus ocupado, 3 eco/TX
inválido, 4 timeout de peer. El nonce correlaciona transporte y no acredita READY.

El módulo Software/python/esp32_bridge_wire.py se instala idéntico en CPython y ESP32.
La prueba CPython compara el CRC contra binascii.crc_hqx, comprueba todas las
longitudes, ruido, fragmentación y recuperación. El test invoca también el
código real de INFO y EXCHANGE, con UART/reloj dobles para eco, respuesta y
rechazo de nonce viejo. Son pruebas lógicas y no mediciones eléctricas.

## Fuentes y reproducción

Ejecutar desde raíz python -B -m unittest discover -s tests/unit -q.
Los productos de Flash y el entorno de herramientas se mantienen fuera de Git.
El paquete incluye el descargador de la imagen oficial y proveniencia con hashes.
La imagen se obtiene directamente desde MicroPython. No modifica la licencia
global del proyecto.

Referencias

- https://micropython.org/download/ESP32_GENERIC/
- https://docs.micropython.org/en/v1.26.0/reference/mpremote.html
- https://docs.micropython.org/en/v1.26.0/esp32/quickref.html
- https://github.com/micropython/micropython/blob/v1.26.1/ports/esp32/machine_pin.c


## Investigación del orden GPIO/UART — 152

Referencias primarias: [MicroPython v1.26.1 Pin.init](https://github.com/micropython/micropython/blob/v1.26.1/ports/esp32/machine_pin.c), [ESP-IDF5.4.2 gpio_output_enable](https://github.com/espressif/esp-idf/blob/v5.4.2/components/esp_driver_gpio/src/gpio.c#L193-L198) y [selección de señales ESP32](https://github.com/espressif/esp-idf/blob/v5.4.2/components/soc/esp32/include/soc/gpio_sig_map.h). UART2 TX usa señal198 y GPIO normal256. En lecturas reales por COM6, UART dejaba out_sel198 y el Pin posterior lo cambiaba a256; invirtiendo el orden persistía198 y open drain permanecía1. No se obtuvo eco: G27 se leía bajo y el usuario confirmó que aún tenía un cable. Eso impide atribuir la falta de eco solo al código o dar la prueba por aislada.

Las pruebas temporales corrieron en RAM con mpremote, sin escribir archivos de la ESP32. Los dos originales están respaldados en build ignorado. El main.py corregido ya se guardó persistentemente y se verificó por SHA256 después de validar en RAM con G27 libre. Dos probes normales posteriores superaron TX/eco y terminaron en timeout del peer ausente. Reanudar ahora la prueba con J7 conectado y registrar el resultado. No modificar MicroPython ni borrar Flash para esta corrección.
