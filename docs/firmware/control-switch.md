# Control local DALI con dos switches y regulación progresiva

La compilación Local_Debug asigna J1 a A y J2 a B. Los dos drivers comparten el bus DALI, con A en la dirección corta 0 y B en la 1. El usuario confirmó en placa que el control con ambos switches funcionó (117). No se recibieron capturas de local_status de esa prueba.

> Actualización del19/11/2026 (123): el usuario confirmó regulación y switches, aportó extremos ADC filtrados28 y2003, y validó el ajuste temporal30..2000. Ese intervalo queda incorporado como calibración de arranque en Local_Debug. La nueva imagen compilada debe cargarse para conservarlo tras reset. En124 se incorpora fade corto nominal0,707 s para A/B y el usuario confirma mejora funcional en125. No se recibió dump final ni duración óptica medida.

## Conexión de los switches

Con el banco desenergizado, conectar cada contacto seco entre los dos pines de su bornera. Cada pin 1 es GND MCU y cada pin 2 es la entrada correspondiente.

| Switch | Driver | Pin STM32 | Pull-up de 10 kΩ de la placa | Filtro |
|---|---|---|---|---|
| J1.1 ↔ J1.2 | A, dirección 0 | PA0 | JP1 en 1–2 (R1) | JP2 abierto |
| J2.1 ↔ J2.2 | B, dirección 1 | PA1 | JP3 en 1–2 (R4) | JP4 abierto |

El contacto abierto lee alto y el cerrado lee bajo. La resistencia de pull-up ya está en la placa y se selecciona con el jumper. Guiarse por la numeración del conector. [Esquema de entradas](../hardware/lectura-esquematicos.md).

## Potenciómetro físico de J3 y simulación

La regulación progresiva selecciona un punto entre MIN LEVEL y MAX LEVEL de cada driver. Los dos equipos reciben la misma posición de control, adaptada a su rango. Con A en 149..254 y B en 100..230, el centro del recorrido pide 202 a A y 165 a B. Estos códigos expresan consignas DALI. La emisión luminosa depende de la curva del driver.

Los switches gobiernan ON/OFF. Al mover el potenciómetro con un LED apagado se actualiza la consigna que usará al encender. El extremo inferior del recorrido selecciona MIN LEVEL, y el superior MAX LEVEL. Cada canal envía su cambio mediante el transporte DALI existente y conserva sus consultas de estado.

El procesamiento está en p3_pot.c. Promedia cuatro conversiones válidas y normaliza los extremos de calibración a una posición 0..4095. Una histéresis de 16 posiciones (aproximadamente 0,39 % del recorrido) evita responder a pequeñas variaciones. El movimiento lento se acumula contra la última posición seleccionada. Ambos extremos siguen siendo alcanzables dentro de ese margen. El envío local conserva el intervalo mínimo de 500 ms por canal y descarta consignas repetidas. El servicio ADC se ejecuta desde SysTick sin esperas activas: inicia una conversión cada 20 ms como mínimo y procesa su resultado al observar EOC. El primer plano conserva el transporte DALI. TIM2/RX tiene mayor prioridad que SysTick.

Una conversión fuera de 0..4095 o una calibración inválida reinicia el filtro y deja ready=0. Los canales conservan la última consigna válida. Al recibir cuatro conversiones válidas se recupera la regulación. Hasta recibir el primer conjunto válido, los switches usan el código 160 anterior.

### Adquisición física y calibración

