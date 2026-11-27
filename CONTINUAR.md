# Continuidad para el equipo y Codex

> **Borrador del informe — 27/11/2026:** se desarrolla el informe técnico
> en `informe/`, con resumen, matriz de requisitos y resultados,
> puesta en marcha, extractos reales de E07 y anexo de reproducción.
> Las fotos, export ETS, correlación por operación y ensayos faltantes
> quedan identificados al cierre del anexo A. El usuario solicita crear
> un pull request al terminar la revisión del borrador.

> **Revisión documental — 27/11/2026:** checkout actualizado por fast-forward
> a main/origin/main `fedcac0`, después del fetch del usuario. El informe
> contrasta los capítulos 4, 6 y 7 con el código y ADR 0007/0008; el equipo
> confirma **ESP32-WROOM** como puente de la presentación. Se incorporan
> los resultados 156–158 y se separan del trabajo pendiente. Esta revisión
> no abre COM, carga firmware ni realiza ensayos físicos nuevos. Ver
> [informe](informe/README.md) y [regresiones y revisión](tests/results/revision-informe-firmware-20261127.json).

> **Operación y código:** [puesta en marcha autónoma](docs/firmware/knx-virtual-serial.md) y [referencia del firmware, tabla DALI–KNX y propuesta de escenas](docs/firmware/referencia-firmware.md). La propuesta de efectos todavía no está implementada.

> **Avance158 — 26/11/2026:** READY/ERROR/KVT integrados y cargados; usuario confirma switching A/B y ahora dimming mantenido/STOP en ambas. ETS D4 solo ofrece8/16/32/64pasos: se conserva16 sin descarga. Perfil explícito SHB_KNX_VIRTUAL_HOLD_DIMMING=1 (ADR0008), recorrido lógico4s, modo finito disponible con flag0 y probado. En ese ensayo se dejó el puente COM6 abierto, con traza build/ready-kvt/hold-trace.jsonl. [Guía](docs/firmware/knx-virtual-serial.md), [reporte158](tests/results/knx-dimming-mantenido-20261126.json).

> **Avance157 — 26/11/2026:** READY/ERROR y KVT físico implementados bajo ADR0007 y cargados. READY real por1.0.255,55polls iniciales; usuario confirma switching A/B.219tests KNX,32raíz y suites C aprobadas. Dimming visual pendiente: se reciben0D/05 (pasos6,25%,250ms), no recorrido completo; hay que revisar/descargar D4 con paso100%. Puente indefinido activo, COM6 ocupado, epoch1151308536 y traza en build/ready-kvt/dimming-trace.jsonl. [Guía](docs/firmware/knx-virtual-serial.md), [reporte157](tests/results/ready-kvt-integracion-20261126.json).

> **Avance156 — 26/11/2026:** corregida la demora PA3: el escaneo de cuatro pilas en cada vuelta de Task_DALI de prioridad alta se mueve a idle preemptible, una pila cada250ms. Gateway_Debug compilado/cargado/verificado.24consultas físicas correctas con timeout normal250ms, incluyendo reinicio ESP32; serie de20 en82–101ms. Errores RX/TX0, cuatro tareas avanzan, panic0. [Evidencia156](tests/results/pa3-latencia-corregida-20261126.json). Próximo: contrato READY/ERROR y transporte KVT; host KNX sigue cerrado.

> **Avance155 — 26/11/2026:** SWD conecta; .isr_vector/.text de Gateway_Debug matched, reloj8MHz, cuatro tareas avanzando y panic0. PA3 recibe y transmite: tres consultas con ventana temporal2000ms en RAM ESP32 devuelven STM1 en661/677/591ms. La ventana productiva250ms sigue fallando; primer ensayo perdió un byte con error RX cuyo subtipo no se capturó. No se modifica Flash STM32 ni archivos ESP32; se restaura main.py normal. Próximo: perfilar latencia y repetir dos --peer ordinarios. [Evidencia155](tests/results/pa3-swd-latencia-20261126.json).

> **Avance154 — 26/11/2026:** usuario mide≈6Ω en caminos ESP32/J7 y≈1kΩ entre J7.2 y A3, compatible con R20. Eso no demuestra recepción UART. Próximo: conexión SWD temporal (GND/SWDIO/SWCLK, conservando la alimentación propia de la carrier sin agregar3,3/5V ST-Link) para leer g_shb_pa3 y RTOS después de una petición. Preparación física/lectura todavía pendientes. [Evidencia154](tests/results/pa3-resistencias-camino-20261126.json).

