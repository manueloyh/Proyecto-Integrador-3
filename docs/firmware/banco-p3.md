# Banco P3 — STM32CubeIDE y drivers DALI

**Actualización del19/11/2026:** se verificaron A=0 y B=1 con ambos conectados. P3_Debug permite OFF, pulsos de nivel y pulsos al MAX LEVEL de cada equipo. Local_Debug usa J1/PA0 para A y J2/PA1 para B, cuyo funcionamiento fue confirmado por el usuario. Las operaciones de asignación conservan su requisito de un solo equipo físico. Los apartados fechados11/11 conservan el contexto de las primeras pruebas. [Estado de continuidad](../../CONTINUAR.md).

Estado al cierre del 11/11/2026: **tanda funcional con un LCM-40DA aprobada; A queda en dirección corta 0 y el LED estuvo desconectado**. Se verificaron scan, negativos, recuperación y asignación 0→1→0 con respuesta tras los cortes informados. [Resultados y límites](../../tests/results/P3-UN-DRIVER-20261111.md) · [Cierre y próximo paso](../reports/cierre-sesion-20261111.md).

**Incremento 12/11/2026:** se agregan OFF y pulsos de nivel para el único driver 0, con readback y apagado posterior. Usuario informa LED montado y conectado, 350 mA; ensayo físico de iluminación pendiente. Seguir [primera prueba con LED](ensayo-led-p3.md) antes de usar las macros nuevas. El montaje sin LED descrito abajo corresponde a la tanda del 11/11.

P3 es una utilidad de banco independiente. No implementa el gateway V1, KNX/UART, entradas locales, FreeRTOS ni UI. No se fusionó la rama firmware/v1-integracion-banco. Las configuraciones Debug/Release originales conservan el ensayo PWM; para DALI usar **P3_Debug**.

**Control con dos switches:** Local_Debug mantiene cada LED encendido mientras su contacto está cerrado. J1 controla A y J2 controla B. [Conexión y operación](control-switch.md).

## Proyecto y fuentes

- Proyecto existente: Software/firmware/stm32, nombre smarthouse_bridge.
- P3_Bench enlaza Software/firmware/bench/p3; su main está en p3_target.c.
- P3_Common enlaza el startup y system originales. No se modifica el vendor ni se regenera el .ioc.
- Target configurado: STM32F103C8, 64 KiB Flash/20 KiB RAM, HSE 8 MHz. El registro leído informó device_id=0x10010414 y flash_kib=256: son datos conservados, sin ampliar linker ni dar por confirmado el marcado/modelo físico.
- Imagen CubeIDE ensayada: P3_Debug/smarthouse_bridge_p3.elf, SHA-256 22fd045ee2382797333244b426a11a9f04b5d3d879fbe4ac1a1c889413576977. Los binarios se generan localmente; no se versionan.

## Cableado y alimentación del banco ensayado

Cambiar conexiones solo con todas las alimentaciones retiradas. El módulo debe estar orientado y alineado en U1. BOOT0=0/BOOT1=0 para arranque normal.

| Conexión | Banco actual |
|---|---|
| Alimentación MCU | Únicamente salida rotulada 3,3 V del ST-Link mini a 3V3, más GND común |
| SWD | Según la etiqueta de ese adaptador: pin 2/SWDIO a PA13/IO; pin 6/SWCLK a PA14/CLK; GND pin 3/4 a GND MCU |
| USB/JP7 | Usuario sin cable USB-C; J5 sin cable y JP7 abierto. No añadir otra alimentación ni conectar 5 V a 3V3 |
| Fuente aislada del bus | +24 V a J4.2; negativo a J4.1/GND_DALI |
| Único driver | J6.1/DALI_A a DA+; J6.2/DALI_B a DA−. Segundo equipo fuera del bus |
| Driver | Entrada propia de red según etiqueta, ya cableada/protegida; PUSH y SYN sin uso; DIP todos OFF, 350 mA |
| Salida LED | LED desconectado durante esta tanda; V+/V− protegidos, sin puntas expuestas y sin unir entre sí o a masa |

TP5 respecto de TP6: el usuario midió 3,3 V. La capacidad de corriente del ST-Link no se caracterizó; este montaje no autoriza alimentar otras cargas desde él. Si se elige USB como fuente alternativa, retirar antes la salida de potencia del ST-Link y revisar J5/JP7; nunca unir fuentes por inferencia.

GND MCU, GND_DALI y DALI_B se conservan separados. ST-Link se conecta únicamente al módulo. Pausar la CPU no corta energía. La salida LED puede alcanzar 110 V en vacío según la ficha: no manipular terminales ni conectar LED con energía; la prueba breve sin carga no acredita operación indefinida ni respuesta idéntica con LED. [Esquemáticos y dominios](../hardware/lectura-esquematicos.md) · [Campaña completa](../../tests/procedures/T-LED-LCM40DA-01.md).

## Abrir y compilar en CubeIDE

