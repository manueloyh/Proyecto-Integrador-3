# Puesta en marcha de SmartHome Bridge

La sesión 158 confirmó encendido, apagado, regulación y parada al soltar en las dos luces desde KNX Virtual. Esta guía usa el montaje probado y el proyecto ETS «KV v2.5 - demo». [Integración READY/KVT](../../tests/results/ready-kvt-integracion-20261126.json) · [Prueba física de dimming](../../tests/results/knx-dimming-mantenido-20261126.json) · [Referencia del firmware](referencia-firmware.md).

## Uso diario

1. Con las fuentes retiradas, verificá el cableado si lo moviste. Encendé el montaje con ambos drivers y el bus DALI disponibles al iniciar la STM32. Si la STM32 arrancó primero y la inicialización DALI falló, reiniciala con bus y drivers disponibles. Puede haber un encendido transitorio por el estado de arranque del driver.
2. Dejá BOOT0 en 0. Con Gateway_Debug ya grabado, la STM32 funciona de forma autónoma. Si estás depurando, pulsá **F8** para que corra. Dejá los dos switches locales deseleccionados para probar KNX.
3. Conectá la ESP32 a la PC por USB. Cerrá el monitor serie de Arduino y cualquier otra sesión que esté usando su COM.
4. Abrí KNX Virtual en **Basic Functions - single room** con la configuración ya descargada. Cerrá ETS o desconectá el monitor antes de que el puente abra el túnel.

| Elemento | Conexión |
| --- | --- |
| Alimentación STM32 | J5 con JP7 cerrado si se alimenta desde la carrier. Usá una sola fuente de 5 V para el módulo. |
| ESP32 | USB a la PC. G27 a J7.2 y GND a J7.1. |
| Bus DALI | Fuente de 24 V a J4 según la polaridad documentada. J6 a los bornes DA de los dos drivers. |
| Drivers | A en dirección corta 0. B en dirección corta 1. |
| Controles locales | J1 selecciona B y J2 selecciona A. J3 regula las luces seleccionadas y aumenta el brillo en sentido horario. |

[Esquemáticos y referencias de bornes](../hardware/lectura-esquematicos.md) · [Cableado de J7](enlace-pa3.md).

### Abrir el puente

Usá el checkout que contiene esta guía, Gateway_Debug y el script Software/python/knx_serial_bridge.py. En PowerShell, reemplazá la ruta de ejemplo por la ubicación del repo:

~~~powershell
Set-Location 'C:\ruta\a\SmartHomeBridge-repo'
~~~

Prepará Python una sola vez. Si la carpeta Software/python/KNXBridge\.venv ya existe, omití la primera línea.

~~~powershell
py -3.13 -m venv .\Software/python/KNXBridge\.venv
.\Software/python/KNXBridge\.venv\Scripts\python.exe -m pip install -r .\Software/python/KNXBridge\requirements.txt
~~~

En esta PC se probó COM6. Si cambia, buscá el CP210x con el primer comando. Si quedó otro puente abierto, cerralo desde su terminal antes de abrir uno nuevo.

~~~powershell
.\Software/python/KNXBridge\.venv\Scripts\python.exe -m serial.tools.list_ports -v
.\Software/python/KNXBridge\.venv\Scripts\python.exe -B -u .\Software/python\knx_serial_bridge.py --port COM6
~~~

Esperá una línea como **READY: epoch=… tunnel=1.0.255 init=3 failed=0**. El túnel asigna su dirección individual. **init=3** indica que terminaron los primeros intentos en los dos canales. **failed=0** indica que ambos arrancaron bien. Si hay un fallo, revisá la alimentación DALI y la dirección del driver afectado antes de seguir.

El puente queda activo hasta **Ctrl+C**. Para capturar una prueba acotada:

~~~powershell
New-Item -ItemType Directory -Force .\build\mi-prueba
.\Software/python/KNXBridge\.venv\Scripts\python.exe -B -u .\Software/python\knx_serial_bridge.py --port COM6 --seconds 30 --trace-file .\build\mi-prueba\kvt.jsonl
~~~

### Probar y cerrar

| Luz | Botones de D4 | ON/OFF | Dimming relativo | Feedback |
| --- | --- | --- | --- | --- |
| A · DALI 0 | CH4 · cuarta fila | 0/0/2 | 0/0/14 | 0/0/3 |
| B · DALI 1 | CH5 · quinta fila | 0/0/6 | 0/0/7 | 0/0/8 |

1. Con los switches deseleccionados, hacé clic corto en **BR↑** para encender A y en **BR↓** para apagarla. Repetí en B. Cada fila debe actuar sobre su propia luz.
2. Mantené **BR↑** o **BR↓** y soltá a mitad del recorrido. La consigna deja de cambiar al soltar y el driver puede completar su fade al último objetivo. El recorrido lógico completo es de unos 4 s. Bajar llega al mínimo encendido. Desde OFF, subir enciende desde el mínimo y bajar conserva OFF.
3. Para probar el control local, seleccioná una luz y mové el pote. Al seleccionar adopta el nivel actual del pote. Al deseleccionar retiene el último nivel. Si seleccionás las dos, el pote regula ambas. El control local tiene prioridad sobre KNX por luz.
4. Para terminar con las luces apagadas, deseleccioná ambas y mandá **OFF** a las dos antes de cerrar el puente con **Ctrl+C**. El cierre cancela el dimming remoto en curso. El apagado requiere su propia orden.

## Diagnóstico

