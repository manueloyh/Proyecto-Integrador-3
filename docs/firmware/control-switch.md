# Control local por selección de luz y potenciómetro

> Actualización149,26/11/2026: el usuario confirma switching/dimming autónomo en ambos canales de Gateway_Debug. Se prepara inversión del pote para aumentar brillo en sentido horario: P3_POT_DEFAULT_REVERSED=true, compartido con Local_Debug. El extremo antihorario pasa a OFF. Pruebas de software y builds se registran en149; el usuario confirma en150 que el giro horario ya aumenta brillo tras la carga. No hace falta cambiar el cableado ni recalibrar30..2000.

Local_Debug usa los switches como selección de edición. J1 selecciona B, dirección1; J2 selecciona A, dirección0 (asignación vigente desde141 por el montaje físico). El pote de J3 regula y apaga únicamente los equipos seleccionados. Al bajar un switch se retiene su última consigna. Al volver a subirlo adopta el pote actual, aunque no se haya movido. El23/11 el usuario informa respuesta rápida en placa, pero cambios de brillo a saltos. El perfil130 agrega fade corto; está probado en software y compilado, pendiente de comparar en placa. No se recibió una comprobación completa de selección/retención ni readback del nuevo fade. [Decisión vigente](../decisions/0005-control-local-por-seleccion.md).

> Actualización141: por el montaje del dispositivo, J1 ahora selecciona B1 y J2 selecciona A0. Se comparte esta asignación con [Gateway_Debug](rtos-principal.md). Inversión probada en software; ensayo físico pendiente. Los apartados históricos conservan sus resultados anteriores.

## Conexión conservada

Conservar el montaje ya probado:

| Entrada | MCU y función | Selección de la placa |
|---|---|---|
| Switch J1.1↔J1.2 | PA0, edición de B1 | JP1 1–2, R1=10 kΩ, JP2 abierto |
| Switch J2.1↔J2.2 | PA1, edición de A0 | JP3 1–2, R4=10 kΩ, JP4 abierto |
| Pote J3 | PA4/ADC1_IN4, brillo y OFF | JP5 2–3, R8=1 kΩ, JP6 abierto |

J3.1 es GND MCU. Unir el cursor del pote de1 kΩ con un extremo, llevar ese nodo a J3.2 y el extremo restante a J3.1. Tomar el cable desde cualquiera de las patas puenteadas es equivalente. [Esquemáticos](../hardware/lectura-esquematicos.md).

## Funcionamiento

- Un switch activo selecciona su luz. El otro equipo conserva su consigna.
- Con ambos activos, el pote modifica ambas luces dentro del MIN/MAX propio de cada driver.
- Con ambos inactivos, mover el pote no altera ninguna luz.
- Bajar un switch conserva la consigna, incluso OFF. Se completa la última edición aunque su envío DALI estuviera pendiente. Se retiene el objetivo; el fade puede seguir completándose después.
- Volver a seleccionarla aplica el valor actual del pote sin esperar movimiento ni buscar el brillo anterior.
- La retención es en RAM. Reset vuelve al arranque OFF, sin restauración automática de los niveles de una sesión anterior.

El extremo bajo manda OFF: se apaga al llegar aproximadamente al2 % del intervalo ADC calibrado y se vuelve a encender al llegar al3 %. Entre ambos umbrales se conserva el estado para evitar ruido. Fuera de OFF, se regula progresivamente desde MIN LEVEL a MAX LEVEL. A la mitad del intervalo ADC, los rangos de ejemplo149..254 y100..230 dan objetivos200 y163; el tramo reservado a apagado explica la diferencia con el modo anterior. No son porcentajes de emisión luminosa.

Se conserva calibración de arranque30..2000, obtenida de extremos filtrados28/2003, media de cuatro conversiones e histéresis de16 posiciones. OFF usa además umbrales82/123 sobre0..4095. El productor captura entradas cada5 ms y el ADC inicia una conversión cada5 ms como mínimo. Si faltan lecturas válidas se retiene la última consigna; antes de la primera lectura válida no se enciende a un valor arbitrario.