> **Avance153 — 26/11/2026:** dos --peer conectados siguen en STM32 timeout. Usuario confirma Gateway_Debug, arranque autónomo/BOOT0=0, alimentación directa de placa sin ST-Link y reinicio. Una captura RAM ESP32 solo recibe el eco propio de ambas solicitudes, sin bytes posteriores; TX/eco local siguen bien. Próximo: verificar con todo apagado cable G27/J7.2 y masa J7.1, y camino J7.2→PA3 por R20≈1kΩ; después SWD temporal si hace falta. [Evidencia153](tests/results/pa3-sin-respuesta-tras-reset-20261126.json). Peer STM32 no validado.

> **Avance152 — 26/11/2026:** archivos de ESP32 COM6 verificados; se confirmó y corrigió un defecto Pin/UART. Pin.OPEN_DRAIN ahora se configura antes de UART para conservar su matriz TX. El usuario aclaró que G27 no estaba aislado en el primer intento; luego confirmó pin libre. Tres pruebas corregidas en RAM y dos --peer normales después de guardar main.py pasan TX/eco local y terminan en STM32 timeout, esperado sin peer.29 tests raíz aprobados. Corrección ya cargada en ESP32, wire/MicroPython conservados. Próximo: reconectar con todo apagado y obtener dos STM32 OK reales. [Evidencia152](tests/results/esp32-uart-ruteo-corregido-20261126.json).

> **Avance151 — 26/11/2026:** ESP32 USB confirmado enCOM6 tras instalar pyserial y liberar el puerto ocupado por Arduino. El primer --peer devuelve E2/causa3 UART echo/TX error; no distingue escritura corta, timeout TX o eco incorrecto. No hay aceptación física de PA3 todavía. Próximo: aislar ESP32 de la línea G27→J7.2 con alimentaciones retiradas y repetir --peer con solo USB ESP32 para separar eco local y peer. [Evidencia151](tests/results/esp32-pa3-primer-intento-20261126.json).

> **Avance150 — 26/11/2026:** usuario confirma el nuevo sentido del pote: horario aumenta brillo. Se da por aceptada esa modificación física, junto al control local autónomo de ambos drivers previamente informado. Próximo: diagnóstico ESP32↔STM32 con dos consultas --peer, DALI apagado y STM32 corriendo sin necesidad de depurador. READY/ERROR/KVT físico y KNX hacia LED siguen pendientes. [Evidencia150](tests/results/pote-sentido-horario-aceptacion-20261126.json).

> **Avance149 — 26/11/2026:** usuario confirma que switching/dimming autónomo funcionó en ambos drivers con Gateway_Debug. Pide invertir el pote porque aumentaba antihorario; se prepara P3_POT_DEFAULT_REVERSED=true para aumentar horario en Gateway_Debug y Local_Debug, manteniendo calibración30..2000. Falta cargar y aceptar físicamente esta inversión; después retomar ESP32/PA3. [Evidencia149](tests/results/pote-sentido-horario-software-20261126.json).

> **Avance148 — 26/11/2026:** usuario informa SystemCoreClock8000000 y dos muestras de iterations con las cuatro en aumento; panic=0 en ambas. Arranque/avance RTOS aceptados para esta comprobación. DALI seguía en ready_mask=0/IO_ERROR con alimentación apagada indicada. El usuario prioriza ahora switching/dimming DALI antes de ESP32. [Evidencia148](tests/results/gateway-reloj-tareas-avance-20261126.json). No atribuir aún prueba DALI energizada ni --peer.

> **Cierre147 — 25/11/2026:** usuario pide guardar el avance y retomar el26/11.
> USB ESP32 confirmado y Gateway_Debug ejecutó las cuatro tareas con panic=0
> después de corregir el perfil NVIC medido de3 bits. No se ejecutó la última
> prueba: segunda lectura de reloj/contadores y enlace físico ESP32↔STM32.
> No considerar probado el cableado ni las consultas --peer. READY/ERROR/KVT
> físico y KNX hacia LED siguen pendientes. [Cierre y pasos para retomar](docs/reports/cierre-sesion-20261125.md).

