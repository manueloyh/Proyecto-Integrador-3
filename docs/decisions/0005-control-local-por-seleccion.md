# ADR 0005 Control local por selección y nivel independiente

Fecha: 23/11/2026. Estado: adoptado para el comportamiento local; implementado y probado en software de banco, con respuesta rápida informada por el usuario y ensayo de suavidad del perfil130 pendiente.

## Decisión

Cada switch habilita la edición del driver correspondiente con un único potenciómetro. Al activarlo, el driver toma inmediatamente la posición filtrada actual del pote; no se exige moverlo ni cruzar el nivel anterior. Mientras siga activo, acompaña los cambios. Al desactivarlo, conserva la última consigna, incluido OFF. Activar o desactivar selección no es TOGGLE.

| J1 | J2 | Efecto del potenciómetro |
|---|---|---|
| Inactivo | Inactivo | Ninguna luz cambia; cada una conserva su consigna |
| Activo | Inactivo | Edita B; A conserva la suya |
| Inactivo | Activo | Edita A; B conserva la suya |
| Activo | Activo | Edita ambas según el MIN/MAX propio de cada driver |

La asignación del montaje es J1/PA0→B, dirección corta1; J2/PA1→A, dirección0 (inversión solicitada el24/11/2026 por el montaje físico); J3/PA4/ADC1_IN4→pote común. Se conserva calibración 30..2000, promedio de cuatro conversiones y sentido configurable. Desde149,26/11/2026, reversed=true por el montaje real: horario aumenta brillo y antihorario llega a OFF; no cambia la calibración ADC. Las consignas se retienen en RAM durante la ejecución. El arranque/reset mantiene la política OFF y apertura inicial requerida; no se escribe el nivel en Flash al bajar un switch.

## Apagado y regulación progresiva

El pote ahora manda OFF en el extremo bajo. Sobre la posición normalizada 0..4095, se entra en OFF al llegar a 82 o menos, aproximadamente 2 %, y se sale al llegar a 123 o más, aproximadamente 3 %. Entre ambos umbrales se conserva el estado anterior; al arrancar en esa zona se parte de OFF. La diferencia evita conmutaciones por ruido. Los umbrales son una elección inicial de software, ajustable después del ensayo.

Fuera de OFF, se interpola progresivamente entre MIN LEVEL y MAX LEVEL propios de cada driver desde la posición 123 hasta 4095. El extremo inferior encendido se mantiene en MIN LEVEL dentro de la histéresis. Los códigos son consignas DALI, no una medida fotométrica ni una curva lineal con el giro. La revisión130 solicita FADE TIME código1, de0,707 s nominales, y conserva un objetivo cada50 ms por canal para combinar respuesta y suavidad. En128 se ensayó código0 y el usuario informó respuesta rápida con saltos. El perfil previo a128 usaba0,707 s y500 ms entre objetivos. La transición óptica del perfil130 queda pendiente de prueba. Una transición física puede terminar después de desactivar la edición.

Si la lectura ADC no es válida, el driver conserva su última consigna. Seleccionarlo sin una primera lectura válida no enciende con un nivel de respaldo. Con lectura válida y selección todavía activa, se adopta el valor nuevo. Un driver no seleccionado nunca toma movimientos posteriores del pote.

## Retención y entrega de la última edición

La entrada publica una muestra al seleccionar, mientras permanece seleccionada y al deseleccionar después del antirrebote de 30 ms. Se congela esa última muestra aunque el primer plano esté ocupado o exista un envío limitado por frecuencia. Bajar el switch no cancela una consigna pendiente: se entrega el último valor de esa edición y se retiene. Una reselección publica el pote actual aunque su posición no haya cambiado.

El banco captura posición/estado OFF mediante un único productor SysTick y una revisión publicada al terminar. El primer plano comprueba la revisión antes y después de leer la muestra para no mezclar datos si lo interrumpe el productor. La decisión del nivel por equipo y las transacciones DALI se mantienen en el primer plano. Los semibits siguen a cargo de TIM1/DMA y RX de TIM2. Desde el perfil128 se envían primero los objetivos de ambos equipos, se marcan las observaciones como desconocidas y se verifica nivel/status después de100 ms sin otro envío o por vencimiento periódico de un segundo. Enviar no equivale a confirmar actuación; arranque, stop y recuperación mantienen OFF verificado.

Stop explícito, fallo de comunicación o fallo de equipo conservan la recuperación por OFF y la apertura requerida antes de reactivar. Son excepciones a la retención normal. La prioridad de seguridad no depende de que un switch esté seleccionado.

## Relación con el firmware final y KNX

Esta decisión sustituye las reglas locales de TOGGLE, aplicación global del pote y bandas de la revisión A/ADR 0004. También sustituye el control de banco anterior donde abrir el switch mandaba OFF. No cambia KVT v1, el payload TP completo ni la responsabilidad de Python como transceiver.

En el firmware final, Task_Inputs debe publicar selección y la muestra asociada; Gateway conserva el estado por equipo y DALI tiene un único propietario. No ejecutar el controlador de banco como segundo dueño del bus. Las transiciones de selección y su muestra final no pueden perderse por coalescer solamente el último estado de un GPIO.

