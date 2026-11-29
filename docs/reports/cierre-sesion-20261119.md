# Cierre de banco local y próximo firmware KNX — 19/11/2026

El usuario confirmó que el control local con switches/potenciómetro funciona y que el fade corto «ahora funciona mucho mejor». Solicita registrar y publicar esta entrega en main. La próxima sesión se dedicará al firmware final con KNX y las funcionalidades del proyecto. Este cierre conserva el banco probado como referencia; no declara que el gateway final ya exista.

## Base funcional que queda disponible

| Elemento | Estado de esta entrega |
|---|---|
| Driver A | Dirección corta0, switch J1/PA0 |
| Driver B | Dirección corta1, switch J2/PA1 |
| Brillo común | Reóstato1 kΩ en J3/PA4/ADC1_IN4; regulación progresiva por MIN/MAX de cada equipo |
| Extremos físicos | ADC filtrado28 y2003; capturas de entrada122 |
| Calibración de arranque |30..2000; usuario confirmó el ensayo temporal y se incorporó a la imagen |
| Fade corto | Código1, nominal0,707 s; lectura previa, STORE dirigido y readback conservando FADE RATE |
| Confirmación final | Usuario informa mejora funcional; sin nuevos dumps por equipo ni duración óptica medida |
| Software de banco | Local_Debug continuo y P3_Debug manual separados, dentro del proyecto CubeIDE existente |

J1: JP1 en1–2/R1=10 kΩ, JP2 abierto. J2: JP3 en1–2/R4=10 kΩ, JP4 abierto. J3: cursor unido a un extremo, nodo unido a J3.2 y extremo restante a J3.1; JP5 en2–3/R8=1 kΩ, JP6 abierto. Conservar dominios y polaridades de la [lectura de esquemáticos](../hardware/lectura-esquematicos.md).

Local_Debug arranca en OFF y requiere apertura inicial de cada switch antes de aceptar ON. Filtra cuatro conversiones, usa histéresis de16 posiciones sobre0..4095 y limita los cambios ON por canal a500 ms. Abrir el switch solicita OFF. Mover el pote con un equipo apagado conserva la consigna para su próximo encendido.

La adquisición ADC funciona por máquina de estados sin espera activa en SysTick, con calibración, EOC fresco, timeout y recuperación. TIM1/DMA genera los semibits DALI y TIM2 CH3 captura PB10 invertido. PA8 es activo LOW y su reposo es HIGH. El banco usa HSE directo de8 MHz, permanece despierto y no usa RTOS; sus pruebas no permiten asumir otras frecuencias ni trasladar la temporización sin revisión.

El fade es persistente en el driver cuando se aplica. Se omite STORE si ya coincide; hay una tentativa por canal y arranque. En fallo, la recuperación OFF puede continuar usando el fade existente, dejando fade_result de diagnóstico. DTR0 se carga de forma compartida y el STORE es dirigido: un único maestro de bus. La confirmación funcional final no reemplaza una lectura de fade_time_rate ni una medición de0,707 s.

## Evidencia y verificaciones

Publicación retomada el23/11/2026. Se incorporó por avance directo25d8a26 (figuras KiCad del informe), conservando y verificando todos los archivos locales y las preferencias del IDE.

- [Entradas119–125 de la bitácora](../../Software/python/KNXBridge/BITACORA.md): implementación, fallos de desarrollo, capturas y decisiones.
- [Extremos ADC originales](../../tests/results/local-pot-extremos-20261119.json), [calibración incorporada](../../tests/results/local-pot-calibracion-firmware-20261119.json), [fade y build final](../../tests/results/local-fade-corto-software-20261119.json) y [confirmación de cierre](../../tests/results/cierre-banco-local-20261119.json).
- Regresión final:4435 checks de protocolo/control,58000 de ISR/captura,113 locales,8488 del pote,41 ADC y83 fade;18 pruebas Python raíz y comprobación de55 componentes/135 pads/cuatro hojas aprobadas.
- Regresión KNX de publicación: una ejecución de205 pruebas falló en test_timeout_invalidates_guard_and_does_not_send_queued_request (discarded esperado1, observado0). El grupo aislado pasó25 pruebas y la repetición completa pasó205 en8,491 s. Se conserva la incidencia intermitente sin cambiar ni ocultar la aserción; revisar temporización de esa prueba al integrar KNX.
- CubeIDE Local_Debug y P3_Debug finales: cero errores y advertencias de compilación. Las fuentes no cambiaron después de esos builds. ELF/HEX/BIN son productos locales regenerables y no se publican.
- Las pruebas nativas del ISR/ADC usan dobles de registros: no miden latencia eléctrica, ISR real ni temperatura. Los hashes de fuentes históricos corresponden a bytes de la copia de trabajo, que puede tener CRLF; los hashes ELF identifican los artefactos locales de cada revisión.

