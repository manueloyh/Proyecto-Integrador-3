# SHBRIDGE V1 — Arquitectura de sistema y contrato de implementación STM32

> Estado158: READY/KVT y control normal de ambas luces aceptados. [ADR0008](../decisions/0008-dimming-mantenido-knx-virtual.md) define el modo mantenido explícito para el demo; ETS sigue16pasos. La propuesta157 de100% en ETS fue descartada al inspeccionar opciones reales. Ver reporte158.

> Actualización157: B1 se concreta en [ADR0007](../decisions/0007-ready-error-kvt-pa3.md), perfil READY/ERROR y KVT sobre PA3. Los payloads y límites de ese ADR prevalecen sobre la reserva histórica de este documento. Switching físico A/B probado; dimming completo ETS100% pendiente.

> Actualización141 (24/11/2026): [ADR0006](../decisions/0006-tareas-y-ejecutor-dali.md) y [guía RTOS](../firmware/rtos-principal.md) describen el target compilado de cuatro tareas, ejecutor DALI y asignación física J1→B/J2→A. El esquema histórico de TOGGLE/bandas/pines no reemplaza esas decisiones. PA3/ESP32 y READY/ERROR siguen pendientes.
Revisión A · 2026-11-09 · Base de código: `main` / `130f46f`.

> Actualización adoptada del23/11/2026: [ADR 0005](../decisions/0005-control-local-por-seleccion.md) gobierna las entradas locales. J1/PA0 selecciona edición de A, J2/PA1 selecciona B y J3/PA4 regula/apaga los seleccionados; deseleccionar conserva la consigna y reseleccionar adopta el pote actual. Sustituye las reglas locales históricas de TOGGLE, aplicación global y bandas de los apartados4,9 y10. La integración de prioridad/feedback KNX progresivo debe cerrarse antes de implementar las partes afectadas; no reutilizar LEVEL_OUTSIDE_BANDS para niveles locales progresivos válidos.

> Continuidad del19/11/2026: el usuario acuerda desarrollar el firmware final en la próxima sesión. Leer antes el [cierre de banco](../reports/cierre-sesion-20261119.md): las entradas actuales son J1/PA0 y J2/PA1 como switches y J3/PA4 como ADC, con dimming progresivo y fade corto. Estos datos difieren del diseño histórico de pines/bandas/alcance de esta revisión A. Reconciliar y versionar esa arquitectura antes de implementarla; el banco no acredita el gateway final ni UART/READY.

**Documento de entrega para implementar el firmware.** Consolida el alcance de dos equipos DALI del prompt maestro y la interfaz Python existente. Las decisiones marcadas **diseño** son requisitos de la futura implementación, no funcionalidades ya compiladas, cargadas o medidas. Las tablas de configuración y los bloqueos de integración se completan con datos reales, nunca con direcciones supuestas.

## 1. Alcance, precedencia y estado real

La cadena de aplicación es `KNX Virtual ↔ KNXnet/IP ↔ Python ↔ KVT/UART ↔ STM32 ↔ PHY DALI ↔ dos equipos DALI`, más dos interruptores y una entrada analógica locales. Un único controlador usa un único bus DALI. Los dos equipos comerciales deben estar previamente comisionados, con direcciones cortas diferentes. V1 incluye ON/OFF, tres bandas de brillo, consulta física y feedback de estado/validez por equipo.

Quedan fuera de V1: KNX TP1 físico, commissioning DALI, escenas, grupos, configuración de fade, segundo bus, sensor de luz, modo automático, segundo potenciómetro, servidores web y órdenes desde una UI de PC. Una UI futura solo visualiza estado observado y diagnóstico.

| Capa | Presente al entregar este documento | Pendiente |
|---|---|---|
| PC/Python | KVT v1, parser incremental, TP/cEMI, RX/TX, asociación de confirmación, enlace en memoria y sesión lógica READY optativa | UART física y payloads binarios READY/ERROR de integración |
| Banco KNX Virtual | RX ON/OFF a 0/0/2; TX feedback ON/OFF a 0/0/3 con TX_CON positivo; D4 observado y Tracer ON | Integración con STM32 y DALI; Tracer OFF no capturado |
| RX repetido | Captura aportada de ocho indicaciones, SEQ 00–07, contadores 8/0/0/0 y cierre | No mide tasa, latencia, carga ni pérdidas anteriores al adaptador |
| STM32 del repo | Proyecto C8, HAL y prueba PWM PA8/TIM1; build inicial registrado | FreeRTOS, entradas, host, KNX, Gateway y protocolo/PHY DALI completos |
| Hardware | Revisión seleccionada en ADR 0001 y conectividad documental contrastada | Identificación de montaje, calibración, temporización y ensayos físicos |

Los ensayos virtuales anteriores fueron ejecutados por el usuario; no se presentan como ensayos de hardware. La suite de base importada tenía 154 pruebas. La ampliación ON/OFF pasó 156 y la sesión lógica compuesta elevó la suite a 205 pruebas aprobadas. El commit documental b805659 no incluía esos cambios de código/logs; su publicación posterior incorpora fuentes, pruebas y evidencia en KNXBridge. El documento sigue siendo autosuficiente como contrato de diseño.

Precedencia: este documento y ADR 0004 gobiernan la arquitectura V1 de aplicación; la lectura de esquemáticos gobierna conectividad; el código y vectores comprobados gobiernan KVT ya implementado. La antigua arquitectura de un equipo/otras tareas queda superada. Los documentos históricos se conservan. Ningún texto convierte una propiedad no medida en una verificación física.

## 2. Responsabilidades y dependencias

```mermaid
flowchart LR
  KV[KNX Virtual] <--> PY[Python: transporte y adaptacion]
  PY <-->|KVT sobre UART| KT[Task_KNX]
  KT <-->|eventos logicos| GW[Task_Gateway]
  IN[Task_Inputs] --> GW
  GW <-->|solicitudes y resultados| DA[Task_DALI]
  DA <--> PHY[DALIPhy: timers e ISR]
  PHY <--> BUS[Un bus y dos equipos DALI]
```

- **Python:** conexión KNX/IP, TP/cEMI, framing KVT, transporte serial futuro, control de sesión host y registro. No interpreta GA/DPT para decidir acciones DALI.
- **KNXProtocol/KNXMapping:** validan TP y APCI, interpretan DPT, resuelven GA → `{slave_id, operación, valor}` y construyen TP de retorno. Corren en Task_KNX.
- **Gateway:** único dueño del estado y arbitraje. Desconoce GAs, buffers UART, registros GPIO y Manchester.
- **Inputs:** adquisición y tratamiento físico; entrega cambios estables, no comandos DALI.
- **DALIManager:** único dueño de las transacciones del bus, planificación, verificación y recuperación.
- **DALIProtocol:** codificación de direcciones/comandos y decodificación de respuestas; sin HAL ni RTOS.
- **DALIPhy:** transmisión temporizada y recepción de flancos; no interpreta KNX ni políticas de brillo.

Las capas puras no incluyen headers HAL/FreeRTOS. Los drivers no llaman directamente al mapping. Los eventos de ISR terminan en su propietario y no mutan el estado de Gateway.

## 3. Organización de firmware a implementar

Mantener el proyecto existente en `Software/firmware/stm32/`. El árbol siguiente es un destino de diseño, no un inventario de archivos ya creados:

```text
Core/                       # CubeMX, callbacks minimos, startup y handlers
App/Config/                 # BoardConfig, GatewayConfig, tiempos y mapping
App/Tasks/                  # Task_DALI, Task_Gateway, Task_Inputs, Task_KNX
App/Domain/                 # Gateway, BrightnessPolicy, InputProcessing, State
App/Protocol/               # KVTProtocol, KNXProtocol, KNXMapping, DALIProtocol
App/Services/               # DALIManager, HostSession, Diagnostics
App/Drivers/                # DALIPhy, UARTTransport, AnalogInput, DigitalInput
Tests/                      # pruebas host de capas puras y dobles de drivers
```

`main.c` inicializa hardware seguro y crea objetos estáticos; no contiene la lógica del gateway. Regenerar CubeMX solo tras revisar el diff; preservar secciones de usuario y la referencia de la prueba PA8 en Git. No copiar productos `Debug/`, ELF o rutas de una máquina al código compartido.

## 4. Plataforma y recursos físicos

Objetivo: STM32F103C8T6, presupuesto máximo 64 KiB Flash / 20 KiB SRAM. Identificar el MCU instalado antes de asumir variantes con más memoria. Esquema/PCB de trabajo: ADR 0001; ninguna decisión de este documento modifica pistas, Gerbers o BOM.

| Función | Recurso de diseño | Restricción |
|---|---|---|
| Interruptor 1 | PA0, entrada digital | Contacto seco, configuración JP1 y pull-up real |
| Entrada de brillo | PA1 / ADC1_IN1 | Canal 2/JP3; calibrar conexión y extremos |
| Interruptor 2 | PA4, entrada digital | Contacto seco, JP5; sin pull-up interno por inferencia |
| DALI TX | PA8 / TIM1_CH1 Output Compare | Activo LOW; reposo HIGH; arranque sin pulso bajo |
| DALI RX | PB10 / TIM2_CH3, remap parcial `TIM2_REMAP=10` | Bus HIGH produce GPIO LOW; normalizar inversión |
| Host RX | PA3 / USART2_RX / DMA1_Channel6 | J7.2 vía R20; J7.1 es GND MCU |
| Host TX | PA2 / USART2_TX / DMA1_Channel7 | Sin conexión funcional a J7 en la carrier |
| Tick HAL | TIM4 | Separado de SysTick/FreeRTOS |
| Debug | SWD PA13/PA14 | Conservar; USART1 PA9/PA10 solo opcional |

Diseño UART: 115200 bps, 8N1, lógica 3,3 V, sin RTS/CTS. PA2 debe llegar al RX del adaptador mediante una conexión de laboratorio identificada y revisada; el documento no afirma que exista ni autoriza una modificación física automática. J5 solo alimenta, no crea datos USB.

La entrada analógica real documentada es un **reóstato a masa con pull-up de 1 kΩ**, no una bornera convencional de potenciómetro de tres hilos. Modelar `adc_min`, `adc_max`, sentido y conversión monotónica a porcentaje; rechazar calibración degenerada. No tratar resistencia→ADC como lineal. La denominación POT se usa para la función de control, no para afirmar el montaje.

Mantener separados `GND MCU`, `GND_DALI` y `DALI_B`. Este último retorna por el limitador. Coordinar JP7 y fuentes de 5 V según el procedimiento de hardware. Las polaridades proceden del esquema y deben observarse en banco antes de habilitar una prueba DALI real.

## 5. Relojes, temporización e interrupciones

Diseño inicial sujeto a comprobar el oscilador montado: HSE 8 MHz × PLL9 → SYSCLK/HCLK 72 MHz; APB1 36 MHz, APB2 72 MHz; clocks efectivos TIM1/TIM2 72 MHz; ADC 12 MHz. Si HSE falla, mantener PA8 liberado, registrar fallo y no temporizar DALI con constantes de 72 MHz sobre HSI. El firmware actual usa HSI sin PLL: no reutilizar sus prescalers como si ya tuviera este árbol.

TIM1/TIM2: PSC=71 para 1 µs por cuenta. Planificar fechas absolutas de flancos y compensar la fracción de 416,67 µs; no acumular el redondeo de cada medio bit. Un contador de 16 bits a 1 MHz requiere aritmética modular y deadlines cortos/contador extendido; no asumir que TIM2 del F103 es de 32 bits. Acordar wrap, compare retrasado y captura sobre overflow en pruebas.

Decodificar ambos flancos de PB10 mediante captura CH3/CH4 directa/indirecta o mecanismo equivalente comprobado en RM0008; no asumir soporte both-edge de otra familia. Solo habilitar los canales realmente configurados. No usar DMA DALI en este perfil inicial: DMA6/7 pertenecen a USART2.

Configuración inicial de diseño: `configPRIO_BITS=4`, grupo de prioridad de cuatro bits de preempción, `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5`. Números NVIC menores tienen mayor urgencia; son una escala distinta de las prioridades de tareas.

| IRQ | Prioridad NVIC inicial |
|---|---:|
| TIM1_CC | 5 |
| TIM2 | 6 |
| USART2 | 7 |
| DMA1_Channel6 / Channel7 | 8 / 9 |
| TIM4 | 14 |
| SysTick / PendSV | 15 |

Toda ISR que llame `FromISR` debe cumplir el umbral del port Cortex-M3 y ejecutar `portYIELD_FROM_ISR` cuando corresponda. ISR acotadas: capturar timestamp/estado, avanzar compare, publicar finalización o notificar disponibilidad. Sin `printf`, heap, parsing KNX, espera activa ni `HAL_Delay`. No generar semibits con tick RTOS o `vTaskDelay`.