1. File → Import → General → Existing Projects into Workspace, raíz Software/firmware/stm32. **No marcar Copy projects into workspace**: rompería los enlaces relativos a P3_Bench.
2. Refrescar F5; cerrar/reabrir el proyecto si no aparece la configuración.
3. Build Configurations → Set Active → **P3_Debug**, después Build Project.
4. Comprobar la salida **P3_Debug/smarthouse_bridge_p3.elf**. Core/Src/main.c del PWM no forma parte de esta configuración.

## OpenOCD externo y GDB Hardware Debugging

Con driver y 24 V apagados:

1. Ejecutar tools/openocd/find_cubeide_tools.bat. Detecta herramientas y genera el perfil local smarthouse_bridge P3 OpenOCD.launch; guarda respaldo del anterior bajo build/ si existía. No conecta hardware.
2. Refrescar CubeIDE. Abrir tools/openocd/start_openocd.bat y dejar una sola instancia: **sí conecta al ST-Link y ejecuta init/reset halt**.
3. Run → Debug Configurations → **GDB Hardware Debugging → smarthouse_bridge P3 OpenOCD**. Imagen y símbolos deben usar el ELF P3_Debug, conexión 127.0.0.1:3333 y el GDB detectado.
4. Iniciar Debug **graba P3 y reemplaza la imagen anterior**. Conservar el proyecto/binario previo si se necesita restaurarlo; no retirar protecciones ni borrar por una falla de conexión.
5. Exigir matched para .isr_vector y .text. Se pueden repetir en Debugger Console:

```gdb
compare-sections .isr_vector
compare-sections .text
```

No comparar .data/.bss de RAM como si ya estuvieran inicializadas. El perfil queda detenido tras reset, normalmente en Reset_Handler/SystemInit. **F8**, esperar un segundo, luego **Suspend/Pausa** y ejecutar:

```gdb
p3_status
```

Esperado inicialmente: magic=0x50334431, version=1, state=1, result=0, command=0, clock_hz=8000000, frames=run_id=0 y errores=0. El reloj publicado es configuración/cálculo, no medición externa. Usar Expressions con CPU pausada; Live Expressions puede no estar disponible en este perfil genérico.

## Ejecutar una operación

Primero dejar P3 inicializado y pausado en reposo, como arriba. Energizar después la fuente del bus y los drivers del ensayo. Esperar el arranque. **No pulsar F8 otra vez para enviar una orden**: las macros colocan un breakpoint temporal en p3_operation_finished, publican la orden y reanudan automáticamente.

| Macro GDB | Operación |
|---|---|
| p3_status | Leer mailbox, no transmitir |
| p3_scan | Consultar direcciones 0–63 sin cambiarlas |
| p3_probe | Una consulta de presencia broadcast de solo lectura; único equipo físico, nuevo ELF requerido |
| p3_diagnose0 / p3_driver_status | Consultas de límites/fade/estado/nivel de 0 y lectura de diagnóstico, sin configuración persistente |
| p3_assign0 / p3_assign1 | Cambiar deliberadamente la dirección del único equipo y verificarla |
| p3_verify0 / p3_verify1 | Diez consultas de presencia a 0 o 1, sin reasignar |
| p3_off0 | OFF al equipo 0 y lectura de nivel cero |
| p3_on0 / p3_level0 N | Pulso de unos 2 s al código 160 / N (1–200), seguido de OFF; seguir guía LED |
| p3_off1 | OFF al equipo 1 y lectura de nivel cero |
| p3_on1 / p3_level1 N | Pulso de unos 2 s al equipo 1 con código 160 / N (1–200), seguido de OFF |
| p3_max0 / p3_max1 | Pulso de 2 s al MAX LEVEL del driver elegido, con OFF automático |
| p3_light_status | Diagnóstico separado de la última orden de iluminación |

Esperar la parada automática; **no pausar ni avanzar paso a paso durante BUSY/state=2**. Después leer p3_status. Estados: 0 BOOT, 1 WAITING, 2 BUSY, 3 DONE, 4 FAILED, 5 CLOCK_FAULT. Resultados: 0 NOT_RUN, 1 OK, 2 NO_REPLY, 3 BAD_REPLY, 4 IO_ERROR, 5 DEADLINE, 6 VERIFY_FAILED, 7 MULTIPLE, 8 BAD_COMMAND.

Scan tarda aproximadamente 3,5 s; verify diez consultas, unos 9,55 s; assign, unos 20–25 s. Son expectativas de esta configuración. El usuario midió unos diez segundos en verify1, coherentes con el total, sin calibrar el reloj. Un negativo puede terminar a 50–55 ms y ser correcto.

Si la macro no está definida, con CPU detenida:

```gdb
source ../bench/p3/p3.gdb
```

Las macros admiten estados inactivos 1/3/4 con command=0, firma y reloj válidos. No reintentan ni reasignan automáticamente. new_short solo indica escritura intentada; exigir DONE/OK y verified=10. En assign, present_lo/hi y old_short reflejan el scan previo, no un mapa posterior. En verify, esas máscaras quedan cero y old_short/new_short quedan en el centinela 0x100.

