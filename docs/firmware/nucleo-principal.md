# Núcleo principal con selección local y dimming KNX

El núcleo C de Software/firmware/stm32/App implementa las decisiones comprobadas en el banco y el mapping observado en ETS el24/11/2026. Recibe eventos locales ya filtrados, telegramas KVT/TP y resultados de un ejecutor DALI; produce objetivos por equipo y feedback desde observaciones válidas. El target [Gateway_Debug](rtos-principal.md) integra ahora cuatro tareas, ADC y ejecutor DALI; su validación física y el enlace PA3/ESP32/READY siguen pendientes para controlar la placa con KNX.

## Configuración y responsabilidades

| Equipo | DALI | Canal D4 | ON/OFF | Relativo | Estado ON/OFF |
|---|---|---|---|---|---|
| A |0|CH4|0/0/2|0/0/14|0/0/3|
| B |1|CH5|0/0/6|0/0/7|0/0/8|

Config/bench_mapping.h fija solo estas GAs y habilita el perfil lógico básico de prueba. No activa salidas físicas. Los rangos MIN/MAX de cada equipo se entregan al inicializar Gateway. A149..254 es el rango leído antes; B100..230 en la suite es un doble sintético y debe sustituirse por su lectura real al integrar. Los objetos de brillo observado, validez y fallo de la arquitectura siguen sin GA; no se inventan ni se publican estados desconocidos como OFF.

El parser TP conserva los seis bits disponibles de la APDU corta. El DPT no viaja en el telegrama: lo determina la GA. Mapping admite únicamente valores0/1 para ON/OFF y0..15 para relativo; rechaza una representación de un byte en esas GAs, bits reservados, Write hacia estado, Response hacia comando y GAs ajenas. Un Read válido de estado solicita consulta física; no devuelve el deseado.

## Control local y prioridad

Desde141, J1 selecciona B y J2 selecciona A por el montaje físico. La tarea de entradas debe producir ShbLocalEdit con selección armada y estable tras30ms, posición filtrada0..4095, zona OFF del pote y secuencia por canal. Se conservan el algoritmo de ADC5ms, promedio de cuatro, calibración30..2000 e histéresis de P3; este incremento consume sus snapshots, sin duplicar el driver ADC.

Seleccionar adopta la lectura actual. Mientras un equipo está seleccionado se descartan sus órdenes KNX de actuación, sin replay al liberarlo. El otro equipo sigue independiente. Deseleccionar conserva la última edición, incluso si terminó mientras el consumidor estaba ocupado. El productor debe congelar y entregar esa muestra final; no construirla desde una lectura posterior del pote ni perderla al coalescer GPIO. La secuencia se ordena módulo32bits, con menos de2^31 eventos pendientes. Un ADC inválido no fabrica un nivel de respaldo.

Los eventos de selección y KNX se aplican en orden en un único Gateway. Las consultas no son órdenes de actuación y siguen admitidas durante edición. El productor conserva el requisito de abrir los selectores al arrancar/recuperar antes de armarlos; no confundir GPIO cerrado con selección ya armada.

## Regulación relativa acordada

El usuario eligió recorrido lógico completo de4s. Un paso parcial consume la fracción correspondiente de ese tiempo, según el margen que quede hasta el límite; no se aplica4s a cada paso pequeño. El rango KNX se representa con6400 unidades para conservar exactamente los siete tamaños de paso de DPT3.007. La conversión a códigos DALI es progresiva y acotada a MIN/MAX; no describe una curva fotométrica medida.

| Dato observado | Interpretación |
|---|---|
|0D|Subir, StepCode5:1/16 del rango, nominal6,25%|
|08|Parar, StepCode0, bit de dirección1|
|05|Bajar, StepCode5:1/16 del rango, nominal6,25%|
|00|Parar, StepCode0, bit de dirección0|

Ambas paradas cancelan el movimiento pendiente, incluso si su dirección no coincide con la orden anterior. Un paso es finito: no sigue indefinidamente si se pierde break. Una nueva orden sustituye el movimiento pendiente desde su posición calculada actual. Subir desde OFF enciende desde MIN; bajar estando OFF lo conserva. Bajar estando encendido llega a MIN, sin apagar. ON/OFF se encarga del apagado y ON recupera la última consigna no nula, o MIN si aún no hubo una.