> **Resultado posterior a146,25/11/2026:** usuario devuelve panic=0 y cuatro
> iterations no nulas {1322,1322,5296,796}, queue_full={0,0,0}, stack libre
> {170,318,264,392} palabras. El bloqueo de prioridad anterior no aparece en
> esta ejecución. DALI ready_mask=0, resultados {4,4}=IO_ERROR y fallos {5,5},
> compatibles con el ensayo indicado sin alimentación DALI. Segunda muestra de
> contadores, reloj tras corrección y peer físico aún pendientes. Ver
> [lectura original](tests/results/gateway-arranque-bus-apagado-20261125.json).

> **Bloqueo de arranque y corrección preparada (146, 25/11/2026):** usuario
> confirma build CubeIDE Gateway_Debug con0 errores y .isr_vector/.text matched.
> Al ejecutar: reloj8MHz, panic=1, iterations={0,0,0,0}; bt apunta a port.c:340.
> Lecturas detenidas ucMaxPriorityValue=0xE0, ucMaxSysCallPriority=0x40 y
> IRQ0 en0xE000E400=0xE0. Se prepara perfil explícito de3 bits para esta placa,
> compartido por FreeRTOS y prioridades IRQ PA3/DALI. Pruebas de software y
> enlace ARM aprobados; nueva carga y arranque físico pendientes. Ver
> [diagnóstico y corrección](docs/firmware/prioridades-nvic.md).

> **Estado del enlace (145, 25/11/2026):** usuario confirma `USB OK` con
> `SHB-ESP32/1;GPIO27;38400;8N1;OD` en su WROOM-32/CP210x COM3 tras la corrección144.
> Gateway_Debug incorpora un peer de diagnóstico PA3, con framing C/Python y
> backend USART2 RX + TIM3/DMA TX open drain probados con dobles. Compilación
> Cortex-M3 comprobada con Clang; build CubeIDE de la laptop y ensayo físico
> pendientes. [Guía PA3](docs/firmware/enlace-pa3.md),
> [evidencia](tests/results/pa3-diagnostico-software-20261125.json).
> READY/ERROR, transporte KVT físico y KNX hacia LED siguen pendientes.

> **Estado actual (141, 24/11/2026):** Gateway_Debug integra cuatro tareas FreeRTOS estáticas, tres colas, ADC y ejecutor DALI con TIM1/DMA y captura TIM2 CH3. J1/PA0 selecciona B1 y J2/PA1 selecciona A0 por inversión física solicitada; Local_Debug comparte el mapping. Núcleo, orquestación y backend aprobados con dobles; builds ARM/CubeIDE y regresiones aprobados. Falta ensayo físico del nuevo target; PA3/ESP32 y READY/ERROR siguen offline. [Guía RTOS](docs/firmware/rtos-principal.md), [ADR0006](docs/decisions/0006-tareas-y-ejecutor-dali.md), [reporte](tests/results/rtos-dali-integracion-software-20261124.json).

**Trabajo actual:** integración normal aceptada158 en ambas luces (ON/OFF, hold y STOP). Para operar el puente en COM6, comprobar el proceso activo y verificar READY antes de abrir otra sesión. Ya no buscar100% en ETS: no está disponible; perfil mantenido explícito de ADR0008, con modo finito alternativo probado. Próxima campaña pendiente: recuperación física ante reset/USB/lease/DALI. No afirmar validación de esos fallos por las pruebas normales. Cambios locales documentados, sin commit/push de este incremento.

**Cierre para sincronizar (142):** [sesión del24/11](docs/reports/cierre-sesion-20261124.md) resume selección local, mapping ETS y la integración RTOS publicada con esta entrega. La base0249502 fue revisada y se reutilizó selectivamente; no fusionarla para reemplazar el trabajo actual. Mapping básico cerrado; transporte PA3/ESP32, contrato READY/ERROR y ensayo del principal siguen pendientes.

Actualizado: **24/11/2026**. Entrega conjunta de los avances126–142 sobre04b8b5e: selección/retención, respuesta rápida con fade corto, mapping ETS A/B, núcleo portable y target Gateway_Debug. Los resultados físicos anteriores y la aceptación de software nueva mantienen su alcance separado. El historial de main identifica el commit de publicación.