| Síntoma | Qué revisar |
| --- | --- |
| Falta el módulo serial | Instalá requirements.txt con el mismo Python de la venv que ejecuta el puente. |
| Access is denied en COM6 | Cerrá Arduino o el programa que retiene el puerto. |
| El túnel no abre | Confirmá que KNX Virtual esté corriendo en la misma PC y escuchando en 127.0.0.1:3671. Liberá el túnel de ETS. |
| UART echo/TX error | Revisá G27 y GND y que la ESP32 tenga los dos archivos vigentes. |
| STM32 timeout | Confirmá que la STM32 esté alimentada con Gateway_Debug, sin pausa de depuración, y que J7 tenga señal y masa. |
| READY con fallos o una luz sin respuesta | Revisá la alimentación DALI, la dirección del driver y la selección local. Si el bus faltó durante el arranque, reinicializá STM32 y relanzá el puente. |
| Reinicio, desconexión o error de transporte | Cuando el equipo vuelva a estar disponible, relanzá el puente para negociar otra época de sesión. |

Para aislar el enlace en banco, dejá la fuente DALI y los drivers desenchufados. Con COM6 libre, ejecutá primero el probe USB. Para el segundo, conectá solo el enlace J7 y alimentá la STM32 según la [guía PA3](enlace-pa3.md).

~~~powershell
.\Software/python/KNXBridge\.venv\Scripts\python.exe -B .\Software/python\esp32_bridge_probe.py --port COM6
.\Software/python/KNXBridge\.venv\Scripts\python.exe -B .\Software/python\esp32_bridge_probe.py --port COM6 --peer
~~~

**USB OK** confirma la comunicación PC–ESP32. **STM32 OK** comprueba el ida y vuelta hasta la STM32. Usá READY y las pruebas de ambas luces para comprobar el sistema completo.

## Reinstalar cuando haga falta

### STM32 en CubeIDE y OpenOCD

1. Importá Software/firmware/stm32 como proyecto existente **smarthouse_bridge**. Seleccioná **Build Configurations → Set Active → Gateway_Debug**, limpiá esa configuración y compilá. El ELF queda en Software/firmware/stm32/Gateway_Debug/smarthouse_bridge_gateway.elf.
2. Cerrá el puente y conectá SWD con la alimentación retirada. Si la carrier alimenta el módulo, conectá GND, SWDIO/PA13 y SWCLK/PA14 y dejá libres las salidas de 3,3 V y 5 V del ST-Link. BOOT0 queda en 0. Volvé a alimentar la STM32.
3. Desde la raíz, generá el perfil y arrancá un solo servidor:

~~~powershell
.\tools\openocd\find_cubeide_tools.bat /nopause
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\openocd\configure_profile.ps1 -Configuration Gateway_Debug
.\tools\openocd\start_openocd.bat
~~~

4. Refrescá el proyecto y abrí **Run → Debug Configurations → GDB Hardware Debugging → smarthouse_bridge Gateway OpenOCD**. Verificá que apunta al ELF de Gateway_Debug y a 127.0.0.1:3333. Lanzá **Debug** para cargarlo. Con la CPU pausada al inicio, podés comprobar la imagen con **compare-sections .isr_vector** y **compare-sections .text** en la consola GDB. Ambas deben devolver **matched**. Pulsá F8 para correr.
5. Para operación autónoma, cerrá depuración y OpenOCD, reiniciá la STM32 con BOOT0 en 0 y repetí el arranque normal.

[OpenOCD](../../tools/openocd/README.md) · [Pruebas y diagnóstico FreeRTOS](rtos-principal.md).

### ESP32 con MicroPython

Cerrá el puente. Con las alimentaciones retiradas, separá la ESP32 de J7 y luego conectala solo por USB. En una ESP32 con MicroPython instalado, copiá desde la raíz del repo:

~~~powershell
.\Software/python/KNXBridge\.venv\Scripts\python.exe -m pip install mpremote==1.29.0
.\Software/python/KNXBridge\.venv\Scripts\python.exe -m mpremote connect COM6 fs cp .\Software/python\esp32_bridge_wire.py :esp32_bridge_wire.py
.\Software/python/KNXBridge\.venv\Scripts\python.exe -m mpremote connect COM6 fs cp .\Software/firmware\esp32_bridge\main.py :main.py
.\Software/python/KNXBridge\.venv\Scripts\python.exe -m mpremote connect COM6 reset
~~~

Probá el USB y volvé a conectar J7 con las fuentes retiradas. Para una placa nueva, la [instalación inicial de MicroPython](../../Software/firmware/esp32_bridge/README.md#alimentación-y-primera-carga) identifica el modelo y describe cómo reemplazar el contenido previo de la Flash.

### ETS si hay que reconstruir la configuración

Configurá D4 CH4 y CH5 como **Dimming + 1-bit Feedback**. Vinculá los objetos 31/32/33 de CH4 y 41/42/43 de CH5 con las direcciones de la tabla, en orden ON/OFF, dimming y feedback. Usá DPT **1.001** para ON/OFF y feedback, y DPT **3.007**, de 4 bits, para dimming. Revisá que los actuadores virtuales D7 y D0 queden desvinculados de esas seis direcciones. Descargá los cambios a los dispositivos afectados y verificá los telegramas en Group Monitor. Cerrá el monitor antes de abrir el puente.

El demo probado emite +6 % o −6 % al mantener y Break al soltar. Gateway_Debug usa esos telegramas como inicio y fin de la regulación mantenida. [Decisión sobre dimming](../decisions/0008-dimming-mantenido-knx-virtual.md).