Acuerdo del24/11/2026: mientras un equipo está seleccionado, manda el pote y se descartan las órdenes KNX de actuación dirigidas a ese equipo, sin encolarlas para después. Al deseleccionar se conserva su última consigna local y se aceptan órdenes KNX nuevas. El otro equipo sigue aceptando KNX si no está seleccionado; consultas y diagnóstico no son órdenes de actuación. El núcleo portable implementa y prueba este arbitraje en140; la integración de tareas está compilada en141 y su ensayo en placa sigue pendiente. Se conserva subir/bajar del demo mediante DPT3.007. Las GAs básicas se fijan abajo; el usuario elige recorrido4s/rango, paso finito según StepCode, ambos break como STOP, subida desde OFF a partir de MIN y bajada hasta MIN sin apagar. El núcleo140 lo prueba con dobles; temporización óptica y feedback progresivo siguen pendientes. Una deselección por sí sola no es una orden de apagado ni motivo para reproducir órdenes KNX antiguas. No convertir niveles progresivos válidos en error LEVEL_OUTSIDE_BANDS por aplicar el esquema histórico de tres bandas. Mantener deseado, enviado y observado separados, con invalidez explícita cuando no hay respuesta.

## Mapping del banco ETS: órdenes y estado ON/OFF

Revisión guiada del24/11/2026, proyecto KV v2.5 - demo, ETS6 6.4.1. D4 conserva IA1.0.1; CH4 pasa a Dimming + 1-bit Feedback y CH5 mantiene ese modo. Se acuerda esta tabla para el firmware; no está implementada aún:

| Equipo DALI | Canal D4 | Objeto | Función | GA | DPT | Flags D4 observados |
|---|---|---|---|---|---|---|
| A,0 | CH4 |31| Orden ON/OFF |0/0/2|1.001|C/T|
| A,0 | CH4 |32| Orden relativa subir/bajar/break |0/0/14|3.007|C/T|
| A,0 | CH4 |33| Estado ON/OFF desde gateway |0/0/3|1.001|C/W|
| B,1 | CH5 |41| Orden ON/OFF |0/0/6|1.001|C/T|
| B,1 | CH5 |42| Orden relativa subir/bajar/break |0/0/7|3.007|C/T|
| B,1 | CH5 |43| Estado ON/OFF desde gateway |0/0/8|1.001|C/W|

Las capturas muestran vínculos31/32/33 a2/14/3 y DPT3.007 en0/0/14. Esa familia aparece como3-bit controlled en ETS: son3 bits de paso más1 de dirección, total4. Tras desvincular D0, tres capturas de Associations acreditan que0/0/6,7,8 tienen solo D4 objetos41,42,43 respectivamente. El usuario confirma Associations=1 y solo D4 en0/0/2,3,14. El24/11 el usuario informa ambas descargas D0/D4 completadas correctamente. Captura posterior de CH4 muestra dos telegramas hacia0/0/2 y cuatro hacia0/0/14 tras dos cortas y dos largas. El usuario identifica como A una segunda captura con valores01/00 ON/OFF y0D/08/05/00 relativos: subir StepCode5,break, bajar StepCode5,break. Paso nominal6,25% (ETS muestra6%). Se aceptarán ambos break08/00 por StepCode0; no son valores absolutos ni opcodes DALI. CH5 se confirma después con dos telegramas a0/0/6 y cuatro a0/0/7, misma secuencia01/00/0D/08/05/00. Emisión de comandos de ambos canales observada. Inyección manual ETS1/0 en0/0/3 confirma indicación roja/normal de CH4 con CH5 sin cambio; evidencia en [feedback A](../../tests/results/ets-feedback-a-20261124.json). El usuario confirma asimismo inyección1/0 en0/0/8: CH5 se marca/desmarca sin cambiar CH4 ([registro B](../../tests/results/ets-feedback-b-20261124.json)). Mapping básico de órdenes y recepción de feedback A/B comprobado en KNX Virtual; temporización e integración con STM32/DALI pendientes. No hay frames completos exportados. Evidencia: [A](../../tests/results/ets-a-relativo-20261124.json) y [B](../../tests/results/ets-b-relativo-20261124.json). El éxito de descarga y tráfico de D4 no acreditan el funcionamiento del gateway físico integrado.

Esto fija el mapping de mando y estado ON/OFF del banco. No asigna GA de brillo observado, validez ni fallo: esos objetos de la arquitectura siguen pendientes. El núcleo usa4s/rango y pasos finitos, con las reglas desde OFF acordadas; la validación física de tiempos/fade y STOP sigue pendiente. D0/D7 no deben emitir estados o actuar en las GAs del gateway. El feedback se construirá desde observaciones DALI válidas en STM32, no desde la solicitud ni TX_CON.

## Verificación de esta etapa

Pruebas host cubren retención distinta de A/B, ambos selectores, adopción sin movimiento, OFF retenido, ruido/histéresis, ADC inválido, rebotes, ediciones que terminan antes de servir DALI, cambios posteriores a deselección, stop, fallos/recuperación, wrap y fade. Local_Debug y P3_Debug compilan. El ensayo con los dos drivers, la impresión de local_status/local_pot_status y el ajuste de la zona OFF se registrarán al cargar esta versión.

Implementación portable del24/11/2026: [núcleo principal](../firmware/nucleo-principal.md), fuentes Software/firmware/stm32/App y [evidencia140](../../tests/results/nucleo-principal-software-20261124.json). Mantiene el banco separado hasta integrar tareas/periféricos; no supone MIN/MAX reales de B ni UART interoperable.