> **Estado final del ensayo del12/11 (103):** ON/OFF manual del LED funcionan con placa de reemplazo; dimming exacto 160→159/180→176 sigue pendiente. Nuevo programa **Local_Debug de solo switch J1/PA0**, sin ADC/potenciómetro por última instrucción del usuario: cerrado mantiene ON, abierto OFF, sin temporizador de dos segundos. [Guía de conexión/carga](docs/firmware/control-switch.md), [evidencia software](tests/results/local-switch-software-20261112.json). Primer ensayo físico falló por STATUS=2; corrección 101 permite pedido deliberado ON conservando aviso y bloqueo por bit0/transporte. 61 checks locales y CubeIDE Local_Debug OK; usuario confirma ON/OFF funcional en J1/PA0. No se recibió dump posterior que acredite limpieza de STATUS=2. [Evidencia actual](tests/results/local-switch-lamp-diagnostic-fix-20261112.json). Arrancar con switch abierto; JP1 1–2 usa R1=10 kΩ existente, JP2 abierto. No agregar otro pull-up.

> **Instrumentación pendiente:** usuario informa TP8 sin señal y confirma toma sin tierra de protección para TBS1042 (088). Detener uso de ese scope hasta contar con PE verificada y cable correcto; ausencia de PE no significa entrada aislada. No medir bus con pinza pasiva. No se informó corrección PE ni captura instrumental de reemplazo. La respuesta DALI posterior con otra placa no valida por sí sola el montaje de instrumentación.

> **Antecedente de avería (090–092):** sospecha de U3/U4 no confirmada por componente; trigger previo también fue incorrecto. El usuario reemplazó la placa y recuperó respuesta broadcast. Conservar la placa anterior identificada para diagnóstico posterior; no atribuir qué componente falló ni cómo se dañó sin evidencia.

> **Última comprobación (094):** tras aviso 093, usuario lee P3 WAITING, clock=8 MHz, g_p3_light.version=1, símbolo 0x20000058 y .text matched. Guarda actual coherente: repetir solo OFF sin regrabar y registrar readback/observación. Valores iniciales de off_level no cuentan como apagado observado. Ver avance 095: actuación visible observada, verificación exacta de nivel pendiente.

> **Historial Local_Debug (098–103):** primer intento sin respuesta; se detectó bloqueo de perfil por STATUS=2 y se corrigió la política. Posteriormente usuario confirma ON/OFF funcional en J1/PA0. Su descripción de «estado raro» no tiene causa exacta acreditada; no se declara daño de entrada. Ver [reporte](tests/results/local-switch-01-no-response-20261112.json).

## 1. Leer y sincronizar

1. Leer [instrucciones del repo](AGENTS.md), este archivo y el [cierre de sesión](docs/reports/cierre-sesion-20261111.md).
2. Revisar git status, rama y remoto. Actualizar referencias; si el checkout está limpio y corresponde trabajar en main, git pull --ff-only. Si hay trabajo local, conservarlo y revisar antes de actualizar: no reset --hard, git clean ni descartar preferencias para sincronizar.
3. Para arquitectura, manda [SHBRIDGE V1](docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md) y [ADR 0004](docs/decisions/0004-arquitectura-firmware-v1.md). Antes de hardware/firmware, leer [esquemáticos](docs/hardware/lectura-esquematicos.md), [ADR 0001](docs/decisions/0001-revision-de-trabajo.md) y [verificación inicial](docs/reports/verificacion-inicial.md).
4. Para KNXBridge, leer sus [instrucciones](KNXBridge/AGENTS.md), [contexto maestro](KNXBridge/SmartHomeBridge_Contexto_Completo.md) y [bitácora](KNXBridge/BITACORA.md). La bitácora 028–069 contiene la jornada de banco y su preparación; 068 cierra los ensayos y 069 documenta publicación preparada.

Repositorio de equipo: **manueloyh/Proyecto-Integrador-3**. Esta entrega y el resumen se publican en main por pedido del usuario. Las configuraciones locales, adjuntos de Downloads y el checkout de referencia Obligatorio no se trasladan automáticamente a otra PC. Las fuentes y guías necesarias de P3 sí están en este repo. Publicaciones o cambios futuros deben responder a la tarea autorizada de esa sesión.

## 2. Qué construimos y qué sigue separado

SmartHome Bridge es un prototipo KNX↔DALI con entradas locales. **PC/Python transporta y adapta KNX; STM32 interpreta telegramas, DPT/GAs, arbitraje y mapeo a DALI.** No trasladar esa lógica de aplicación a Python.