Gateway calcula objetivos a partir del tiempo transcurrido; no bloquea esperando la rampa. Mantiene intervalo mínimo50ms entre envíos ON de un mismo canal y permite OFF prioritario. El ejecutor sigue serializando el bus: el intervalo lógico no es una garantía de latencia óptica. El fade corto del banco pertenece al perfil del driver que deberá preparar DALIManager. STOP congela los objetivos del núcleo; un fade físico ya enviado puede continuar hasta ese último nivel. La detención óptica debe verificarse al integrar.

## Integración con DALI y host

1. Inicializar Gateway con direcciones distintas y rangos válidos. Ambos objetivos parten de OFF, observaciones inválidas y host cerrado.
2. Obtener cada ShbActuation inicial y ejecutarlo mediante un único DALIManager. Gateway habilita cada canal tras observar ON/OFF válido en OFF y nivel válido0. Un fallo de A no impide inicializar B.
3. Admitir snapshots locales y órdenes KNX en el único propietario de Gateway. Dar servicio periódico a shb_gateway_tick con reloj monotónico uint32.
4. Obtener objetivos pendientes, conservar su revisión en el ejecutor y llamar shb_gateway_sent solo tras completar el envío. No readmitir repetidamente una revisión que ya esté en cola. Un envío no valida estado.
5. Devolver observaciones con el token original. Una revisión obsoleta, dirección incorrecta o resultado duplicado no modifica el objetivo actual. Una contradicción válida se conserva como observación y FAILED; no se convierte en dato desconocido ni en éxito.
6. Construir KVT TX_REQ de ON/OFF solo desde observación válida de la revisión vigente. La IA de origen se entrega explícitamente y debe coincidir con el túnel. GroupValueRead requiere consulta física nueva y su contexto; el helper de Response no administra ese contexto.
7. Abrir la compuerta lógica host únicamente desde la sesión READY vigente cuando exista su contrato binario. Al cerrar, congelar las rampas KNX y descartar solicitudes anteriores, sin replay; control local permanece disponible.

Esta etapa no contiene gestor de cola/TX_CON, consulta independiente con deadline, política completa de fallos/status del driver ni caducidad periódica de observaciones: son responsabilidades de integración. Las funciones puras no sustituyen esos servicios ni deben llamarse desde varias tareas simultáneamente.

## Pruebas reproducibles

```text
python -B tools/test_firmware_core.py --cc cc
python -B tools/test_firmware_core.py --cc RUTA_ZIG --cc-arg cc
python -B tools/test_firmware_core.py --arm --cc RUTA_ARM_GCC
```

La suite prueba equivalencia del mapa local con P3 para cada posición del pote, prioridad/retención, ADC simulado y edición final congelada, pasos0..15, STOP en ambos sentidos, límites, wrap, desconexión, observaciones obsoletas, startup independiente y gating. Conserva vectores históricos KVT y genera frames sintéticos a partir de los valores de datapoint observados en A/B. No atribuye esos frames generados a una exportación real de ETS.

Los reportes quedan en build/firmware-core/native y arm. El segundo compila solo objetos de los módulos; no produce un ELF para grabar. La prueba de pipeline usa un puerto DALI simulado y no abre KNX Virtual, UART ni SWD.

## Relación con la rama de integración

Se auditó origin/firmware/v1-integracion-banco en024950243ffbeec2bdf0fc471189fc0ceb5fe861. KVT se reutiliza sin cambios; el parser TP y la separación de capas sirven de base. La rama usa reglas anteriores de TOGGLE/bandas y UART TX por PA2, por lo que sus tareas/board no se fusionan ni se enlazan con este núcleo sin adaptación. El nuevo perfil usa selección, progresivo, dimming relativo y half duplex ESP32↔J7/PA3. El contrato binario READY/ERROR y la asignación final de recursos de PA3 siguen abiertos.

El incremento141 integra tareas, periféricos y ejecutor en Gateway_Debug; consulta MIN/MAX reales por canal y mide memoria del ELF. [ADR0006](../decisions/0006-tareas-y-ejecutor-dali.md) y [guía RTOS](rtos-principal.md) especifican colas, deadlines y recuperación. Se invierte J1→B/J2→A. Falta el ensayo físico de este target y conectar half duplex/sesión con fixtures C/Python. Local_Debug y P3_Debug permanecen como referencia.
