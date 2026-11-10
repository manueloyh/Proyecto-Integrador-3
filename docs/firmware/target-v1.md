# Target STM32 V1: compilar, configurar y verificar

Estado 09/11/2026: hay un ELF integrado de cuatro tareas FreeRTOS y tres colas,
compilado pero **no ejecutado en una STM32 ni validado eléctricamente**. Los dos
esclavos ya están disponibles; siguen desconectados mientras se resuelve la
disipación de los LED. El contrato binario READY/ERROR sigue pendiente por decisión
del usuario. No abrir manualmente la compuerta KNX para saltar ese bloqueo.

## Dos targets distintos

| Comando desde raíz | Qué produce |
|---|---|
| `python tools/build_firmware.py` | Prueba PWM original, preservada, en `build/stm32/` |
| `python tools/build_firmware_v1.py` | V1 CMSIS + FreeRTOS en `build/stm32-v1/`, con configuración de banco inicialmente deshabilitada |
| `python tools/build_firmware_v1.py --synthetic` | ELF de enlace/memoria con configuración ficticia; nunca cargar, sin HEX/BIN, en carpeta `stm32-v1-synthetic-NOT-FOR-FLASH/` |
| `python tools/test_firmware_core.py --cc gcc` | Dos ejecutables de pruebas en PC, sin periféricos |

Requisitos de build ARM: Python 3.11+, GNU Arm GCC con newlib, `size` y `objcopy`.
Definir `ARM_GCC_BIN` al directorio del toolchain local o colocarlo en PATH.
No se descarga nada durante el build ni se programa la placa automáticamente.
Los artefactos y reportes con hashes quedan ignorados bajo `build/`.

El script verifica los hashes de FreeRTOS V11.1.0, compila con warnings como
errores, enlaza en 64 KiB Flash/20 KiB RAM y exige al menos 2 KiB sin comprometer.
El linker derivado de V1 reserva cero heap y 1536 B para MSP; el original no cambia.
La reserva de stacks de tareas está en BSS y no se debe sumar dos veces. Estos
datos no son mediciones del máximo stack ni de latencia en ejecución.

## Configuración central del banco

Editar únicamente valores confirmados en
`firmware/stm32/Platform/STM32F103/board_config.h`, revisando el diff:

- `shb_board_slaves`: habilitación, direcciones cortas reales distintas y niveles
  170/220/254 iniciales por revisar. No copiar 7/23 de las pruebas.
- `shb_board_adc`: extremos medidos y sentido; `{0,0}` mantiene la entrada inválida.
- `shb_board_gear`: máscaras de lamp-on, fade y fault contrastadas con el perfil
  del equipo/edición elegida; periodo de consulta durante fade.
- `shb_board_timing`: perfil físico seleccionado con tolerancias de semibit,
  stop, fin de forward, ventana backward, deadline, guardas y quiet-bus en µs.
  El validador comprueba coherencia interna, **no certifica IEC**. No copiar los
  valores del fixture sintético como perfil operativo.
- `shb_board_mapping`: IA de origen y siete GAs reales por canal. Aún no abre la
  compuerta: faltará integrar el control READY/ERROR aprobado cuando se defina.
- `SHB_BENCH_APPROVED`: queda en 0 hasta revisar montaje, reloj, perfil y secuencia
  de ensayo. No es una aprobación de seguridad eléctrica ni una calibración.

Con los defaults, no se transmite DALI, no se admiten órdenes KNX y no se fabrican
direcciones o calibraciones. Se puede compilar todo antes de completar esos datos.
El build sintético solo comprueba que el camino habilitado también enlaza y entra
en memoria; el build deshabilitado por sí solo permite eliminar código por GC.

## Backend de periféricos