No se recibieron dumps posteriores a la confirmación del fade ni una prueba de retención tras corte de los drivers. Persisten como antecedentes las diferencias exactas160→159/180→176, avisos de lámpara y las paradas de depurador en0x00000000 cuya causa no se determinó. Este cierre no les atribuye una causa nueva.

## Empezar la próxima sesión

1. Leer AGENTS.md, CONTINUAR.md, este cierre, [arquitectura V1](../architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md), ADR0003/0004 y guía [Local_Debug](../firmware/control-switch.md). Actualizar referencias Git conservando los cambios personales. Revisar la rama remota firmware/v1-integracion-banco antes de duplicar trabajo: al revisar este cierre apunta a0249502, sin fusionarse aquí.
2. Reconciliar y documentar la revisión de arquitectura antes de cambiar pines, tareas o protocolos. La revisión A tenía PA1 como analógica y PA4 como segundo switch, tres bandas de brillo y fade fuera de alcance. El banco probado usa PA1 como switch B, PA4 como pote, brillo progresivo y fade corto. El usuario quiere incorporar las funcionalidades en el firmware final; registrar esos cambios de diseño explícitamente, sin mezclar asignaciones.
3. Mantener Python como transceiver/transporte. En STM32 quedan parser TP/APCI/DPT, mapping, arbitraje local/KNX, estado deseado/observado, consultas DALI y construcción del feedback KNX. Preservar KVT v1 y TP lógico completo con check byte.
4. Cerrar B1: payload binario READY/ERROR y sesión compartida C/Python con fixtures. La sesión lógica en memoria no acredita ese protocolo físico. Confirmar B2: GAs/flags de los objetos finales de ambos equipos;0/0/2 y0/0/3 son el caso probado histórico, no una asignación completa de dos canales.
5. Completar configuración con los datos reales de A0/B1 y entradas. Mantener abiertos los aspectos B4/B5 que requieran mediciones de temporización/temperatura y presupuesto RTOS. B6: J7 solo expone RX de USART2/PA3; PA2 no tiene retorno funcional en la carrier. No declarar UART bidireccional ni datos USB por J5 sin esa conexión y su validación.
6. Revisar lo ya implementado en la rama de integración y planificar incrementos: contratos y configuración; capas puras/fixtures; drivers y colas con propietario único del bus; entradas y Gateway; UART/KNX; feedback observado y pruebas de fallos/reconexión. Preservar el banco para contrastar cada migración. Los budgets64 KiB Flash/20 KiB RAM siguen siendo el objetivo hasta identificar otra variante y justificarla.
7. Validar el flujo completo KNX Virtual→Python→KVT/UART→STM32→DALI y retorno de estado de cada equipo; comprobar prioridad local/KNX, fragmentación, timeout, pérdida de bus/host y recuperación. L_Data.con sigue siendo confirmación de enlace local; no acredita actuación DALI.

La siguiente sesión inicia ese desarrollo; en esta publicación no se implementa ni se declara aceptado el firmware final.

## Publicación y entorno

Entrega directa en main por instrucción del usuario. La revisión del19/11 encontró HEAD y origin/main en fb7e4ea. Al retomar el23/11, origin/main había avanzado a25d8a26; se incorporó por avance directo antes de preparar el commit, sin conflictos. Consultar Git para el identificador definitivo de este cierre. Se excluyen preferencias personales de CubeIDE, perfiles con rutas de máquina, entorno virtual y productos de build. Se conservan localmente language.settings.xml y stm32cubeide.project.prefs. No se presupone que la placa quedó desenergizada: comprobar el estado físico al retomar.