La configuración se contrasta con [RM0008](https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf) y el [port FreeRTOS Cortex-M](https://www.freertos.org/Documentation/02-Kernel/03-Supported-devices/04-Demos/ARM-Cortex/RTOS-Cortex-M3-M4). Prioridades y latencias son diseño; verificar jitter y secciones críticas con el build real.

## 6. FreeRTOS, propiedad y eventos

Exactamente cuatro tareas de aplicación, creadas estáticamente:

| Tarea | Prioridad relativa | Stack inicial en bytes | Disparo / propiedad |
|---|---:|---:|---|
| Task_DALI | 3 | 1536 | Eventos y deadlines; bus/driver DALI |
| Task_Gateway | 3 | 1024 | Eventos y deadlines; estado de ambos equipos |
| Task_Inputs | 2 | 768 | Cada 20 ms con `vTaskDelayUntil`; entradas |
| Task_KNX | 1 | 1536 | UART/eventos y polling acotado; framing y KNX |

Total de stacks de aplicación: 4864 B. Idle y sus estructuras son adicionales. Desactivar software timers si no se requieren; si se habilitan, presupuestar tarea/cola/stack antes de aceptarlo. Usar `xTaskCreateStatic`, `xQueueCreateStatic`, `configSUPPORT_STATIC_ALLOCATION`, memoria de Idle provista por la aplicación, asserts y detección de stack overflow. Las tareas de igual prioridad deben bloquearse al agotar trabajo. No reservar una quinta tarea para debug/UART.

| Cola estática | Elementos | Productores → consumidor | Contenido |
|---|---:|---|---|
| qGatewayEvents | 24 | Inputs, KNX, DALI → Gateway | Comandos lógicos, consultas, resultados/init |
| qDaliEvents | 16 | Gateway y driver → DALI | Solicitudes y TX_COMPLETE/RX_COMPLETE/ERROR |
| qKNXEvents | 16 | Gateway/control → KNX | Publicaciones lógicas, respuestas y diagnóstico |

Una sola `qDaliEvents`; el array de pendientes por equipo es estado interno de DALIManager, no un segundo mailbox/cola. DMA RX usa una notificación coalescida y cursores, no un evento por byte. No encolar flancos individuales en qDaliEvents: la ISR los procesa/almacena en el driver y publica solo finalización/error de trama.

Cada cola tiene su propio tipo pequeño con etiqueta y `union`; campos de ancho fijo, sin estructura universal de frame grande. Datos pequeños por valor; buffers grandes en slots estáticos con ciclo de vida `FREE → PRODUCER → QUEUED → CONSUMER/DMA → FREE`. Prohibido referenciar stack local o memoria RX aún mutable por DMA. Gateway es el único escritor de `SlaveState`; snapshots a otras tareas se copian por valor.

Admisión de diseño: máximo cuatro solicitudes Gateway simultáneamente residentes en qDaliEvents, dejando doce posiciones para eventos críticos. Como máximo una actuación pendiente por equipo y una consulta comprometida por equipo; la operación activa vive fuera de la cola. Devolver créditos al desencolar; Gateway conserva/coalesce la última intención cuando aún no hay crédito. Una nueva revisión solo llega a DALIManager mediante eventos admitidos; no leer un estado de Gateway compartido sin sincronización.

qGatewayEvents limita créditos por productor: Inputs 4, KNX 8, resultados DALI 8 y control/init 4; total 24. Devolver crédito al consumir. Un TOGGLE estable se entrega una sola vez y nunca se pierde silenciosamente: al agotar su presupuesto, reintento acotado manteniendo orden; si no se puede conservar, latchear `INPUT_EVENT_LOSS`, invalidar la continuidad y exigir recuperación explícita, sin inventar paridad de cambios. No convertir cola llena antes de transmitir en fallo físico DALI.

qKNXEvents reserva ocho posiciones a respuestas/control y ocho a feedback normal. Coalescer publicaciones todavía no comprometidas mediante snapshots/bitmask por equipo; conservar orden de respuestas aceptadas. Un único escritor UART y una única TX KNX pendiente. Si se pierde un evento crítico del driver, latchear fault fuera de la cola, liberar PA8, invalidar la operación y recuperar; nunca declarar VERIFIED por ausencia del evento. Fault y notificaciones son estado/notificaciones RTOS, no colas adicionales.

## 7. Modelo de estado y contratos internos

IDs internos de aplicación: `SLAVE_1=0`, `SLAVE_2=1`; `SLAVE_ALL=0xFF` solo para eventos POT/globales. No equivalen a direcciones DALI. Revisiones e IDs de operación son `uint32_t`; compararlos por igualdad con el contexto activo y no reutilizarlos mientras exista una operación con ese ID. Limpiar contexto al reset; probar wrap con valores cercanos a UINT32_MAX.

Por equipo, Gateway conserva:

```text
SlaveState
  desired_on: bool
  desired_percent: uint8       # 1..100; extremo POT normalizado a LOW
  desired_band: LOW|MED|HIGH
  target_dali_level: uint8     # nivel efectivo si ON, 0 si OFF
  last_brightness_source: KNX|PHYSICAL
  physical_target_revision: uint32
  observed_on, observed_level, on_valid, level_valid
  observed_revision, observed_timestamp_ms
  operation_state: IDLE|PENDING|VERIFIED|FAILED|SUPERSEDED
  last_reason, active_operation_id
```

La vigencia observada es distinta del valor almacenado. Conservar un dato histórico para diagnóstico no permite publicarlo como actual verificado. Una orden nueva puede invalidar vigencia sin borrar el dato. `FAILED` puede incluir observación válida contradictoria: pedido ON y observado OFF → `on_valid=true`, `observed_on=false`, resultado FAILED. Un timeout numérico produce dato desconocido, nunca OFF inventado.

Contratos lógicos entre capas (estructuras serializadas explícitamente; no copiar structs C a UART):

| Mensaje | Campos relevantes | Productor → consumidor |
|---|---|---|
| TOGGLE | slave_id | Inputs → Gateway |
| POT_CHANGED | porcentaje filtrado, banda estabilizada | Inputs → Gateway, evento global único |
| KNX_SET_ONOFF | slave_id, bool | KNXMapping → Gateway |
| KNX_SET_BRIGHTNESS | slave_id, porcentaje 1..100 | KNXMapping → Gateway |
| KNX_GET_STATE | slave_id, query_id, objeto solicitado | KNXMapping → Gateway |
| DALI_ACTUATE | slave_id, revisión, operation_id, ON/OFF/nivel | Gateway → DALIManager |
| DALI_GET_STATE | slave_id, query_id, deadline | Gateway → DALIManager |
| DALI_RESULT | revisión/id, VERIFIED/FAILED/SUPERSEDED, observaciones y validez, reason | DALIManager → Gateway |
| INIT_RESULT | slave_id, intento terminado/fallido, reason | DALIManager → Gateway |
| KNX_PUBLISH | snapshot lógico y objetos/consulta comprometidos | Gateway → KNXMapping |

`operation_id` identifica una operación; una revisión del objetivo puede requerir varias transacciones DALI. GET_STATE tiene un ID independiente y no incrementa revisión de actuación. Conservar contexto de consulta en Task_KNX para conocer GA y APCI de respuesta; Gateway solo conoce IDs y función lógica.

## 8. Arranque y READY

1. Antes de arrancar timers, mantener PA8 HIGH/liberado. Inicializar reloj, GPIO y diagnóstico.
2. Crear buffers, tareas y colas estáticos; habilitar captura/DMA una vez disponibles sus propietarios.
3. Inputs obtiene tres muestras digitales iguales y cuatro muestras ADC; no genera TOGGLE por las posiciones iniciales.
4. Gateway inicializa ambos `desired_on=false`, brillo desde promedio inicial POT y fuente PHYSICAL; observados inválidos.
5. DALIManager intenta OFF individual para cada equipo configurado, secuencialmente, con límite por intento. Un fallo no impide intentar el otro.
6. Marcar INITIALIZING → READY cuando ambas inicializaciones terminaron con éxito de TX o fallo registrado. INIT_OFF no espera consultas de verificación para habilitar READY.

READY indica fin de inicialización acotada, no prueba de que los equipos estén apagados, de que el bus esté sano o de que haya enlace KNX. Estado de cada intento y fallos se conservan por separado. Si falta dirección corta o calibración imprescindible, registrar configuración inválida; no transmitir a una dirección por defecto. Mantener el canal afectado inhibido y explicitarlo en diagnóstico. La habilitación KNX requiere además configuración host/mapping completa.

Durante INITIALIZING no se admiten órdenes de aplicación KNX ni TOGGLE/POT como actuaciones. Actualizar las referencias estables de Inputs; no acumular cambios para reproducirlos al pasar a READY. Emitir, si hace falta, una muestra inicial de brillo; los interruptores siguen sin toggle ficticio.

La interfaz host debe poder **consultar** READY y estado después de cada reconexión. La entrega única de un aviso de arranque no basta. Python no entrega RX_IND a la aplicación STM32 antes de esta comprobación; firmware también rechaza comandos de aplicación antes de READY. Los scripts directos de transceiver usados en el banco virtual no prueban esta compuerta. El contrato de sesión abstracto y su bloqueo wire pendiente se detallan en §13.

## 9. Entradas y arbitraje

Task_Inputs: periodo 20 ms; antirrebote por tres muestras consecutivas iguales. En ambos sentidos, cada transición estable de PA0/PA4 produce un único TOGGLE del equipo correspondiente. Al arrancar se fija la referencia estable sin emitir TOGGLE. No usar la posición como orden repetida SET_ON/OFF.

ADC PA1: media móvil de cuatro `uint16_t`, inicializada con cuatro muestras reales; conversión saturada usando calibración de placa. Normalizar el extremo POT 0..4 % a banda baja, sin apagar. Detección inicial de movimiento ≥1 punto porcentual frente a la última referencia de movimiento, más cambio de banda estabilizado. Para estabilizar fronteras se requieren dos promedios consecutivos en la nueva banda; no alterar los umbrales de bandas. Dejar umbrales en configuración para caracterización, conservando pruebas de frontera.

Reglas de Gateway:

- TOGGLE invierte el **último deseado**, aunque se haya establecido por KNX; cada interruptor solo afecta a su equipo.
- SET_ONOFF de KNX no cambia el propietario del brillo.
- Brillo KNX cambia consigna y fuente solo del equipo destinatario.
- Primer movimiento POT válido después de que KNX controle al menos un equipo: PHYSICAL recupera brillo de ambos y aplica el mismo porcentaje/banda, incluso si la diferencia es menor de tres puntos.
- Si ambos ya están en PHYSICAL, aplicar POT al cambiar banda estabilizada o acumular ≥3 puntos frente al último porcentaje físico aplicado. Los pasos menores acumulan; no mover esa referencia con cada lectura.
- Cada actualización POT es atómica respecto del estado de ambos equipos en Gateway; las actuaciones DALI siguen siendo individuales y serializadas.
- Brillo recibido estando OFF solo actualiza deseado; no transmite DAPC ni enciende. El siguiente ON usa ese brillo.

Procesar eventos admitidos en orden FIFO de qGatewayEvents. Si dos productores compiten, el orden efectivo de admisión es el orden de decisión; no prometer orden físico anterior a la cola. Coalescer solo consignas absolutas aún pendientes, nunca TOGGLE ni una respuesta GET_STATE ya comprometida.

## 10. Política de brillo y observación

| Porcentaje lógico de entrada | Banda | Nivel DALI inicial de laboratorio |
|---|---|---:|
| 1..4, normalizado; 5..20 | LOW | 170 |
| 21..60 | MED | 220 |
| 61..100 | HIGH | 254 |

POT 0..4 pertenece a LOW. Brillo KNX que redondea a 0 % se rechaza con diagnóstico; no equivale a OFF. Los valores 170/220/254 son configurables, deben ser distintos y estar entre 1 y 254. No son porcentajes lumínicos calibrados ni implican curva lineal DALI.

Una actualización 35→50 % cambia el deseado pero mantiene MED y el mismo objetivo físico. No genera DAPC ni incrementa revisión física. Incrementar `physical_target_revision` solo al cambiar `{on efectivo, nivel efectivo}`; OFF conserva brillo para futuro ON, con objetivo físico cero. No invalidar una verificación útil por un cambio lógico que no altera objetivo.

El feedback no copia `desired_percent`. Se conserva el byte DALI observado. Decisión de representación V1 para STATE_BRIGHTNESS: si nivel observado es cero, publicar 0 %; si coincide con LOW/MED/HIGH configurado, publicar respectivamente 20/60/100 % como **equivalente de banda**, no medida fotométrica. Otro nivel válido conserva `level_valid` internamente, pero no tiene conversión de banda: `BRIGHTNESS_VALID=false` y diagnóstico `LEVEL_OUTSIDE_BANDS`; no inventar porcentaje. Esta política debe quedar visible en ETS/UI y probarse con límites/fade/recorte del equipo real.

Al inicio de una actuación, invalidar la vigencia de los datos afectados internamente; no emitir feedback automático PENDING a KNX. Publicar al terminar la operación vigente, incluyendo flags de validez y fault. Para una respuesta de nivel numérica válida pero distinta al objetivo, conservar observación y FAILED/MISMATCH. La validez de ON/OFF y nivel se conserva por separado.

## 11. Planificador y protocolo DALI

DALIManager tiene un único propietario de bus y una sola operación física activa. Estado interno por equipo: última actuación pendiente y como máximo una consulta comprometida. Alternar cuando ambos tienen trabajo. No interrumpir bits ni una ventana backward ya iniciada.

```text
IDLE → SELECT → TX_FORWARD → WAIT_TX_COMPLETE → TURNAROUND
       → QUERY_STATUS_TX/RX → WAIT_FADE si corresponde
       → QUERY_LEVEL_TX/RX → COMPLETE_OR_FAIL → IDLE
Errores: RECOVER_BUS → liberar linea, cumplir guarda y finalizar con razon
```

Una petición nueva reemplaza actuación pendiente del mismo equipo, nunca la del otro. Si la anterior ya transmite, termina su forward; si aún no comenzó la verificación, puede omitirse. Si ya comenzó una consulta, terminar respuesta/timeout y guarda. Un resultado obsoleto no confirma, invalida ni publica éxito del objetivo nuevo; identificarlo como SUPERSEDED, sin tratarlo como error físico.

GET_STATE espera el trabajo vigente del equipo, pero tiene deadline propio. No postergarlo indefinidamente con nuevas órdenes: servirlo en el próximo límite de transacción disponible o terminar con diagnóstico de deadline. La consulta devuelve observación física con ID/fecha; no declara VERIFIED una actuación nueva solo porque coincidió un resultado de consulta anterior. No retransmitir a ciegas por falta de respuesta KNX a feedback.

Diseño inicial de límites de servicio, ajustables solo con evidencia: dos intentos como máximo por acción/consulta (inicial + uno), 500 ms por INIT_OFF individual y 2000 ms por actuación completa, incluidos fade/verificación; GET_STATE finaliza antes de 4000 ms desde admisión. Los deadlines incluyen espera en pendientes. Si el fade del equipo supera el presupuesto, informar fallo/deadline, no configurar su fade ni declarar falso éxito. Revalidar revisión antes de cada reintento; no repetir una orden superseded. Estos límites son de aplicación, no ventanas físicas IEC.

Codificación short address: primer byte `(short_address << 1) | selector`, dirección 0..63, selector 0 para DAPC y 1 para comandos. Configuración exige dos direcciones distintas; `0/1` no se adopta sin identificación de banco.

| Operación | Selector / segundo byte | Verificación |
|---|---|---|
| OFF | 1 / 0x00 | QUERY_STATUS y nivel cuando corresponda |
| ON o brillo | 0 / nivel 1..254 | QUERY_STATUS + QUERY_ACTUAL_LEVEL |
| QUERY_STATUS | 1 / 0x90 | Backward numérico; bits según edición/dispositivo |
| QUERY_ACTUAL_LEVEL | 1 / 0xA0 | Byte de nivel observado, no porcentaje |
| QUERY_CONTROL_GEAR_PRESENT | 1 / 0x91 | Opcional; semántica YES/NO propia |

OFF y DAPC no tienen ACK físico: TX_COMPLETE solo acredita transmisión local. Un GET_STATE agrega status y nivel en un resultado con dos flags. Silencio en consulta numérica es desconocido; no extrapolar semántica de consultas YES/NO. Nivel 0xFF/MASK no representa brillo máximo. Tratar fade/limitación/lamp fault con el status real; no definir sus bits por intuición.

**Perfil físico pendiente de identificación del equipo/edición IEC:** tasa nominal 1200 bit/s, Manchester MSB primero; medio bit ~416,67 µs. El driver requiere un `DaliTimingProfile` con límites RX de pulsos, fin de forward, ventana de inicio backward, deadline de frame, guardas FF→FF y BF→FF, quiet-bus y recuperación. El build HIL debe fallar/inhibir TX si ese perfil no fue seleccionado y probado. No mezclar valores de DALI-1 y DALI-2: [Microchip TB3200](https://onlinedocs.microchip.com/oxy/GUID-0CDBB4BA-5972-4F58-98B2-3F0408F3E10B-en-US-1/GUID-910C4B97-3A38-4F04-A78A-DF74EE1A3612.html) y [Silicon Labs AN1220](https://www.silabs.com/documents/public/application-notes/an1220-efr32-dali.pdf) describen ventanas distintas. La edición IEC 62386 y el equipo de banco determinan la tabla aprobada; esta entrega no certifica una de ellas.

DALIPhy genera fechas de flancos, termina en reposo HIGH y captura/decode backward en buffers acotados. Detectar frame incompleto, duración inválida, overcapture y actividad inesperada. El eco de forward no debe confundirse con backward. Ante error, liberar línea y respetar guarda; no dejar salida activa. Los buffers y el peor tiempo de ISR se prueban con fixtures y luego osciloscopio/analizador lógico bajo carga.

## 12. UART, DMA y KVT v1

### Transporte y memoria

Diseño inicial: RX DMA circular de 512 B; TX DMA con buffer diferente; frame RX/TX propios; una sola TX DMA activa. El productor mantiene bytes/ciclos DMA monotónicos a partir de HT/TC y snapshot NDTR coherente. El consumidor copia bytes a su parser antes de que DMA los sobrescriba. Un IDLE es una oportunidad de servicio, no un fin de mensaje. Las notificaciones coalescidas se reevalúan hasta alcanzar al productor, evitando carreras de despertar.

A 115200/8N1, 512 B se llenan nominalmente en 44,44 ms; media vuelta tarda 22,22 ms. Son cálculos, no latencias medidas. Task_KNX debe poder drenar con margen; diseño inicial de polling máximo 5 ms aun sin bytes. NDTR solo no detecta vueltas completas perdidas: contar HT/TC y comprobar presupuesto de latencia. Si se pierde la garantía de servicio/contabilidad de vueltas, invalidar el fragmento, registrar overrun y resincronizar, aunque no se pueda reconstruir cuántos bytes se perdieron. No afirmar detección perfecta de wraps arbitrarios con flags de un bit.

Ownership TX: buffer inmutable desde iniciar DMA hasta callback final/error; RX sigue activo durante TX. Propagar error USART/DMA, contador y recuperación de sesión. No reciclar un slot hasta que su propietario confirme fin. Una desconexión no habilita replay automático de comandos ni feedback antiguo.

### Framing ya implementado

```text
A5 5A | VERSION=01 | TYPE | SEQ | LENGTH uint16 LE | PAYLOAD | CRC16 LE
CRC: CRC-16/CCITT-FALSE, poly=1021, init=FFFF, RefIn/RefOut=false, xorout=0
Cobertura CRC: VERSION hasta ultimo byte de PAYLOAD; excluye SYNC y CRC
```

RX_IND y TX_REQ contienen **TP lógico completo con check byte**, nunca cEMI ni JSON. Dirección KNX dentro del TP conserva su orden propio de bytes; no aplicar endian LE de KVT al telegrama completo.

| TYPE | Sentido | Payload / contrato vigente |
|---|---|---|
| 01 RX_IND | PC → STM32 | TP estándar completo; firmware interpreta/aplica |
| 02 TX_REQ | STM32 → PC | TP estándar completo; PC transmite sin mapping |
| 03 TX_CON | PC → STM32 | Un byte 00 positivo, 01 negativo, 02 timeout; mismo SEQ |
| 04 ERROR | Por cerrar | Identificador reservado; no hay payload operacional vigente |
| 05 STATUS | Por cerrar | Identificador reservado; READY necesita contrato común |

El framing es KVT **v1**; no cambiar CRC, tamaños, endian, servicios existentes o tipo de payload durante la implementación. No imitar NCN5121/TP-UART. TP estándar tiene longitud `8 + (routing_length & 0x0F)`, hasta 23 B, y XOR de todos sus bytes igual a FF. Rechazar tramas extendidas/longitudes inválidas y formatos cEMI no representables en el adaptador; no proclamar soporte general KNX.

Decisión de dimensionamiento de diseño para este firmware: `KVT_MAX_PAYLOAD_BYTES=32`, `KVT_MAX_FRAME_BYTES=41`, `KVT_FRAME_TIMEOUT_MS=100` absoluto por candidato y `KVT_POLL_MAX_MS=5`. El límite 32 admite TP estándar y deja un techo acotado al futuro control; no obliga a crear payloads de ese tamaño. Si el contrato READY necesita más, revisar presupuesto y versión de perfil antes de implementarlo. Estos valores no están impuestos al parser configurable actual de Python y deben configurarse igual al integrar UART.

Parser incremental: soportar fragmentación y concatenación; conservar A5 final; una trama válida consume exactamente su longitud incluso con SYNC dentro de payload. Ante versión/longitud/CRC inválidos o timeout, avanzar un byte y buscar nuevo candidato; no resetear deadline con cada fragmento. Validar TYPE/sentido/longitud propia después de CRC. En overrun, descartar candidato afectado antes de volver a aceptar una trama con CRC válido. Los bytes inválidos no se convierten en eventos de aplicación.

### TX y recuperación

Solo una TX_REQ pendiente desde STM32; no reutilizar SEQ mientras siga pendiente. Incrementar modulo 256 para nuevas solicitudes dentro de sesión. El valor 2A es únicamente fixture del ensayo, no constante productiva. Cada confirmación se consume una vez; ignorar otra SEQ y registrar duplicados/tardías. SEQ no es un identificador global de sesión ni garantiza deduplicación de un GroupValueWrite.

Python asocia L_Data.con por estructura de cEMI con la solicitud activa. El caso de un duplicado tardío idéntico a una solicitud nueva es ambiguo: cEMI no lleva SEQ KVT. No añadir reintento transparente que oculte ese resultado. Los tiempos actuales send/confirm son 3 s + 3 s; presupuesto inicial STM32 para esperar TX_CON: 8 s, sin bloquear Task_KNX ni sus recepciones. Revisarlo si cambia el transporte/servicio Python.

00/01 proceden de L_Data.con; 02 es timeout de confirmación después del envío local. Cola llena, TX ocupado, transporte caído y fallo de salida son fallos locales distintos, no se fabrican como 01/02. La implementación Python los expone como excepciones/eventos locales. Tras resultado incierto requiere recuperar stop/start; si cierre falló, crear cliente nuevo. Cualquier timeout/reseteo abandona el TX pendiente del firmware sin interpretar éxito DALI; el estado observado del equipo solo cambia con resultados DALI válidos.

## 13. Contrato de sesión READY y errores: interfaz fijada, wire por cerrar

Esta entrega fija **qué debe hacer** la sesión. No asigna un payload arbitrario a los TYPE 04/05 reservados: todavía no existe ese contrato en Python, y sus instrucciones exigen acordarlo antes de emitirlo. El siguiente puerto lógico ya está implementado en [HostSession](../../Software/python/KNXBridge/HOST_SESSION.md) y compuesto con MemoryHostLink mediante session_guard, probado con control y KNX/IP simulados; la codificación binaria se entrega después en un ADR y fixtures comunes C/Python. Esta es una dependencia explícita de integración, no una funcionalidad existente ni una autorización para enviar mensajes provisionales.

```text
HostSessionState = OFFLINE | SYNCHRONIZING | WAIT_READY | ACTIVE | RECOVERING
StatusSnapshot = {
  initializing_or_ready, init_done_mask, init_failed_mask,
  config_valid_mask, faults, session_context
}
query_status(correlation) -> StatusSnapshot asociado a la consulta
report_local_tx_failure(tx_seq, reason, certainty) -> resultado local distinguible
```

Secuencia requerida:

1. Abrir UART y KNX/IP; descartar fragmentos, TX pendientes y cola anterior. Mantener compuerta de comandos cerrada.
2. Consultar estado con correlación verificable. Una respuesta de sesión anterior no abre la compuerta. Si MCU sigue INITIALIZING, consultar nuevamente con plazo global de conexión.
3. Pasar a ACTIVE solo con respuesta READY vigente y configuración aplicable válida. MCU comprueba READY por su lado antes de aceptar comandos; la protección no depende solo del PC.
4. Antes de READY, descartar comandos nuevos con diagnóstico acotado; no acumular ni reproducir pulsaciones de la instalación al habilitarse. Observar tráfico/diagnóstico de transporte sigue permitido.
5. Ante desconexión, reboot, frame/session fault o TX incierto, cerrar compuerta, invalidar contextos y recuperar; nunca replay automático. Entradas locales y operación DALI vigente pueden terminar independientemente del host.
6. Consultas de estado tras reconexión obtienen datos vigentes o invalidez; no asumir que la falta de nuevo aviso READY significa que el MCU no está listo.

El ADR del wire debe fijar: versión de perfil de control independiente de KVT, opcode/longitud/sentido, correlación y epoch de sesión/reset, QUERY_STATUS/respuesta/evento, polling o heartbeat y sus plazos, códigos de fallo local con referencia a TX_SEQ, comportamiento de desconocidos y pruebas de compatibilidad. Si se necesita garantía contra replay arbitrario y un epoch en **cada** frame de datos, KVT v1 actual no la proporciona: decidir una revisión explícita, nunca insertar bytes en TP.

Hasta cerrar ese ADR: TYPE 04/05 desconocidos para la implementación de aplicación no producen actuación; contadores/diagnóstico local. No emitir ERROR por cada byte corrupto ni crear bucles ERROR→ERROR. Esta dependencia bloquea afirmar interoperabilidad UART con READY, pero no el desarrollo de capas puras, entradas, Gateway, DALIManager o drivers mediante interfaces inyectables.

## 14. KNX: objetos, conversión y configuración

> Acuerdo del24/11/2026 (bitácora131): se conserva el dimming relativo subir/bajar del demo KNX Virtual, DPT3.007, que debe agregarse al contrato de comandos y a sus pruebas. La tabla histórica de abajo, centrada en brillo absoluto y bandas, no cubre por sí sola este alcance. No se eliminan los objetos de validez/fallo; sus GAs siguen pendientes. La prioridad local/KNX vigente está en ADR0005. Para el enlace se elige ESP32↔J7/PA3 half duplex, sin modificación de PCB: J7 fue diseñado como RX de USART2 y PA3 no es su TX para HDSEL nativo. Recepción/transmisión por ese pin y turnos requieren implementación específica y auditoría de timers/DMA/IRQ; la opción de retorno por PA2 deja de ser el camino elegido. KVT v1/TP completo se conserva. No hay aún enlace físico bidireccional validado, parámetros cerrados ni contrato READY/ERROR binario.



KNXProtocol valida TP antes de interpretar TPCI/APCI y longitud. V1 usa telegramas estándar de grupo: GroupValueWrite para órdenes, GroupValueRead para consulta de objetos de estado y GroupValueResponse para su respuesta. No responder una lectura con un Write. Rechazar GA individual/no mapeada, formato DPT incorrecto y operaciones fuera de alcance con diagnóstico, sin actuación.

| Objeto lógico por equipo | DPT de diseño | Uso / flags del objeto lógico |
|---|---|---|
| CMD_ONOFF | 1.001 Switch | Recibe Write: C/W; sin R/T de eco |
| CMD_BRIGHTNESS | 5.001 Scaling | Recibe Write: C/W; 0 % inválido |
| STATE_ONOFF | 1.001 Switch | Emite Write final y Response a Read: C/R/T |
| STATE_BRIGHTNESS | 5.001 Scaling | Equivalente de banda observada: C/R/T |
| ONOFF_VALID | 1.002 Bool | 1 válido/0 desconocido: C/R/T |
| BRIGHTNESS_VALID | 1.002 Bool | Validez de conversión observada: C/R/T |
| FAULT | 1.005 Alarm | 1 fallo vigente/0 sin fallo: C/R/T |

Son roles del endpoint lógico STM32; ETS programa los dispositivos virtuales emisores/receptores con flags complementarios. No descargar un dispositivo virtual actuador que ejecute por su cuenta las GAs del gateway. D4 receptor feedback usa C/W; su objeto de comando usa C/T. U y lecturas automáticas solo se habilitan si su uso está documentado. Los DPT se contrastan con [Datapoint Types de KNX Association](https://support.knx.org/hc/zh-cn/article_attachments/15392631105682); FAULT no sustituye diagnóstico interno detallado.

DPT 1.x: solo datos de un bit válidos, sin bits reservados usados como datos. DPT 5.001 de entrada: `pct = (raw * 100 + 127) / 255` con aritmética entera ampliada; rechazar si pct=0. Inversa de porcentaje de feedback: `raw = (pct * 255 + 50) / 100`. Probar raw 0,1,2,255 y fronteras de bandas; no tratar byte DALI como raw de DPT 5.001. El estado OFF puede publicar brillo observado 0 %: la prohibición de 0 % corresponde a órdenes de brillo.

Orden de publicación final: flags de validez/fault y después los valores válidos. No emitir valor ficticio para campo inválido; un consumidor debe consultar su flag. Una lectura KNX de dato desconocido inicia GET_STATE; si falla, publicar invalidez/fault y no inventar GroupValueResponse numérica. Deduplicar/coalescer lecturas por equipo con IDs de consulta acotados, manteniendo la respuesta comprometida y su deadline. No generar feedback automático PENDING para cada comando.

Separar dos perfiles de configuración:

- **Banco histórico de un canal, ya observado:** D4 1.0.1, CH4 objeto 31 → CMD_ONOFF 0/0/2; objeto 33 ← STATE_ONOFF 0/0/3; interfaz 1.0.255; D7 CH2 objetos 11/12 sin GA. No cubre brillo ni dos equipos.
- **V1 dos equipos:** tabla de siete objetos por equipo, GA real y flags revisados con ETS. Las GAs faltantes son `UNCONFIGURED`; no elegir direcciones de otros canales demo 0/0/4…13 ni asignar una tabla ficticia. El banco anterior puede ser fixture, no mapping completo de producción.

`GatewayConfig` se compila desde una tabla central por ahora, sin persistencia ni configuración remota V1. Requiere por equipo `enabled`, `short_address`, GAs/DPT y perfil de brillo; globalmente IA de origen del túnel, calibración ADC y perfil DALI. Validar rango/unicidad de direcciones cortas, unicidad/no alias de GAs funcionalmente incompatibles, DPT, polaridad/calibración y ausencia de sentinelas en un canal habilitado. Valores faltantes deben impedir habilitar ese canal; no caer a dirección cero.

La IA de retorno debe coincidir con la usada por KNX/IP; 1.0.255 es la observada en el banco. Al integrar, sincronizarla explícitamente en configuración de ambos extremos y verificarla al conectar. No reescribir origen silenciosamente ni adoptar una IA supuesta. El mecanismo dinámico para transferirla pertenece al ADR de control host.

## 15. Memoria, diagnóstico y observabilidad

No `malloc/free` en operación. Eventos con `static_assert(sizeof(...))`, frame buffers acotados y slots contabilizados; separar unidades de bytes de palabras. Con `xTaskCreateStatic`, stack depth es cantidad de StackType_t, no bytes: convertir con `bytes / sizeof(StackType_t)` y verificar divisibilidad. Ver [API oficial](https://www.freertos.org/Documentation/02-Kernel/04-API-references/01-Task-creation/02-xTaskCreateStatic).

| Reserva de diseño | Techo inicial |
|---|---:|
| Cuatro stacks de aplicación | 4864 B |
| Idle stack | 512 B |
| MSP/ISR y margen de excepciones | 1536 B |
| Datos de las tres colas, si cada evento ≤32 B | 1792 B |
| RX UART + dos buffers frame de 41 B | 594 B |
| Buffers/estado driver DALI | 512 B |
| Estado Gateway/Inputs/KNX/diagnóstico y slots de feedback | 2048 B |
| TCB, Queue control blocks, HAL/RTOS y otros globales | Medir con sizeof/map; no incluidos arriba |

Las reservas numéricas anteriores suman 11858 B, no el consumo total. Meta de aceptación: RAM estática + stacks reservados + margen MSP dentro de 20 KiB, preferiblemente al menos 2 KiB sin comprometer; Flash dentro de 64 KiB. No reutilizar el tamaño del antiguo PWM para estimar FreeRTOS. Eliminar heap de linker/C library no utilizado o presupuestarlo explícitamente; no contar MSP dos veces si el linker ya lo reserva. El `.map` y los símbolos reales deciden aceptación, no la tabla conceptual.

Medir high-water marks en palabras y convertir a bytes, ocupación de colas, máxima latencia Task_KNX, ISR y jitter DALI. Fallar build si los tamaños de evento superan el presupuesto sin actualizarlo. No elevar buffers RX a 1024 por comodidad: justificar con medición, `.map` y tests. No usar `printf` flotante; debug acotado fuera de ISR y sin competir por USART2 de KVT.

Diagnóstico interno con códigos y contadores por capa: KVT sync/version/type/length/CRC/timeout; UART overrun/USART/DMA/output; RTOS queue/stack/assert; KNX unmapped/DPT/brightness; DALI tx/frame/no-answer/fade/deadline/mismatch/superseded; configuración/READY. Separar request rechazado antes de DALI, fallo de transmisión y fallo de verificación. La enumeración numérica de diagnóstico sobre host queda en el ADR ERROR/STATUS; no confundirla con status 00/01/02 de TX_CON.

Ante stack overflow/assert/hardfault: registrar información mínima persistible en RAM de diagnóstico si es seguro, liberar TX y no continuar reportando éxito. Watchdog es una decisión posterior con política de arranque/reintentos; no añadir resets ciegos que produzcan bucles de actuación. Guardar en cada campaña commit/build SHA, configuración, instrumentos, tiempos y resultados; no datos deseados como mediciones.

## 16. Configuración que debe completar el banco

No hay que volver a decidir qué tarea interpreta KNX o cómo arbitrar los interruptores. Sí se requieren estos valores externos antes de habilitar la integración correspondiente:

| ID | Dato/contrato | Quién lo verifica | Bloquea | Comportamiento mientras falta |
|---|---|---|---|---|
| B1 | Payloads y perfil compartido READY/ERROR, epoch/correlación y vectores C/Python (§13) | Responsables PC y firmware | UART operacional con compuerta READY | Puerto lógico/doble; TYPE 04/05 sin emisión provisional |
| B2 | GAs/flags de los siete objetos para cada equipo, IA del túnel | Responsable ETS y firmware | KNX completo de dos equipos | Mapping UNCONFIGURED; fixture 0/0/2–3 separado |
| B3 | Direcciones cortas reales distintas y modelo de ambos equipos | Responsable de banco DALI | TX individual real | Canal no configurado inhibido |
| B4 | Perfil IEC/equipo: ventanas, status bits, MIN/MAX y fade observado | Responsable DALI/banco | PHY/verification HIL | Driver simulado o TX real inhibida |
| B5 | Montaje Bluepill/HSE, entradas/jumpers y calibración ADC | Responsable de hardware | Relojes/entradas reales | Error explícito, sin conversiones ficticias |
| B6 | Retorno PA2 y adaptador UART 3,3 V, alimentación y dominios | Responsable de hardware | UART bidireccional | Sin afirmar enlace por J5/J7 solo |

B1 es una decisión de protocolo aún abierta; B2–B6 necesitan configuración/evidencia externa. La arquitectura de capas, estados, tareas, arbitraje y responsabilidades de esta revisión sí queda fijada. Registrar el cierre de cada bloqueo en la bitácora/ADR con configuración y pruebas; no sustituir un bloqueo por una suposición oculta.

Tabla a rellenar en una futura configuración ejecutable, sin defaults inventados:

```text
board.hse_hz / adc_min / adc_max / adc_direction / input_jumpers
host.uart = USART2, 115200, 8N1; host.knx_source_ia = valor validado
host.control_profile = ADR compartido pendiente
slave[0/1].short_address = valor real 0..63, distintos
slave[0/1].ga = CMD_ONOFF, CMD_BRIGHTNESS, STATE_ONOFF,
                STATE_BRIGHTNESS, ONOFF_VALID, BRIGHTNESS_VALID, FAULT
brightness.levels = {170,220,254} iniciales de laboratorio, por calibrar
dali.timing_profile / model / edition / min_max / fade = evidencia del equipo
```

No añadir persistencia/configuración remota a V1 para resolver esta tabla. Mantener ejemplos sin rutas personales, secretos ni valores aparentemente listos para cargar cuando falten GAs.

## 17. Orden de implementación y entregables

| Fase | Entrega concreta | Aceptación antes de avanzar |
|---|---|---|
| F0 — contrato común | Reconciliar B1 y generar fixtures de control; config con sentinelas de B2/B3 | Revisión PC/firmware, C y Python interpretan mismos bytes; sin mutar KVT existente |
| F1 — base MCU/RTOS | `.ioc`, reloj, GPIO seguro, TIM/ADC/DMA/NVIC, cuatro tareas/tres colas estáticas | Build reproducible, mapa de memoria, asserts, revisión del diff de CubeMX; PA8 reposo observado antes de TX |
| F2 — dominio puro | BrightnessPolicy, InputProcessing y Gateway con driver simulado | Tests de entrada, arbitraje, revisión y estados sin placa |
| F3 — DALIProtocol | Frames/queries y parser de respuesta con perfil seleccionado | Vectores por dirección/selector/opcode y respuestas especiales |
| F4 — DALIPhy | Output Compare, captura/inversión RX, timeouts y error | Señales capturadas con tiempos/polaridades; sin bloquear CPU |
| F5 — DALIManager | Inicialización, serialización, supersession, equidad, verificación/deadlines | Simulación de fallos y pruebas HIL limitadas con B3–B5 cerrados |
| F6 — host/KNX | UART DMA, parser KVT, sesión READY y mapping/feedback | Fragmentación, overrun, reconexión y fixtures comunes; B1/B2/B6 cerrados |
| F7 — integrado | Dos equipos, local/KNX, consultas y feedback real | Matriz de aceptación y evidencia medible, sin confundir TX_CON con resultado DALI |

F0 puede coordinarse en paralelo con pruebas puras F2; no requiere bloquear el desarrollo por falta de placa. El build de firmware nuevo debe actualizar el script portable y CI cuando agregue fuentes/FreeRTOS; el build actual solo compila la prueba PWM. Fases con hardware se ejecutan bajo procedimiento de banco; este documento no programa el MCU ni energiza la placa.

Cada entrega de firmware incluye fuentes/configuración, comando de build, `.map`/resumen de memoria, tests ejecutados/no ejecutados, requisitos cubiertos y límites. Los binarios y capturas se guardan como artefactos trazables de campaña, no reemplazan fuentes. Evitar un commit gigante de todo el firmware sin pasos verificables.

## 18. Matriz mínima de aceptación

| ID | Estímulo / condición | Resultado requerido |
|---|---|---|
| A01 | Arranque con las cuatro posiciones combinadas de SW1/SW2 | Desired OFF de ambos, sin toggle inicial; INIT_OFF individual |
| A02 | Cambio estable 0→1 y 1→0 de SW1; repetir SW2 | Un TOGGLE por transición, solo equipo correspondiente |
| A03 | Rebote, ruido ADC y arranque sin cuatro muestras | Sin órdenes espurias; inicialización explícita |
| A04 | KNX cambia ON/OFF y luego cambia interruptor | Toggle del último deseado; brillo/source preservados |
| A05 | KNX diferencia brillo de ambos; POT se mueve ≥1 punto válido | POT recupera brillo de ambos sin cambiar ON/OFF |
| A06 | POT físico 40→41→42→43 % | Acumula umbral 3; sin DAPC duplicado si objetivo no cambia |
| A07 | Cruces 4/5,20/21,60/61; ruido en frontera | Bandas/estabilidad previstas; LOW no apaga |
| A08 | KNX raw 0,1,2,255 y longitudes DPT inválidas | Redondeo/rechazo conforme §14; no interpretar 0 % como OFF |
| A09 | Brillo mientras OFF y siguiente ON | Sin actuación al cambiar brillo; ON usa último nivel |
| A10 | Cambio 35→50 % en MED mientras verifica | Sin nueva revisión física/DAPC; resultado vigente útil |
| A11 | Nueva orden durante TX; otra durante backward | Terminar lo iniciado, omitir verificación obsoleta cuando corresponda |
| A12 | Resultado antiguo tras nueva revisión | No confirmar ni invalidar objetivo nuevo; SUPERSEDED |
| A13 | Falla/ausencia de un equipo con trabajo en el otro | Deadline acotado y progreso del otro; equidad |
| A14 | GET_STATE con flujo continuo de órdenes | Respuesta física vigente o fallo explícito antes de deadline |
| A15 | Status válido OFF tras pedido ON; solo nivel responde | FAILED con observación válida; flags independientes |
| A16 | Nivel 0xFF, fuera de bandas, min/max/fade | Sin porcentaje falso, diagnóstico y validez correctos |
| A17 | INIT_OFF falla en un equipo | Intentar el otro y READY con fallo individual tras límites |
| A18 | Una trama KVT por partes, concatenadas, SYNC en payload | Exactamente frames válidos; sin depender de IDLE |
| A19 | CRC/version/longitud/TP inválidos y timeout parcial | Rechazo, contadores y resincronización sin comandos espurios |
| A20 | DMA cruza ring, más de una vuelta o ISR tarde | Detectar pérdida de garantía/overrun; no parsear memoria sobrescrita |
| A21 | UART TX/RX simultáneos y DMA error | Buffers separados, lifetime correcto, recuperación |
| A22 | TX_CON ajena, negativa, timeout y tardía idéntica | Una pendiente, correlación y recuperación conforme límites de KVT |
| A23 | Reboot/desconexión antes/durante READY y TX | Compuerta cerrada y consulta de sesión; sin replay |
| A24 | qDali/ Gateway/KNX saturadas, TOGGLE y evento ISR crítico | Reservas/ownership respetados; fallo explícito, sin falso éxito |
| A25 | RAM/stack/CPU/colas bajo máxima carga prevista | Límites medidos, sin desbordar, jitter DALI dentro de perfil |
| A26 | Write/Read/Response de objetos KNX y estado inválido | Tipo APCI correcto; validez/fault; sin feedback PENDING automático |
| A27 | PA8 durante reset, arranque, cambio a AF y fault | Reposo liberado y sin pulso activo espurio |
| A28 | KNX→UART→STM32→dos equipos→estado físico→KNX | Observación real asociada a operación; D7 no reemplaza actuación |

Criterio de promoción: fixtures puros y simulación primero; HIL con commit/ELF/config/instrumentos después. Esta matriz son pruebas requeridas, no resultados aprobados. El ritmo manual no medido del ensayo RX no cubre A25.

## 19. Vectores que deben conservarse byte por byte

Todos los siguientes usan KVT v1 y TP con check. Son del banco de un canal; no configuran los dos equipos:

```text
RX ON D4 CH4, SEQ=00:
A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E
RX OFF D4 CH4, SEQ=01:
A5 5A 01 01 01 09 00 BC 10 01 00 02 E1 00 80 31 98 1E
TX_REQ feedback ON, SEQ=2A:
A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B
TX_REQ feedback OFF, SEQ=2A:
A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 80 CE 1B 08
TX_CON positivo para cualquiera de esas solicitudes:
A5 5A 01 03 2A 01 00 00 B7 CD
cEMI L_Data.req de ON / OFF, solo lado PC:
11 00 BC E0 10 FF 00 03 01 00 81
11 00 BC E0 10 FF 00 03 01 00 80
```

TX_CON no contiene el valor ON/OFF; comparte bytes cuando SEQ/status coinciden en sesiones separadas. Su recepción no demuestra ejecución de aplicación DALI. Añadir fixtures de READY/ERROR cuando se cierre B1; no reutilizar estas tramas como si fueran control de sesión.

## 20. Fuentes y reconciliación

- Prompt del equipo `SHBRIDGE_V1_Prompt_Maestro_Codex.txt`, recibido antes de esta entrega, SHA-256 `EBDF1237FD9D1E8E1A99D49DBCB10D25C120644E76E461E5DFA0F293F9DEE85E`. Este MD condensa sus requisitos; no depende de una ruta privada de Downloads.
- [ADR 0001: revisión física](../decisions/0001-revision-de-trabajo.md), [lectura de esquemáticos](../hardware/lectura-esquematicos.md) y [verificación inicial](../reports/verificacion-inicial.md): conectividad y límites físicos.
- [ADR 0003](../decisions/0003-integracion-knxbridge-kvt.md), [KVT recuperado](../protocols/kvt-v1-recuperado.md), [fuentes Python](../../Software/python/KNXBridge/README.md) y sus pruebas: contratos binarios existentes. El contenido histórico de esos documentos conserva su fecha.
- [ADR 0004](../decisions/0004-arquitectura-firmware-v1.md): adopción de esta arquitectura para desarrollo.
- [Build/entorno actual](../firmware/entorno-y-compilacion.md): reconstrucción de la prueba PWM; no afirmar que ya construye el gateway descrito.

Cambios de diseño concretados aquí frente a notas anteriores: dos equipos sobre un bus, cuatro tareas/pilas del prompt nuevo, entrada analógica ajustada a la PCB, roles y créditos de colas, conversión/validez de feedback de banda, límites iniciales de servicio/memoria y plan por fases. B1–B6 permanecen explícitos; ni un requisito ni una prueba simulada los convierten en hardware verificado. Cambiar contratos o asignar payloads de control requiere ADR y fixtures comunes; cambiar montaje requiere revisión de hardware separada.