## Retomar con el segundo driver

A queda en 0; no se necesita reasignarlo. Con todo apagado, separar A y conectar solamente B. Cargar/iniciar P3, comprobar espera, energizar bus y B, y comenzar por **p3_scan**. No asumir que B esté sin dirección ni que tenga 1.

Si B ya responde en 1, verificar con p3_verify1 y tras un corte. Si necesita cambiarse, p3_assign1, verificar DONE/OK/verified=10 y repetir p3_verify1 después del corte de driver y bus, conservando MCU y depurador. En esta campaña se indicó 30 s apagado sin tocar cables; ese intervalo no garantiza descarga segura para manipular bornes. Etiquetar B solo después de contrastar el resultado. Unir ambos únicamente después de verificar individualmente A=0/B=1; la prueba conjunta sigue pendiente.

## Conservar evidencia y diagnosticar

Ante un resultado inesperado, antes de resetear, regrabar, cortar MCU o repetir la orden, copiar:

```gdb
p3_status
p edge_count
p overrun
p captured
```

edge_count indica cuántos elementos pertenecen a la **última ventana**. El array conserva contenido anterior al reiniciar el contador: count=0 con datos residuales no es una nueva trama. last_rx=0x100 es centinela, no un byte cero. frames cuenta solicitudes al transporte, no acredita una forma de onda emitida. Un scan sin respuestas tampoco prueba ausencia física.

La captura dual produjo pares CCR3/CCR4 iguales, como el antecedente del driver us015 en Obligatorio. RX ahora usa exclusivamente TIM2 CH3/TI3 en PB10, alternando polaridad en ISR y conservando timestamps de hardware. CH4 está deshabilitado; al abrir RX se limpia SR/pending y se rearma desde el nivel actual. No se relajaron tolerancias para aceptar duplicados. [Comparación de arranque](comparacion-arranque-obligatorio.md) y [evidencia de la corrección](../../tests/results/p3-capture-sequential-20261111.json).

TIM1_UP/DMA1_CH5 genera TX normal de 38 transferencias, semibit configurado 417 us y final PA8 HIGH. Los timers/DMA siguen durante un halt: una pausa no es parada de seguridad. RX trabaja con una envolvente exploratoria de primer flanco 1–11 ms, cierre 24 ms y semibits 333–500 us; no es certificación IEC. La ISR debe rearmar antes del próximo flanco, con latencia todavía no medida con instrumento. Deadline lógico 120 s más un cleanup acotado, no garantía de tiempo de pared si MCU/reloj se detienen.

Full SWJ y ausencia de WFI están en la imagen ensayada. Hubo fallas de conexión e intermitencia al insertar el módulo: no se atribuyen todas a una causa física demostrada. Si vuelve a fallar, revisar alimentación/contactos y salida exacta antes de modificar el código. La recuperación histórica por BOOT0=1/BOOT1=0 se hizo sin energía al mover jumpers; permite conectar por ROM sin borrar Flash. Un reset con BOOT0=1 no ejecuta P3: restaurar BOOT0=0 sin energía antes del arranque normal. No usar RST del mini-ST-Link sin verificar su función, ni desproteger RDP/falsear IDs/actualizar el adaptador por inferencia.

## Reproducir comprobaciones de software

```powershell
python -B -m unittest discover -s tests/unit -q
python -B tools/test_p3.py --cc $env:HOST_CC
python -B tools/build_p3.py --arm-bin $env:ARM_GCC_BIN
python -B tools/check_p3_cubeide.py --ide $env:CUBEIDE_CLI
```

Definir esas variables con las herramientas locales. Para Zig, agregar --cc-arg cc. No se instalan compiladores ni se conecta hardware al ejecutar estos bancos. Pruebas: 3008 comprobaciones portables, 57998 del ISR real con registros dobles y 18 Python raíz. KNX conserva 205 pruebas. Los registros dobles no simulan señal analógica, latencia ni todos los efectos del periférico. Los reportes históricos conservan sus hashes y conteos; [último informe físico](../../tests/results/P3-UN-DRIVER-20261111.md).

Pendientes: segundo LCM, osciloscopio a cargo del compañero, identificación física MCU/MPN, LED/ON-OFF/dimming y aceptación térmica. Órdenes de iluminación incorporadas el 12/11; validación física pendiente en la guía LED. El cierre actual no valida firmware V1 productivo, UART/B1, KNX→DALI completo ni resistencia de memoria/endurance.


Aclaración registrada al retomar el 12/11: los 110 V proceden de OPEN CIRCUIT VOLTAGE (max.) de la ficha LCM-40DA, página 2, para 350 mA, y de la etiqueta Vmax=110V. Es un máximo especificado; no se midieron 110 V en este banco ni se asegura ese valor constante en cada estado. [Fuente oficial](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF#page=2). [Resumen para otra sesión](../../CONTINUAR.md).
