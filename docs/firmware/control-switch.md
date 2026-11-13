# Control local de un LED con switch mantenido

Entrega de banco del 12/11/2026. **ON/OFF por switch en J1/PA0 observado y confirmado por el usuario (103). La sospecha de daño fue retirada; se conserva J1. Exactitud de dimming, aviso de lámpara y aceptación térmica siguen pendientes.** Usa la placa de reemplazo con la que el usuario ya encendió/apagó por comandos P3. No es el gateway V1 ni requiere KNX/UART/FreeRTOS.

El usuario restringió esta entrega a **solo switch**. El potenciómetro de 1 kΩ queda para otra etapa: esta imagen no usa ADC; J1 se utiliza únicamente como entrada digital del switch.

## Conexión comprobada en esquema, netlist y PCB

| Elemento | Conexión/configuración |
|---|---|
| Switch mantenido, contacto seco | Entre **J1.1 GND MCU** y **J1.2 IN_RAW1** |
| Pull-up existente | **JP1 pines 1–2**, selecciona **R1=10 kΩ** |
| Otra opción del selector | JP1 2–3 seleccionaría **R2=1 kΩ**; no es la elegida para esta prueba |
| Filtro físico opcional | **JP2 abierto** para esta tanda; C1=1 µF queda desconectado |
| Serie ya montada | R3=1 kΩ entre IN_RAW1 e IN_MCU1 |
| Entrada MCU | **PA0**, pad U1.25 |

**No agregar otra resistencia:** R1 y R2 ya están en la placa. El firmware pone PA0 como entrada digital flotante y usa la resistencia externa seleccionada, sin habilitar un pull-up interno adicional. Guiarse por numeración del conector, no izquierda/derecha: el pin 1 es el que figura como 1 en el PCB/netlist. No cambiar shunts ni conexiones energizados.

```text
J1.1 (GND MCU) ─── switch ─── J1.2 (IN_RAW1 → R3 → PA0)
```

Abierto: el pull-up lleva la entrada a alto. Cerrado: contacto a GND, entrada baja. Si el switch tiene tres patillas, usar su común y uno de los contactos que produzca abierto/cerrado; la otra no interviene. Son contactos secos de baja tensión, no el interruptor de red del driver. No aplicar 24 V/red a J1.

## Comportamiento implementado

- **Arranque:** solicita OFF y exige lectura de nivel cero, luego consulta presencia/límites/fade/status. Si el driver aún no está alimentado, reintenta OFF a intervalos de un segundo, sin iniciar luz ni reasignar.
- **Liberación inicial:** un switch cerrado al arrancar no enciende automáticamente. Abrir al menos 30 ms y después cerrar para iniciar el control.
- **Cerrado:** solicita código DALI **160**, limitado al rango MIN/MAX informado por el equipo y al techo de banco 200. Es el mismo código de la primera prueba de luz, no 160 % ni brillo máximo.
- **Abierto:** manda OFF y verifica cero. **No hay autoapagado a los dos segundos** en esta aplicación: permanece ON mientras el switch esté cerrado, salvo fallo o parada explícita.
- Antirrebote de **30 ms**, muestreo cada **5 ms** desde SysTick. El tick solo lee contacto/filtra; los semibits DALI siguen generados por TIM1/DMA como en P3.
- Un único propietario en primer plano transmite. No reenvía ON continuamente mientras el contacto está mantenido. Consulta nivel/status cada segundo cuando no hay cambios. OFF tiene prioridad sobre la limitación de frecuencia de ON.
- Ante fallo de comunicación o fallo de equipo (STATUS bit0): estado observado pasa a desconocido y se intenta recuperación mediante OFF a ritmo acotado. No vuelve a encender con switch mantenido cerrado: exige una nueva liberación/apertura. OFF es un comando, no un corte físico garantizado si se pierde bus/CPU.
- STATUS bit1 (fallo de lámpara) queda visible en gear_status/history, pero **no bloquea por sí solo** el pedido explícito ON del switch. last_result=OK describe el intercambio; no certifica lámpara sana ni emisión de luz. Si actual=0 mientras requested/sent>0, output_matches=0 conserva la discrepancia. La aplicación no reenvía ON continuamente ni borra el aviso/configuración del driver. Esta es una política explícita del banco corregida en 101, no una conclusión de que el aviso sea falso.

El driver puede encender por su configuración propia al recibir red antes de que la MCU logre enviar OFF; esta aplicación no escribe POWER ON LEVEL ni SYSTEM FAILURE LEVEL. El montaje de banco conserva DIP **350 mA**, LED de 24 W ya montado en chapa con TIM y un único equipo en **dirección 0**. No implica aceptación térmica continua: empezar con ensayos breves supervisados y registrar temperatura real si se mide.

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
6. Dejar switch abierto. Pulsar **F8 una vez** para iniciar la aplicación; esta debe **seguir corriendo** para leer el switch. Después alimentar bus y driver. No usar las macros p3_on0/p3_off0 para este modo.
7. Cerrar el switch para encender y abrir para apagar. Probar primero un ciclo de 3–5 s. Registrar que permanezca ON más de dos segundos y que se apague al abrir. No se declara ese resultado hasta observarlo en placa.