El perfil130 prepara FADE TIME código1, de0,707 s nominales, por driver tras OFF/perfil, con lectura previa, omisión de escritura si coincide, STORE dirigido doble y readback, conservando FADE RATE. Es el menor tiempo estándar no nulo con duración definida. Sustituye el código0 de128 para suavizar los saltos informados, conservando el despacho rápido; la duración y suavidad ópticas efectivas deben comprobarse en placa. [Referencia de FADE TIME](https://infosys.beckhoff.com/content/1033/tcplclib_tc2_dali/142757387.html). Hay una tentativa por canal/arranque. Es una configuración persistente del driver; la consigna del pote no se guarda por ese mecanismo. Se mantiene un único maestro del bus.

## Perfil130: despacho rápido y fade corto

Se reduce el intervalo mínimo entre objetivos de500 a50 ms por canal y el muestreo ADC de20 a5 ms, manteniendo media de cuatro conversiones, histéresis del pote y debounce de30 ms. Los tiempos de generación DALI y la guarda de55 ms del transporte de banco se conservan.

En operación normal p3_send_output transmite una trama de nivel/OFF sin consultas inmediatas. El controlador atiende primero las salidas de A y B y después, como máximo, un par de consultas de nivel/status por pasada. Hasta recibir una lectura nueva, actual, gear_status y output_matches pasan a256/desconocido. sent significa que terminó el envío, no que el driver confirmó la actuación.

La verificación se solicita después de100 ms sin otro envío o por vencimiento de un segundo desde la última observación, aunque el pote siga moviéndose. El intervalo no se reinicia con cada objetivo, para evitar que las consultas queden postergadas indefinidamente. Las consultas y transacciones que ya comenzaron siguen ocupando el bus; estos intervalos no son una garantía de latencia óptica.

Arranque, parada explícita y recuperación conservan el OFF con lectura de verificación. Un OFF runtime sin efecto se detecta en la comprobación diferida y activa la misma recuperación. No se repite OFF continuamente por tener actual desconocido. Si el nuevo fade no se confirma, fade_result conserva el error y el equipo puede seguir con el valor anterior después de recuperar; comprobar ese campo si sigue habiendo rampa larga.

En la prueba con transporte simulado de55 ms por trama, ambos niveles se enviaron en110 ms desde la entrada al servicio, sin consultas intercaladas; el flujo anterior necesitaba seis intercambios,330 ms en ese mismo modelo. Esto compara secuencias de software, no mide el banco real. Para comparar en placa, cargar la imagen, verificar fade_code=1/fade_result=1 y repetir el ensayo de selección y pote. Si A conserva rate9, el byte fade_time_rate esperado es0x19; el rate de B depende de su lectura.

## Carga en CubeIDE

1. Usar el proyecto existente Software/firmware/stm32, smarthouse_bridge, sin copiarlo a otro workspace ni regenerar el .ioc.
2. Refrescar F5 y activar **Local_Debug**. Clean/Build. Imagen **Local_Debug/smarthouse_bridge_local.elf**.
3. Usar **smarthouse_bridge Local OpenOCD**, GDB Hardware Debugging y servidor externo localhost:3333. El perfil se puede generar con el comando siguiente. Generarlo no conecta la placa.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/openocd/configure_profile.ps1 -Configuration Local_Debug
```

4. Ejecutar un solo servidor tools/openocd/start_openocd.bat y abrir ese perfil. Confirmar .isr_vector y .text matched. Iniciar la sesión reemplaza la Flash.
5. Arrancar con ambos selectores inactivos y el pote al mínimo. Pulsar F8 una vez y dejar correr la CPU. El programa solicita OFF, consulta los perfiles y prepara el fade antes de aceptar edición. No usar Debug/Release del PWM ni P3_Debug del banco manual.

## Ensayo de niveles independientes

1. Seleccionar solo A y poner el pote al máximo: A enciende; B queda apagado.
2. Deseleccionar A. Debe conservar su nivel. Mover el pote hacia la mitad: A no cambia.
3. Seleccionar B: adopta la posición actual. Deseleccionarlo: A y B conservan niveles diferentes.
4. Con ambos inactivos, llevar el pote al mínimo: ninguna cambia. Seleccionar solo B: se apaga. Deseleccionarlo: conserva OFF.
5. Llevar el pote a la mitad y seleccionar A: adopta el nivel actual sin moverlo después de seleccionarla. Seleccionar ambas y comprobar que ambas acompañen el pote.
6. Para terminar, dejar ambos seleccionados y llevar el pote al mínimo hasta observar OFF. Después pueden deseleccionarse y pausarse para leer estado. Bajar switches por sí solo ya no apaga.

## Estado y parada

Con CPU pausada, local_status muestra ambos equipos y local_pot_status el ADC/filtro. Antes de pausar para medir entradas, apagar ambas mediante selección+pote al mínimo y comprobar OFF. Mover el pote con la CPU detenida no actualiza las muestras hasta reanudar.

```gdb
local_status
local_pot_status
local_history
```

| Campo | Significado |
|---|---|
| raw_closed / stable_closed | Contacto leído y con antirrebote |
| selected | Edición activa y habilitada tras el arranque |
| requested / on_level | Consigna retenida del equipo, incluido0=OFF |
| sent / actual | Último nivel enviado y nivel leído; actual queda256/desconocido tras enviar hasta la verificación posterior |
| edit_position / edit_off / edit_valid | Última muestra capturada durante la edición |
| edit_revision / applied_revision | Muestra publicada y última consumida por el controlador |
| output_off en g_p3_pot | Estado de la zona OFF con histéresis; no indica que los equipos no seleccionados se apagaran |
| output_matches | Coincidencia ON/OFF observada, no igualdad exacta de dimming;256 mientras falta verificación nueva |
| last_io_ms / last_observed_ms | Tiempo del último envío/preparación y tiempo de la última lectura válida; el segundo limita la postergación de consultas |
| fade_code / fade_before / fade_result / fade_attempted | Preparación de fade; resultado1=P3_OK |
| phase |0 START_OFF,1 PROFILE,2 WAIT_RELEASE,3 ACTIVE,4 STOPPED |

Para solicitar OFF y detener ambos canales desde pausa:

```gdb
local_stop
local_status
```

local_stop reanuda y termina cuando ambos canales llegan a STOPPED. Revisar actual y last_result. Volver a operar requiere reiniciar con los switches inactivos. Ante fallo de transporte o STATUS bit0 se recupera por OFF y exige abrir antes de reseleccionar; puede perderse la consigna anterior como parte de esa recuperación. STATUS bit1 se conserva como diagnóstico de lámpara.

## Pruebas e inyección ADC

```powershell
python -B tools/test_p3.py --cc cc
```

Con Zig se puede usar --cc RUTA_AL_ZIG --cc-arg cc. La suite comprueba protocolo, captura, ADC, histéresis OFF, selección/retención y fade. El primer plano serializa las transacciones y conserva los límites de frecuencia, las consultas periódicas y la recuperación por equipo.

En Local_Debug pausado, local_pot_adc 1015 selecciona una lectura simulada de mitad del intervalo. Reanudar para procesarla; solo los equipos seleccionados la adoptan. Desde149, local_pot_adc 2000 simula el extremo OFF y local_pot_adc 30 el máximo (reversed=1). local_pot_real vuelve a PA4. El cambio de fuente requiere cuatro conversiones nuevas; se mantienen las consignas mientras faltan muestras válidas.

## Antecedentes del modo anterior

Las secciones siguientes conservan diagnósticos previos de ON/OFF y lectura de nivel. Sus instrucciones de apagar abriendo un switch corresponden al modo anterior y no aplican al control por selección.

## Revisión de la discrepancia de dimming

P3 conserva la comparación exacta de sus pulsos: 160→159 y 180→176 siguen registrados como discrepancias. No se amplió tolerancia ni se escribió fade para hacer pasar la prueba.

Se agregó **p3_diagnose0 / p3_driver_status** al banco P3_Debug, que consulta presencia, MIN/MAX, FADE TIME/RATE, ACTUAL LEVEL y STATUS sin cambiar configuración. Local_Debug consulta esos mismos datos al arrancar y guarda evolución temporal de ACTUAL LEVEL/STATUS en history mientras opera. Así se puede comprobar fade y estado observado; no se deduce su causa solo de los valores anteriores.

El control local ON/OFF usa semántica binaria: un readback no cero puede confirmar ON aunque no sea exactamente 160. desired/sent/actual se conservan separados y output_matches muestra si la lectura actual confirma el estado binario. Esta decisión no declara validada la precisión de dimming ni mide luz/corriente.

Referencias técnicas: [Microchip: consultas DALI](https://onlinedocs.microchip.com/oxy/GUID-0CDBB4BA-5972-4F58-98B2-3F0408F3E10B-en-US-1/GUID-DA5EBBA5-6A56-4135-AF78-FB1F780EF475.html), [Beckhoff: estado/variables](https://infosys.beckhoff.com/content/1033/tcplclib_tc2_dali/142757387.html), [esquemáticos](../hardware/lectura-esquematicos.md). La aceptación física del potenciómetro, la térmica y la integración KNX siguen pendientes.

Verificación original de entrega 097: [reporte software](../../tests/results/local-switch-software-20261112.json): 4337 checks portables, 57998 de captura/ISR, 46 de switch y 18 Python; builds ARM/CubeIDE P3 y Local aprobados. Ninguno acredita ejecución física de Local_Debug.

## Historial del diagnóstico en J1/PA0

Los registros siguientes conservan fallos anteriores al ON/OFF exitoso informado en103; no son el estado final del ensayo.



Las mediciones y comandos de este apartado corresponden a J1/PA0, que también se conserva como entrada final. El apartado de cierre registra la confirmación funcional posterior.



El reporte de bitácora 099 contiene raw_closed=stable_closed=0 y released=1: se detectó apertura. **Estos campos son booleanos de contacto cerrado, no el nivel eléctrico de PA0.** Cero significa abierto; PA0 alto produce raw_closed=0. stable_closed se inicializa en 1 hasta validar la entrada con antirrebote. Un cambio inicial de esa variable no demuestra ruido físico.

El driver respondió las seis consultas de perfil y devolvió gear_status=2, actual_level=0. El bit1 indica fallo de lámpara. La guarda gear_status & 3 provoca VERIFY_FAILED y vuelve a START_OFF, por lo que no llega a ACTIVE ni acepta encendido. No es un fallo de transporte en esa operación: answers=frames=6, rx_errors=dma_errors=0. failed() invalida sent/actual/gear_status locales a 256; g_p3_driver conserva el último diagnóstico recibido. Esta era la política original. En 101 se corrige para conservar el aviso de lámpara sin bloquear el pedido deliberado ON; bit0 de fallo de equipo y errores de comunicación siguen inhibiendo. No forzar banderas por GDB ni interpretar la corrección como reparación del driver.

Para distinguir el nivel real de su representación lógica, con CPU pausada leer lo siguiente primero abierto y luego cerrado:

```gdb
p ((*(unsigned int *)0x40010808) & 1)
p/x ((*(unsigned int *)0x40010800) & 0xf)
```

GPIOA.IDR bit0 debe cambiar 1 abierto → 0 cerrado. El nibble PA0 de GPIOA.CRL debe ser 4 (entrada flotante con pull-up externo). La lectura del registro físico puede cambiar durante pausa; raw_closed/stable_closed en RAM requieren CPU corriendo y muestreo. Volver a abierto antes de reanudar. «Sin switch» solo debe dar alto si JP1 sigue seleccionando R1; sin puente de pull-up una entrada flotante no tiene nivel definido. Preparar cambios de conexiones sin alimentación. Si hace falta aislar hardware, medir con multímetro J1.2 y PA0 respecto a GND MCU/TP6, con driver/bus apagados y solo MCU alimentada: nominal ~3,3 V abierto y ~0 V cerrado. No se informó aún esta medición.

FADE TIME/RATE=89 (0x59) aporta código de tiempo5: duración nominal 2,828 s. Es compatible con una transición pendiente al leer los anteriores pulsos de dos segundos, pero no reproduce ni resuelve por sí solo las diferencias 160→159 y 180→176. No se escribe fade/NVM.

**Actualización de entrada (bitácora 100):** usuario obtuvo GPIOA.IDR bit0=1→0→1 en la comparación abierto/cerrado/abierto. PA0 responde al contacto. No se recibió todavía un nuevo estado del driver ni actuación por switch; el aviso de lámpara de 099 se investiga por separado.

## Retomar con la corrección de diagnóstico (101)

La prueba anterior confirmó LED conectado y montado, PA0 operativo, cinco rechazos de perfil tras OFF correcto. Se corrigió únicamente la decisión local ante bit1 de QUERY STATUS: ahora se registra y permite solicitud ON mediante switch. Los límites, apertura inicial, antirrebote, techo200, consultas periódicas y bloqueo por bit0/transporte permanecen. No se escribe fade, dirección ni NVM y no se cambia el banco manual P3.

Cargar el ELF recién compilado **Local_Debug/smarthouse_bridge_local.elf** con el perfil **smarthouse_bridge Local OpenOCD**. No reutilizar símbolos/ELF antiguos. Verificar .isr_vector y .text matched como en la guía de carga, switch abierto. F8 deja correr la aplicación; después de inicialización, cerrar brevemente y abrir. Con luz apagada, pausar y copiar local_status junto con observación visual de ON/OFF. En operación correcta se espera phase=3 ACTIVE, sent/actual=0 al abrir y sin incremento de faults por bit1 solo. Registrar si gear_status=2 persiste: sigue siendo un aviso real del driver, aun si el LED actuó. La actuación física de esta corrección sigue pendiente.

Verificación de corrección 101: [reporte](../../tests/results/local-switch-lamp-diagnostic-fix-20261112.json), 61 checks locales, 4337 portables y 57998 ISR aprobados; CubeIDE Local_Debug sin errores/advertencias. ELF SHA-256: 4a4e55124959f3faf203ab6e278ba8f93f515ad38b7963a587392edd91cfa64d. Sin carga ni validación física de la corrección.


## Resultado histórico de J1/PA0 con un solo switch (103)

El usuario confirma: «Anduvo perfecto el switch, prende y apaga», y aclara que fue con **J1/PA0**, que la entrada estaba bien y que el programa había quedado en un «estado raro». Se conserva esa descripción como observación; no hay un dump posterior que permita diagnosticar exactamente ese estado ni verificar que el aviso de lámpara se haya limpiado. No se registra daño de J1/PA0. El cambio provisional a J2 se retiró de fuentes e instrucciones antes de publicar.

Configuración final: **J1.1 GND MCU ↔ switch ↔ J1.2**, **JP1 1–2/R1=10 kΩ**, **JP2 abierto**, PA0 entrada digital externa. Mismo ELF Local_Debug/smarthouse_bridge_local.elf y perfil smarthouse_bridge Local OpenOCD. P3_Debug mantiene los comandos manuales temporizados. Ese ELF histórico de un solo switch leía únicamente J1.

Lectura de diagnóstico de la entrada final, con CPU pausada:

```gdb
p ((*(unsigned int *)0x40010808) & 1)
```

Abierto/cerrado/abierto esperado1→0→1, ya observado. El éxito visual acredita ON/OFF funcional en ese ensayo; no acredita igualdad exacta de nivel, temperatura, endurance ni gateway KNX completo. Para retomar, arrancar abierto, F8, dejar CPU corriendo y registrar local_status si reaparece un bloqueo; anotar phase, sent/actual, gear_status, faults e historial antes de reiniciar. No forzar banderas por GDB para ocultar el estado.