| Área | Estado real |
|---|---|
| KNX Virtual/ETS/Python | Transporte KVT/TP implementado, regresión y pruebas manuales RX/TX registradas |
| Firmware V1 | Gateway_Debug compilado: cuatro tareas/ejecutor DALI/ADC, pruebas con dobles; ensayo físico y PA3/ESP32/READY pendientes |
| Banco P3 STM32↔DALI | Direcciones0 y1 verificadas en bus compartido. Control manual para ambos y pulso de máximo configurado |
| Driver A | Quedó en dirección corta **0**, verificado tras los cortes ensayados |
| Driver B / ambos juntos | A=0 y B=1 verificados con ambos conectados, 10/10 por dirección (111). El pulso dirigido a A mantuvo B encendido (112). Control de B confirmado visualmente por el usuario (114) |
| LED / ON-OFF / dimming / térmica | ON/OFF manual y con ambos switches confirmado por usuario (117). Dimming exacto y térmica pendientes |
| Osciloscopio | Usuario aportó captura TX TP7; captura/método DA/RX y corrección PE pendientes de evidencia |

P3 no valida el firmware gateway completo. No fusionar por inferencia origin/firmware/v1-integracion-banco: se revisó en 0249502 durante la jornada, sin fusionarlo. Ese hash es una referencia histórica; consultar su estado remoto antes de trabajar allí.

## 3. KNX y contrato host conservados

- KVT v1: A5 5A, versión 01, TYPE, SEQ, longitud uint16 LE, payload y CRC-16/CCITT-FALSE LE. RX_IND/TX_REQ contienen **KNX TP lógico completo con check byte**, no JSON, booleano ni cEMI entero.
- Implementados: conversión/validación en knx_tp.py, correlación de TX con L_Data.con, parser incremental, límites/resincronización, enlace host en memoria, polling, sesiones/reset y TX ocupado. [README KNX](KNXBridge/README.md).
- HostSession y su compuerta READY optativa funcionan en simulación/composición en memoria. [Guía](KNXBridge/HOST_SESSION.md). **No hay contrato binario READY/ERROR interoperable ni UART física acreditados**: B1 sigue abierto.
- XKNX fijado en 3.20.0; no actualizar APIs/parches sin revisar sus pruebas. Scripts históricos con monkey patches no deben mezclarse en un proceso con el adaptador actual.
- Topología manual conservada: D4 1.0.1, CH4, **0/0/2 orden ON/OFF**, **0/0/3 feedback**. D7 CH2 se desvinculó: que no actuara durante esos ensayos no fue una falla.
- KNX Virtual usa 127.0.0.1:3671, interfaz D20 1.0.255 en el banco documentado. Hubo recuperación de ETS/descargas; conservar proyecto y datos reales, no deducir configuración actual sin revisarla.
- Se registraron RX ON/OFF, ocho tramas sin errores y TX feedback con confirmación positiva/efecto visual D4. L_Data.con es confirmación local de enlace, **no evidencia de actuación DALI**. Ver bitácora 017–027 y KNXBridge/validation/.

## 4. Firmware P3 y herramientas que deben usarse

- Importar **el proyecto CubeIDE existente** firmware/stm32, smarthouse_bridge, sin Copy projects into workspace. Seleccionar **P3_Debug**. Debug/Release conservan el PWM original y no son el banco DALI.
- Fuentes enlazadas en firmware/bench/p3; main en p3_target.c, no en Core/Src/main.c. No regenerar el .ioc para esta utilidad.
- El usuario usa **STM32CubeIDE + OpenOCD externo + GDB Hardware Debugging**. No sustituirlo por otra entrega basada solo en .hex/CubeProgrammer ni crear otro proyecto por defecto.
- tools/openocd/find_cubeide_tools.bat detecta herramientas y genera perfil/rutas locales; start_openocd.bat sí conecta/resetea el target. CubeIDE usa smarthouse_bridge P3 OpenOCD, 127.0.0.1:3333, imagen/símbolos P3_Debug/smarthouse_bridge_p3.elf. Mantener un único servidor.
- El perfil compara .isr_vector/.text: exigir matched. Queda detenido en reset/SystemInit: **F8 una vez para inicializar**, esperar, pausar en reposo y leer p3_status. No asumir que estar en SystemInit equivale a aplicación lista.
- Espera inicial: magic=0x50334431, state=1, command=0, clock_hz=8000000, run_id=0 y errores=0. Después, desde pausa, p3_scan / p3_verify0 / p3_verify1 / p3_assign0 / p3_assign1 **reanudan y paran solos**; no F8 ni Suspend durante BUSY.
- Assign sí modifica dirección persistente: un solo driver físico, resultado DONE/OK y verified=10, luego verificación tras corte. Scan y verify no reasignan. Un centinela o contador de envío no demuestra actuación.
- Firmware configurado C8/64 KiB Flash/20 KiB RAM y HSE 8 MHz. Se leyó device_id=0x10010414, flash_kib=256: no ampliar memoria ni asegurar modelo físico sin identificar marcado/placa.
- ELF ensayado: SHA-256 **22fd045ee2382797333244b426a11a9f04b5d3d879fbe4ac1a1c889413576977**. Se genera localmente; no está en Git. [Guía completa](docs/firmware/banco-p3.md).

