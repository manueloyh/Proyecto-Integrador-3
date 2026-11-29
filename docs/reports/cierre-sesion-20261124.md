# Cierre y publicación — 24/11/2026

Entrega conjunta126–142 sobre main04b8b5e, por pedido del usuario. El historial Git identifica el commit final; [CONTINUAR](../../CONTINUAR.md) es el punto de reanudación vigente.

## Avances incluidos

- Control local por selección y retención: activar un switch adopta el pote actual; desactivarlo conserva la consigna. El pote regula progresivamente y manda OFF en el extremo bajo. Calibración30..2000, media de cuatro muestras, debounce30ms y fade1.
- Inversión por el montaje físico: J1/PA0 selecciona B1; J2/PA1 selecciona A0. J3/PA4 sigue compartido. Se aplica en Local_Debug y Gateway_Debug sin cambiar direcciones DALI ni GAs.
- Mapping observado en ETS: A/CH4, ON/OFF0/0/2, relativo0/0/14, estado0/0/3; B/CH5,0/0/6,0/0/7,0/0/8. Valores de órdenes y feedback independiente documentados en registros de software/observaciones del usuario.
- Núcleo portable con prioridad local, progresivo, rampas KNX finitas (4s/rango), STOP, revisiones y estados deseado/enviado/observado separados.
- Gateway_Debug en el proyecto CubeIDE existente: cuatro tareas FreeRTOS estáticas y tres colas, ADC, ejecutor DALI de un solo dueño, arranque OFF observado, perfil por driver, fade, lectura diferida, plazos, contrapresión y recuperación independiente.
- Backend de banco adaptado: TIM1/DMA para TX y TIM2CH3 para RX; CH4 compare arma RX al terminar TX. Watchdog RX por tick evita espera indefinida ante contador detenido. No genera semibits por FreeRTOS.
- Guías, ADR0005/0006, bitácora, reportes con hashes, builds ARM/CubeIDE y CI actualizados. FreeRTOS V11.1.0 conserva licencia y28 hashes upstream.

## Verificación

El reporte141 conserva los resultados probados:53285 checks de núcleo,44 de ejecutor/entradas,2065 de backend y79430 en los cuerpos reales de las tareas con dobles. Regresión P3 aprobada:4442 protocolo/control,58000 captura,82 locales,12481 pote,41 ADC y86 fade. No son ensayos físicos independientes.

CLI ARM y CubeIDE Gateway_Debug enlazados sin heap. CubeIDE usa18720B Flash, reserva11080B RAM y deja9400B sin comprometer con presupuesto64KiB/20KiB. Local_Debug y P3_Debug también compilaron sin errores ni advertencias. Los valores son de enlace, no high-water de placa.

Antes de publicar se cotejaron los79 hashes de entradas del reporte141: las fuentes productivas y las pruebas C permanecen idénticas. Solo se corrige después la codificación de un comentario de CI; el reporte141 conserva su instantánea histórica. Se repiten18 pruebas Python raíz y la suite KNX de205 pruebas.

En la primera regresión KNX falló test_timeout_invalidates_guard_and_does_not_send_queued_request: el segundo frame, leído en fragmentos de5bytes, podía no estar admitido antes del timeout de10ms. El test ahora retiene el primer envío con un Event, espera ambas admisiones y libera el envío antes de comenzar la espera de confirmación. Conserva la expectativa de un único envío y un frame descartado; no modifica host_link ni knx_transceiver. Un intento de ejecutar ese test desde raíz falló por importación; se ejecutó correctamente desde KNXBridge, como indican sus instrucciones. La suite enfocada de25 pruebas y la completa de205 terminan aprobadas.

## Publicación y archivos locales

Se prepara un commit en main con todos los avances del proyecto, incluidos fuentes, pruebas, reportes y documentación. Se conservan fuera del commit las preferencias personales modificadas de language.settings.xml y stm32cubeide.project.prefs. Builds, herramientas descargadas, rutas por máquina y perfiles launch locales permanecen ignorados. No se carga firmware, inicia OpenOCD ni modifica hardware durante este cierre.

La consulta autenticada de GitHub Actions mediante lectura de credenciales fue rechazada por revisión automática y no se ejecutó. No se insiste ni se extraen tokens. El push normal solicitado usa el flujo Git existente; su confirmación se verifica comparando HEAD con refs/heads/main remoto. El resultado del workflow remoto no se atribuye a las comprobaciones locales.

## Lo que sigue

1. Ensayar Gateway_Debug real: OFF inicial, ready_mask=3, cuatro tareas activas, J1→B/J2→A, retención/reselección y pote. Registrar ADC, última respuesta/fase/fallos DALI, picos de colas y margen de stacks.
2. Verificar captura y tiempos bajo FreeRTOS, independencia ante fallo y comportamiento óptico del fade/STOP. La inversión física aún no fue confirmada por el usuario.
3. Implementar half duplex ESP32↔J7/PA3 y contrato binario READY/ERROR con fixtures C/Python. El puerto host permanece offline; no abrir READY artificialmente ni introducir TX por PA2.
4. Probar KNX↔LED real de extremo a extremo después de esa integración. Las fotos del montaje pueden añadirse cuando el usuario las comparta; no forman parte de la evidencia actual.

[Guía RTOS](../firmware/rtos-principal.md), [reporte141](../../tests/results/rtos-dali-integracion-software-20261124.json), [bitácora](../../Software/python/KNXBridge/BITACORA.md).