## Leer estado y detener

**Antes de pausar el debugger, abrir el switch y comprobar apagado.** Una pausa de CPU no corta potencia y puede interferir una transacción en curso. Con la aplicación pausada se puede leer:

```gdb
local_status
local_history
```

Para mandar un OFF de parada y detenerse automáticamente en el hook:

```gdb
local_stop
local_status
```

local_stop se invoca desde pausa, reanuda y termina en el hook con phase=4 STOPPED. Revisar last_result y actual: una parada solicitada no garantiza apagado si el intercambio falla. Para volver a usar el switch después de STOPPED, reiniciar la aplicación con el flujo normal y switch abierto. Al finalizar, apagar driver/fuente del bus antes de manipular conexiones.

| Campo | Significado |
|---|---|
| phase | 0 START_OFF, 1 PROFILE, 2 WAIT_RELEASE, 3 ACTIVE, 4 STOPPED |
| raw_closed / stable_closed | Contacto leído / contacto con antirrebote; 1 significa cerrado |
| on_level / requested / sent | Código ON configurado / deseado actual / último enviado sin error de comunicación |
| actual | Nivel informado por el driver; **256 significa desconocido** |
| output_matches | 1 si el estado binario observado coincide con el pedido, 0 si no; 256 si desconocido. No compara dimming exacto |
| fade_time_rate | Byte leído por QUERY FADE TIME/FADE RATE; 256 desconocido |
| gear_status | Byte QUERY STATUS; bit4 indica fade en curso, bits0/1 fallo de equipo/lámpara |
| updates / polls / faults | Contadores de cambios enviados, consultas periódicas y fallos |
| history | Últimas ocho observaciones con ms, requested, sent, actual, status y result |

En Local_Debug, g_p3.state permanece **2/BUSY como propiedad exclusiva del bus**, incluso entre intercambios. Eso bloquea las macros manuales del banco para no mezclar escritores; no indica por sí solo una operación atascada. El estado de la aplicación es phase. run_id cuenta operaciones del enlace, no posiciones del switch. Los ms son del reloj MCU y se detienen si se pausa CPU; no son cronómetro externo.

## Revisión de la discrepancia de dimming

P3 conserva la comparación exacta de sus pulsos: 160→159 y 180→176 siguen registrados como discrepancias. No se amplió tolerancia ni se escribió fade para hacer pasar la prueba.

Se agregó **p3_diagnose0 / p3_driver_status** al banco P3_Debug, que consulta presencia, MIN/MAX, FADE TIME/RATE, ACTUAL LEVEL y STATUS sin cambiar configuración. Local_Debug consulta esos mismos datos al arrancar y guarda evolución temporal de ACTUAL LEVEL/STATUS en history mientras opera. Así se puede comprobar fade y estado observado; no se deduce su causa solo de los valores anteriores.

El control local ON/OFF usa semántica binaria: un readback no cero puede confirmar ON aunque no sea exactamente 160. desired/sent/actual se conservan separados y output_matches muestra si la lectura actual confirma el estado binario. Esta decisión no declara validada la precisión de dimming ni mide luz/corriente.

Referencias técnicas: [Microchip: consultas DALI](https://onlinedocs.microchip.com/oxy/GUID-0CDBB4BA-5972-4F58-98B2-3F0408F3E10B-en-US-1/GUID-DA5EBBA5-6A56-4135-AF78-FB1F780EF475.html), [Beckhoff: estado/variables](https://infosys.beckhoff.com/content/1033/tcplclib_tc2_dali/142757387.html), [esquemáticos](../hardware/lectura-esquematicos.md). V1/KNX, potenciómetro, aceptación térmica y segundo driver quedan fuera de esta entrega.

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


## Resultado final y configuración conservada (103)

El usuario confirma: «Anduvo perfecto el switch, prende y apaga», y aclara que fue con **J1/PA0**, que la entrada estaba bien y que el programa había quedado en un «estado raro». Se conserva esa descripción como observación; no hay un dump posterior que permita diagnosticar exactamente ese estado ni verificar que el aviso de lámpara se haya limpiado. No se registra daño de J1/PA0. El cambio provisional a J2 se retiró de fuentes e instrucciones antes de publicar.

Configuración final: **J1.1 GND MCU ↔ switch ↔ J1.2**, **JP1 1–2/R1=10 kΩ**, **JP2 abierto**, PA0 entrada digital externa. Mismo ELF Local_Debug/smarthouse_bridge_local.elf y perfil smarthouse_bridge Local OpenOCD. P3_Debug mantiene los comandos manuales temporizados. No conectar el switch a J2 con esta imagen.

Lectura de diagnóstico de la entrada final, con CPU pausada:

```gdb
p ((*(unsigned int *)0x40010808) & 1)
```

Abierto/cerrado/abierto esperado1→0→1, ya observado. El éxito visual acredita ON/OFF funcional en ese ensayo; no acredita igualdad exacta de nivel, temperatura, endurance ni gateway KNX completo. Para retomar, arrancar abierto, F8, dejar CPU corriendo y registrar local_status si reaparece un bloqueo; anotar phase, sent/actual, gear_status, faults e historial antes de reiniciar. No forzar banderas por GDB para ocultar el estado.