Local_Debug arranca leyendo PA4/ADC1_IN4 físicamente. p3_adc.c configura PA4 analógico y ADC1 a 4 MHz con PCLK2=8 MHz, una conversión regular por software y adquisición de 239,5 ciclos. Espera estabilización y completa reset/calibración antes de muestrear. Se contrastó la secuencia con [ST RM0008, capítulo ADC](https://www.st.com/resource/en/reference_manual/rm0008-stm32f103xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf). Los tiempos de espera están acotados: 10 ms por fase de calibración y 5 ms por conversión, con reintento después de 1 s. Si falla, los switches siguen atendidos y conservan las últimas consignas. g_p3_adc expone fase, conversiones, timeouts y reinicios. La adquisición fue confirmada en placa por el usuario y se recibieron sus extremos ADC (122). La secuencia software se comprueba también con dobles de registros.

La calibración de arranque es adc_min=30 y adc_max=2000, validada por el usuario tras observar extremos filtrados28 y2003 con el reóstato de1 kΩ y pull-up de1 kΩ. Reemplaza la referencia nominal anterior0..2048. Se deja un pequeño margen interior para el ruido observado; otra placa o pote puede requerir calibración propia. El porcentaje mostrado se refiere al intervalo ADC calibrado. La relación entre resistencia y tensión del divisor es no lineal. Los extremos corresponden al montaje ensayado y deben comprobarse si cambia. p3_pot_init admite extremos de calibración y sentido de giro invertido.

La conexión prevista de J3 es J3.1 a GND MCU y J3.2 a IN_RAW3, que llega a PA4/U1.29 a través de R9. JP5 en 2–3 selecciona R8=1 kΩ. JP6 abierto retira C3 para la primera caracterización. Unir el cursor central del pote con un extremo. El nodo unido va a J3.2 y el extremo restante a J3.1. Se puede tomar el cable de J3.2 desde cualquiera de las dos patas puenteadas. Se contrastó esta asignación con la netlist. [Entradas de la placa](../hardware/lectura-esquematicos.md).

### Repetir las pruebas en PC

Con un compilador C disponible, ejecutar desde la raíz del repositorio:

```powershell
python -B tools/test_p3.py --cc cc
```

El argumento --cc permite elegir la ruta del compilador. Si se utiliza Zig, añadir --cc-arg cc. La suite incluye las [pruebas del procesamiento ADC](../../tests/firmware-p3/test_pot.c) y la [simulación de los dos drivers con switches](../../tests/firmware-p3/test_local.c) y las [pruebas del adaptador ADC real con registros dobles](../../tests/firmware-p3/test_adc.c).

### Inyectar un valor desde GDB cuando esté disponible la placa

Con Local_Debug inicializado y el depurador pausado, local_pot_adc selecciona una lectura simulada y activa esa fuente. Pulsar F8 para procesar las muestras. Después de pausar, local_pot_status muestra calibración, muestra, media, posición seleccionada y contadores, mientras local_status muestra las consignas y el estado de ambos drivers.

```gdb
local_pot_adc 1015
```

Con la calibración actual, 30 corresponde al mínimo, 1015 al centro y 2000 al máximo; fuera de los extremos se satura. Los valores intermedios recorren progresivamente el rango. La macro acepta enteros 0..4095. Los ensayos en PC usan también calibraciones diferentes para comprobar saturación, sentido invertido y ruido. Para volver al potenciómetro físico, ejecutar local_pot_real y reanudar. Al cambiar de fuente se descartan las muestras del filtro anterior y se requieren cuatro nuevas. El arranque siempre selecciona la fuente física. El usuario confirmó la regulación física y el ajuste30..2000 (123); faltan mediciones ópticas y térmicas.

### Primer ensayo del potenciómetro conectado

1. Cargar **Local_Debug/smarthouse_bridge_local.elf** con el perfil **smarthouse_bridge Local OpenOCD**, según los pasos de carga siguientes. Mantener ambos switches abiertos al arrancar y reanudar con F8.
2. Comprobar OFF de ambos. Cerrar solo J1 y mover lentamente J3 entre extremos. A debe regularse y B permanecer apagado. Repetir con solo J2.
3. Cerrar ambos y recorrer J3: ambos deben regular dentro del MIN/MAX de su propio driver. Abrir uno y comprobar que siga apagado mientras se gira el pote.
4. Abrir ambos, comprobar OFF, pausar y ejecutar local_pot_status y local_status. Esperar simulation_enabled=0, ready=1, conversiones crecientes entre observaciones y timeouts=0. g_p3_adc.phase=4 o5 es habitual durante adquisición;6 indica timeout y espera de reintento.
5. Para calibrar, registrar raw/filtered con el pote quieto en cada extremo, dejando correr la CPU antes de cada lectura. Con el banco en pausa y ambos LED apagados, ajustar g_p3_pot.adc_min y adc_max a los valores medidos (mínimo menor que máximo, dentro de0..4095). Reanudar y repetir. Se puede invertir el sentido con g_p3_pot.reversed=1. Estos ajustes de depurador son volátiles; enviar las capturas para incorporar una calibración documentada.

La adquisición selecciona posición ADC progresiva. No se garantiza brillo lineal con el ángulo del pote ni con códigos DALI. Las rampas internas del driver pueden demorar el asentamiento visual.

## Rampa al encender y fade del driver

El usuario observa que, tras mover el pote al máximo con los LED apagados, al cerrar los switches el brillo sube gradualmente. La aplicación guarda la consigna mientras está apagada y p3_set_output envía el nivel objetivo mediante Direct Arc Power Control. No genera una secuencia incremental de encendido. Ese comando usa el FADE TIME del driver ([Beckhoff](https://infosys.beckhoff.com/content/1033/tcplclib_tc2_dali/142766475.html)). En una lectura anterior de A, fade_time_rate=89/0x59 correspondió a código5, nominal2,828 s; es compatible con la rampa descrita, sin medir su duración actual ni asumir el mismo ajuste en B.

El fade permite una transición visual suave. Puede acortarse mediante configuración del equipo; eso afecta también a las transiciones DAPC solicitadas por el pote. Para alcanzar específicamente MAX LEVEL existe RECALL MAX LEVEL sin fade ([Renesas, comandos DALI](https://www.renesas.com/en/document/apn/rl78i1a-lighting-communications-using-rl78i1a-reception-rev300)), ya usado por los pulsos manuales p3_max0/p3_max1. El control local sigue usando DAPC. La revisión123 incorporó solo calibración. La siguiente revisión124 prepara el fade corto elegido por el usuario, con el procedimiento siguiente.

### Fade corto preparado en Local_Debug (124)

Local_Debug solicita código FADE TIME1, nominal0,707 s ([tabla Beckhoff](https://infosys.beckhoff.com/content/1033/tcplclib_tc2_dali/142757387.html)), después de confirmar OFF y leer el perfil de cada driver. El control del pote sigue usando DAPC; el apagado sigue siendo OFF.

p3_set_fade_time consulta0xA5 y evita escribir si el código ya coincide. Cuando debe cambiarlo, carga DTR0=1 mediante0xA301, comprueba DTR0 con consulta dirigida0x98, envía dos STORE DTR AS FADE TIME0x2E consecutivos a la dirección correspondiente dentro de100 ms y vuelve a consultar0xA5. Comprueba tanto FADE TIME como conservación de FADE RATE. [Comandos Renesas](https://www.renesas.com/en/document/apn/rl78i1a-lighting-communications-using-rl78i1a-reception-rev300), [regla de doble envío Beckhoff](https://infosys.beckhoff.com/content/1033/tcplclib_tc3_dali/12346803211.html). DTR0 es volátil y se carga en todos los equipos del bus; STORE y las consultas se dirigen a un solo driver. Este banco presupone un único maestro.

Es una configuración persistente del driver. La carga nueva puede modificarla al primer arranque con comunicación; volver a un firmware anterior no restaura automáticamente el fade anterior. Para evitar escrituras reiteradas, se hace una sola tentativa de preparación por canal y arranque, y ninguna escritura cuando ya coincide. Ante fallo se intenta recuperar por OFF; posteriormente el canal puede seguir con el fade que tenga, conservando fade_result como diagnóstico. El otro canal continúa su propio control. No se declara aplicado el nuevo fade sin verificar su lectura.

Para el ensayo: cargar Local_Debug con ambos switches abiertos, reanudar y comprobar OFF. Con luz apagada, pausar y ejecutar local_status. En cada canal se espera fade_code=1, fade_attempted=1 y fade_result=1 (P3_OK); el nibble alto de fade_time_rate debe ser1. Si A conserva el rate9 de su lectura anterior, se leerá0x19/25; no asumir el rate de B. fade_before registra el byte previo. Si fade_result no es1, copiar el estado antes de repetir cargas.

Después, reanudar, mover el pote al máximo con ambas luces apagadas, cerrar cada switch y comparar visualmente la transición con la anterior. La duración0,707 s es nominal, no una medición del encendido óptico ni de las demoras de transporte. El usuario confirmó que el funcionamiento mejoró tras el cambio (125); no se recibió lectura final de fade_time_rate ni medición de duración. La calibración30..2000 se conserva.

## Comportamiento implementado

- **Arranque:** cada canal solicita OFF a su driver y comprueba nivel cero antes de leer su perfil. Si el driver aún no está alimentado, reintenta OFF a intervalos de un segundo, sin iniciar luz ni reasignar.
- **Preparación de fade:** código1 por canal en Local_Debug, con lectura previa y verificación; ver procedimiento124.
- **Liberación inicial:** cada canal requiere observar su propio switch abierto al menos 30 ms antes de aceptar un cierre.
- **Cerrado:** solicita el nivel seleccionado por la posición filtrada del potenciómetro en el rango MIN/MAX de su equipo. Antes de recibir ADC válido utiliza 160. El límite de control local es 254.
- **Abierto:** manda OFF y verifica cero. **No hay autoapagado a los dos segundos** en esta aplicación: permanece ON mientras el switch esté cerrado, salvo fallo o parada explícita.
- Antirrebote de **30 ms**, muestreo cada **5 ms** desde SysTick. El tick atiende contactos y adquisición/filtrado ADC; los semibits DALI siguen generados por TIM1/DMA como en P3.
- El bucle principal atiende ambos canales por turno y envía una transacción DALI a la vez. No reenvía ON continuamente mientras el contacto está mantenido. Consulta nivel/status cada segundo cuando no hay cambios. OFF tiene prioridad sobre la limitación de frecuencia de ON.
- Ante fallo de comunicación o fallo de equipo (STATUS bit0): estado observado pasa a desconocido y se intenta recuperar el canal afectado mediante OFF con reintentos espaciados. El otro canal sigue procesando su switch. No vuelve a encender con switch mantenido cerrado: exige una nueva liberación/apertura. OFF es un comando, no un corte físico garantizado si se pierde bus/CPU.
- STATUS bit1 (fallo de lámpara) queda visible en gear_status/history, pero **no bloquea por sí solo** el pedido explícito ON del switch. last_result=OK describe el intercambio; no certifica lámpara sana ni emisión de luz. Si actual=0 mientras requested/sent>0, output_matches=0 conserva la discrepancia. La aplicación no reenvía ON continuamente ni borra el aviso/configuración del driver. Esta es una política explícita del banco corregida en 101, no una conclusión de que el aviso sea falso.

El driver puede encender por su configuración propia al recibir red antes de que la MCU logre enviar OFF; esta aplicación no escribe POWER ON LEVEL ni SYSTEM FAILURE LEVEL. El ensayo de banco usa los drivers individuales **0 y 1**. No implica aceptación térmica continua: empezar con ensayos breves supervisados y registrar temperatura real si se mide.

## Cargar en el proyecto CubeIDE existente

1. Driver y fuente del bus apagados para preparar/cargar. Conservar alimentación MCU y cableado SWD del banco ya ensayado; no agregar fuentes en paralelo.
2. Proyecto **smarthouse_bridge**, carpeta firmware/stm32. Refrescar F5 (cerrar/reabrir el proyecto si no aparece la configuración) y seleccionar **Build Configurations → Set Active → Local_Debug**. No usar Debug/Release (PWM) ni P3_Debug (macros temporizadas).
3. Clean/Build. Imagen: **Local_Debug/smarthouse_bridge_local.elf**. No copiar el proyecto a otra carpeta ni regenerar el .ioc.
4. Se genera un perfil local distinto mediante:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/openocd/configure_profile.ps1 -Configuration Local_Debug
```

Necesita tool_paths.txt ya detectado por el flujo OpenOCD anterior. El perfil generado se llama **smarthouse_bridge Local OpenOCD**, categoría **GDB Hardware Debugging**, localhost:3333. El P3 anterior conserva su perfil/ELF propio. El generador solo crea configuración, no conecta ni programa.

5. Ejecutar un solo servidor tools/openocd/start_openocd.bat y abrir Debug con **smarthouse_bridge Local OpenOCD**. Iniciar esa sesión sí reemplaza la imagen de Flash por Local_Debug. Confirmar matched para .isr_vector y .text; el perfil queda detenido en reset/SystemInit.
6. Dejar los dos switches abiertos. Pulsar **F8 una vez** y dejar la CPU corriendo para leer los contactos. Alimentar el bus y los drivers. Comprobar que ambos LED queden apagados tras el arranque.
7. Cerrar J1 y comprobar que solo A encienda. Mantener J1 cerrado y cerrar J2 para comprobar que encienda B. Abrir J1 y verificar que B siga encendido. Abrir J2 y verificar que se apague. Mantener ambos cerrados más de dos segundos durante el ensayo confirma si el control es sostenido.
8. Con ambos apagados, pausar y copiar las dos secciones de local_status de la macro GDB actualizada.

## Leer estado y detener

**Antes de pausar el debugger, abrir los dos switches y comprobar apagado.** Una pausa de CPU no corta potencia y puede interferir una transacción en curso. Con la aplicación pausada se puede leer:

```gdb
local_status
local_history
```

Para solicitar OFF a los dos drivers y detenerse al finalizar ambas operaciones:

```gdb
local_stop
local_status
```

local_stop se invoca desde pausa, reanuda y termina cuando los dos canales llegan a phase=4 STOPPED. Revisar last_result y actual de cada canal: una parada solicitada no garantiza apagado si el intercambio falla. Para volver a usar el switch después de STOPPED, reiniciar la aplicación con los dos switches abiertos. Al finalizar, apagar driver/fuente del bus antes de manipular conexiones.

| Campo | Significado |
|---|---|
| address | Dirección DALI del canal. 0 es J1 y 1 es J2 |
| phase | 0 START_OFF, 1 PROFILE, 2 WAIT_RELEASE, 3 ACTIVE, 4 STOPPED |
| raw_closed / stable_closed | Contacto leído / contacto con antirrebote; 1 significa cerrado |
| on_level / requested / sent | Código ON configurado / deseado actual / último enviado sin error de comunicación |
| actual | Nivel informado por el driver; **256 significa desconocido** |
| output_matches | 1 si el estado binario observado coincide con el pedido, 0 si no; 256 si desconocido. No compara dimming exacto |
| fade_time_rate | Byte leído por QUERY FADE TIME/FADE RATE; 256 desconocido |
| fade_code / fade_before / fade_result / fade_attempted | Código solicitado / byte previo / resultado de la tentativa / si se realizó; 256 desactiva preparación cuando fade_code es desconocido |
| gear_status | Byte QUERY STATUS; bit4 indica fade en curso, bits0/1 fallo de equipo/lámpara |
| updates / polls / faults | Contadores de cambios enviados, consultas periódicas y fallos |
| history | Últimas ocho observaciones con ms, requested, sent, actual, status y result |

En Local_Debug, g_p3.state permanece **2/BUSY como propiedad exclusiva del bus**, incluso entre intercambios. Eso bloquea las macros manuales del banco para no mezclar escritores; no indica por sí solo una operación atascada. El estado de la aplicación es phase. run_id cuenta operaciones del enlace, no posiciones del switch. Los ms son del reloj MCU y se detienen si se pausa CPU; no son cronómetro externo.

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