## 5. Montaje físico informado y cuidados que afectan al ensayo

- Módulo STM32 colocado en la carrier. Alimentación ensayada: únicamente salida rotulada **3,3 V del ST-Link mini → 3V3**, más GND/SWDIO/SWCLK; el usuario no tenía cable USB-C. No desconectar esa alimentación esperando otra inexistente ni añadir dos fuentes.
- Pinout de la carcasa de ese adaptador: 2 SWDIO, 6 SWCLK, 3/4 GND, 7/8 3,3 V, 9/10 5 V. RST no verificado. No extrapolar pinout/capacidad de corriente de otro ST-Link.
- BOOT0=0/BOOT1=0 para ejecución normal; J5 sin cable, JP7 abierto en el montaje de banco. **TP5–TP6=3,3 V fue medido por el usuario**; capacidad de corriente del adaptador no caracterizada.
- Fuente aislada de 24 V a **J4.2 positivo / J4.1 negativo**. **J6.1 DALI_A → DA+**, **J6.2 DALI_B → DA−** del LCM. El driver tiene su propia entrada de red según etiqueta; los 24 V no sustituyen esa alimentación.
- **GND MCU, GND_DALI y DALI_B separados.** No puentearlos con masas de instrumentos. Osciloscopio del lado MCU: TP7 TX y TP8 RX respecto de TP6; medir el dominio DALI requiere método revisado.
- DIP todos OFF, 350 mA para el banco inicial; no confundir selección de corriente con dirección. LED desconectado, V+/V− protegidos, PUSH/SYN sin uso. Cambiar conexiones solo sin energía.
- La aclaración sobre **110 V en vacío** procede de la ficha LCM-40DA, página 2, fila OPEN CIRCUIT VOLTAGE (max.), para la configuración 350 mA propuesta, y la etiqueta Vmax=110V. **Es máximo especificado, no tensión medida ni un valor constante garantizado en cada estado.** [Ficha oficial](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF#page=2). No conectar/desconectar LED con energía.
- El usuario dispone de dos LEDs Edison y confirmó **24 W**; datos aportados ~700 mA/~35 V. Dos chapas 20×20 cm, 3,1/3,6 mm, TIM y tornillos; separación con tabla corregida a **25 mm**, no 2 mm. No son aceptación térmica ni potencia medidas. Multímetro, osciloscopio y pistola IR disponibles; falta confirmar medición de contacto/Ts y hoja exacta del LED. La IR sobre aluminio brillante no acredita Ts/Tj.

## 6. Ensayos completados el 11/11/2026

[Informe completo y JSON originales](tests/results/P3-UN-DRIVER-20261111.md):

| run_id | Ensayo | Resultado |
|---:|---|---|
| 1 | Scan 64 direcciones | Una respuesta válida en 0, DONE/OK |
| 2 | Verify0 después de corte previo aclarado por usuario | 10/10, sin errores |
| 3 | Verify1 con A en 0 | VERIFY_FAILED esperado, cero respuestas: **negativo aprobado** |
| 4 | Verify0 sin reset tras negativo | 10/10, recuperación aprobada |
| 5 | Assign1 | old_short=0, new_short=1, verified=10 |
| 6 | Verify1 cronometrado | 10/10, unos 10 s externos frente a 9550 ms del firmware |
| 7 | Verify1 después del corte indicado | 10/10, retención en 1 aprobada para ese ensayo |
| 8 | Assign0 | old_short=1, new_short=0, verified=10 |
| 9 | Verify0 después del corte indicado | 10/10, A restaurado en 0 y retenido |
| 10 | Fuente del bus apagada | IO_ERROR esperado a 50 ms, cero respuestas: **negativo aprobado** |
| 11 | Fuente restaurada, sin reset indicado | 10/10 en 0, recuperación aprobada |

Errores RX/DMA finales: cero. No se inventan voltajes de J6, duración instrumental del corte, oscilogramas ni pruebas con dos equipos. Una tanda funcional no certifica endurance ni conformidad IEC.

## 7. Incidencias y correcciones para no retroceder

- Hubo firmware anterior desconocido y perfiles/ELF mezclados, error de ruta de servidor y fallas SWD al arrancar. Se adoptó el flujo GDB genérico del repo Obligatorio, leído como referencia. Preservar full SWJ y la configuración actual; no afirmar que cada incidencia quedó aislada a una única causa.
- WFI se retiró por riesgo de acceso debug en Sleep. Ese cambio por sí solo no resolvió la conexión informada; no presentarlo como arreglo demostrado de todo.
- BOOT0=1/BOOT1=0 permitió recuperación por ROM. Mover shunts solo sin energía. Reset con BOOT0=1 no ejecuta P3; restaurar 0 para ejecución normal. No borrar Flash, retirar RDP o cambiar firmware del adaptador por inferencia.
- **Captura dual CH3/CH4 produjo nueve pares de tiempos idénticos** y BAD_REPLY. El antecedente CCR3==CCR4 estaba en el port_us015 de Obligatorio. P3 usa ahora **TIM2 CH3 único, alternando polaridad en ISR**, con timestamps por hardware y CH4 deshabilitado. No volver a captura dual sin una investigación y pruebas nuevas; no fabricar medios bits para aceptar duplicados.
- RX invertido: PA8 LOW activa TX y HIGH libera bus; PB10 LOW representa bus HIGH. Tiempos nominales y tolerancias constan en la guía, no se confunden con medidas del osciloscopio.
- Una captura vacía inicial no pudo relacionarse al fallo previo porque el usuario informó posible desconexión/reset. Mantener esa incertidumbre.
- Ante fallo, conservar STM32 alimentada/pausada y copiar p3_status, edge_count, overrun y captured **antes** de reset/reflash/otra orden. Array residual no es trama actual si edge_count=0. last_rx=0x100 es centinela, no byte recibido. Frames cuenta solicitudes, no forma de onda emitida.
- Las paradas negativas de 50–55 ms son intencionalmente rápidas; verify normal ronda 9,55 s y assign 20–25 s. La percepción de instantaneidad se contrastó con aproximadamente diez segundos en verify; no se calibró reloj ni se cambió por intuición.

## 8. Pruebas de software y alcance de publicación

Revisión de publicación del23/11: suite KNX final205/205 y grupo de sesión25/25 aprobados. Una ejecución anterior falló en discarded de la prueba de timeout de cola; quedó documentada como intermitencia, sin cambiar código ni aserciones KNX. Revisar ese fixture al iniciar la integración.

Estado histórico del11/11:205 pruebas KNX,18 Python raíz,3008 C portables y57998 del ISR real con registros simulados. El estado actual de firmware es4435 de protocolo/control,58000 captura,113 locales,8488 pote,41 ADC y83 fade;18 Python raíz y comprobación de archivos hardware aprobados. Builds P3 CubeIDE/ARM portable aprobados. Ver [evidencia final](tests/results/p3-cierre-software-20261111.json): en el cierre los binarios nativos previos se reejecutaron con hashes de fuentes coincidentes; una restauración del compilador temporal agotó espacio y se retiró solo esa extracción. No confundir esa incidencia de herramientas con falla del firmware ni borrar archivos del equipo para repetirla.

Perfiles/rutas de herramientas, binarios y preferencias personales no se publican. Cada PC genera su perfil. El checkout de Henry conservó cambios locales de language.settings.xml y stm32cubeide.project.prefs fuera del commit; no deben copiarse a ciegas ni descartarse para actualizar. CI tiene el banco C, pero el cierre no afirmó haber observado su ejecución remota.

## 9. Próximo trabajo acordado — firmware final con KNX

La próxima sesión desarrolla el firmware final, según el cierre del19/11. La lista siguiente conserva antecedentes de banco; los puntos4/5 que figuraban pendientes se completaron funcionalmente con el usuario durante las entradas119–125.

1. **Comunicación con dos drivers (16/11):** A=0 y B=1 detectados y verificados en el bus compartido. [Capturas de verificación](tests/results/p3-two-drivers-verify-20261116.json).
2. **Actuación independiente (16/11):** con ambos conectados, p3_on0 encendió y apagó A mientras B siguió encendido. OFF final de A confirmado por lectura cero. Persistió la diferencia exacta 160→159. El usuario confirmó que el control de B funciona (114). Quedan pendientes los mailboxes de esa prueba. El usuario observó más brillo al energizar que al código 200, que es el tope de banco y está por debajo del máximo DALI de 254. A reportó nivel actual y máximo 254. p3_max0 y p3_max1 prueban el máximo de cada driver en un pulso de dos segundos. [Captura y observación](tests/results/p3-two-drivers-pulse-a-20261116.json).
3. **Compañero:** medir TX/RX con osciloscopio y documentar modelo, referencias y capturas.
4. **LED:** usuario quiso probar órdenes reales de prender/apagar, pero eligió terminar antes los ensayos previstos. Incremento 12/11 implementa OFF y pulso de nivel a 0: seguir guía LED y registrar readback más observación visual. La CPU debe correr para ejecutar OFF; no es corte de seguridad. No fingir que presencia valida luz.
5. **Entradas locales:** Desde141, Local_Debug y Gateway_Debug usan J1/PA0→B=1 y J2/PA1→A=0 por el montaje físico; esa inversión aún no se ensayó en placa. El usuario confirmó el funcionamiento de ambos switches en placa (117). Regulación progresiva de J3 con ADC físico y simulación, calibración de arranque30..2000 y fade corto nominal0,707 s. El usuario confirmó funcionamiento y mejora del fade (125). J1/J2 seleccionan edición; al deseleccionar retienen consigna, incluido OFF. El pote regula y apaga únicamente los equipos seleccionados. Faltan caracterización óptica/térmica y capturas finales de readback. [Montaje y prueba](docs/firmware/control-switch.md).
6. **Gateway V1:** después y según tarea: B1 binario, UART física/retorno y composición con firmware, sin romper el contrato Python/STM32.

El estado físico actual de energización/conexiones debe confirmarse al retomar: se indicó cierre seguro, pero no se recibió confirmación de apagado. El resumen de conversación no autoriza encender, regrabar, reasignar ni publicar trabajo futuro fuera del pedido vigente.

### Ensayo histórico de control local con J1 (103)

Se conserva **J1/PA0**, contacto seco J1.1↔J1.2, JP1 1–2 (R1=10 kΩ existente), JP2 abierto. El usuario retiró la sospecha de daño y confirmó que el LED prende/apaga con el switch en J1. El cambio preparado a J2/PA1 se retiró antes de publicar. No atribuir el «estado raro» del programa a una causa única sin nuevo registro. [Evidencia visual informada](tests/results/local-switch-05-visual-pass-20261112.json).

Firmware: Local_Debug/smarthouse_bridge_local.elf y perfil smarthouse_bridge Local OpenOCD; banco manual separado P3_Debug. Arranque OFF, apertura inicial requerida, antirrebote30 ms, ON160 acotado y OFF al abrir, sin temporizador de dos segundos. Bit1 de STATUS conserva aviso de lámpara sin bloquear por sí solo una solicitud deliberada ON; bit0 de equipo y transporte siguen inhibiendo. last_result=OK no certifica lámpara sana. MIN149/MAX254/FADE89 se leyeron antes; el aviso y las diferencias 160→159/180→176 siguen sin cierre exacto. Sin cambios de fade/NVM/dirección ni gateway V1.

Validación: 4337 comprobaciones de protocolo,57998 de ISR con registros dobles,61 de switch,18 Python raíz,205 KNX y verificación de archivos hardware aprobadas. CubeIDE Local_Debug y P3_Debug compilan sin errores/advertencias; fuentes Debug/Release conservadas. La confirmación física es reporte visual del usuario, sin hash nuevo de imagen cargada ni mailbox posterior. [Cierre](docs/reports/cierre-sesion-20261112.md). Publicación autorizada directamente en main; consultar git log para identificar el commit de entrega, sin rama intermedia ni merge artificial. Preferencias personales del IDE y productos generados se conservan locales.