El target V1 usa los headers CMSIS existentes y registros STM32F103. No enlaza HAL
ni modifica el `.ioc` del PWM; por eso TIM4 queda reservado, sin un tick HAL activo.
Mantener este target separado al regenerar CubeMX. Esto concreta la arquitectura
de recursos, no afirma que sus formas de onda ya hayan sido verificadas.

| Recurso | Implementación y comprobación pendiente |
|---|---|
| HSE/PLL | 8 MHz → 72 MHz; fallo explícito si no arranca. Confirmar oscilador montado |
| PA8/TIM1 CH1 | HIGH antes de AF; compare en modo toggle para flancos absolutos, fracción 416/417 µs; fallo y liberación si compare llega tarde |
| PB10/TIM2 CH3/CH4 | Remap parcial 2, captura directa/indirecta de ambos flancos, inversión a nivel lógico de bus; buffers acotados y overcapture explícito |
| PA1/ADC1 | Muestreo de canal 1, calibración ADC al arrancar; filtrado/calibración funcional en Inputs |
| PA0/PA4 | Entradas digitales sin pull-up interno supuesto, antirrebote en software |
| USART2 RX/DMA6 | Ring de 512 B con HT/TC, snapshot NDTR y rechazo si se pierde continuidad |
| USART2 TX/DMA7 | Buffer propio de hasta 41 B, inmutable hasta fin DMA; una TX KNX pendiente |
| SWD | PA13/PA14 preservados. J5 no es datos USB; PA2 sigue sin retorno funcional en carrier |

La tarea da servicio nominal cada 1 ms a UART/DALI; un intervalo observado ≥20 ms
invalida la continuidad. Es una protección conservadora, no una demostración de
latencia máxima. Contadores HT/TC no reconstruyen wraps arbitrarios perdidos.
Las ISR no llaman RTOS ni realizan parsing KNX. El receptor no interpreta el eco
forward como respuesta y necesita verificar en banco el margen de cambio TX→RX.

## Observar el arranque con SWD

`shb_app_diagnostics` y `shb_board_diagnostics` exponen configuración inválida,
READY local, masks de inicialización, pérdida de eventos, discontinuidades UART,
rechazos host, compares tardíos, errores RX, máximos de colas y stack libre en
**palabras** por tarea. Una pérdida de TOGGLE/resultado inhibe operación y exige
recuperación explícita; en esta versión esa recuperación es reinicio revisado,
sin replay. No elevar colas o stacks para ocultar fallos sin revisar evidencia.

Primero comprobar A27 (reposo/reset/cambio a AF) y relojes antes de habilitar una
transmisión. Después caracterizar una trama y respuesta limitada con instrumentos,
antes de carga sostenida o ensayos de estrés. No energizar los LED sin resolver
su montaje térmico. No se hizo ninguna de estas acciones durante esta entrega.

## Qué está bloqueado y qué queda por endurecer

1. B1: sin wire READY/ERROR, Task_KNX permanece OFFLINE; UART recibe/diagnostica,
   pero no admite aplicación. La sesión C ya replica el puerto lógico Python de
   `5444b9c`, con consulta consumible, contexto y deadline no renovable.
2. B2–B6: GAs, comisionado, timing/status/fade, montaje/calibración y PA2 reales.
3. HIL de captura/compare, DMA simultáneo, jitter bajo carga, high-water marks,
   arranque y recuperación. Compilar no valida registros ni polaridades en placa.
4. El adaptador permite una consulta física por equipo y coalesce objetos de Read
   mientras está en vuelo. Si ya hay una respuesta esperando espacio, una nueva
   lectura se rechaza con diagnóstico `query_rejected`, sin respuesta numérica
   ficticia. Su notificación al host queda ligada al futuro contrato B1.
5. ASan/UBSan y builds ARM están configurados en CI; el workflow remoto no se ha
   ejecutado como parte de esta entrega local.

Fuentes técnicas: [RM0008 de ST](https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf),
[FreeRTOS V11.1.0](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V11.1.0) y
[arquitectura V1](../architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md).
