# Cómo funciona el firmware y el puente KNX–DALI

La **STM32 decide qué hace cada luz**. La PC convierte y transporta telegramas KNX. La ESP32 comunica el USB de la PC con el único hilo de datos de la carrier. Los LCM-40DA aplican el nivel de salida y responden a consultas DALI. [Puesta en marcha](knx-virtual-serial.md).

~~~mermaid
flowchart LR
    KV["KNX Virtual · D4"] <-->|KNXnet/IP| PC["Python · xknx y KVT"]
    PC <-->|USB serie| E["ESP32 · MicroPython"]
    E <-->|J7 · UART half duplex| S["STM32 · FreeRTOS"]
    SW["J1, J2 y J3"] --> S
    S <-->|J6 · DALI| A["Driver 0 · luz A"]
    S <-->|J6 · DALI| B["Driver 1 · luz B"]
~~~

## Arranque y reparto del trabajo

[main_v1.c](../../firmware/stm32/Platform/STM32F103/main_v1.c) arranca el perfil Gateway_Debug. [board.c](../../firmware/stm32/Platform/STM32F103/board.c) inicializa reloj y periféricos. El perfil trabaja a **8 MHz** con HSE directo y tick FreeRTOS de 1 ms. [app_tasks.c](../../firmware/stm32/App/Tasks/app_tasks.c) crea cuatro tareas y sus pilas estáticamente.

| Tarea | Responsabilidad |
| --- | --- |
| Task_Inputs | Lee los dos contactos y el ADC. Publica la última muestra de control local estable. |
| Task_KNX | Atiende el enlace PA3, la sesión del host y las tramas KVT. Entrega eventos de KNX y prepara las respuestas y el feedback. |
| Task_Gateway | Mantiene un estado por luz, arbitra fuentes y calcula la consigna. Procesa los resultados del ejecutor y decide cuándo el estado observado puede publicarse. |
| Task_DALI | Es dueño del bus DALI. Inicializa cada driver, envía las consignas y lee nivel y estado. |

Inputs y KNX tienen prioridad 2. Gateway y DALI tienen prioridad 3. Las tareas ceden CPU entre iteraciones. Las colas transportan eventos que deben procesarse y los buzones conservan la muestra o consigna más reciente. Si movés rápido el pote, DALI puede aplicar el último nivel disponible sin tener que enviar cada paso intermedio. El diagnóstico de pilas se consulta gradualmente desde la tarea idle para respetar los tiempos del enlace PA3. [Diseño y pruebas RTOS](rtos-principal.md) · [Corrección de latencia PA3](enlace-pa3.md).

## Del botón a la luz y de vuelta al indicador

1. **D4 origina la orden.** Una pulsación corta para encender A produce un GroupValueWrite de 1 bit en **0/0/2**. Una pulsación larga produce un DPT 3.007 en **0/0/14** y otro al soltar. Para B se usan **0/0/6** y **0/0/7**.
2. **Python recibe y adapta el telegrama.** [knx_serial_bridge.py](../../software/knx_serial_bridge.py) abre el túnel y ejecuta el bucle del puente. [serial_gateway.py](../../KNXBridge/serial_gateway.py) coordina la sesión y las transferencias. El transceiver convierte cEMI a una representación KNX TP y la encapsula en KVT. El mapping de luces vive en la STM32.
3. **La ESP32 reenvía la trama.** [esp32_transport.py](../../software/esp32_transport.py) usa USB serie a 115200 con líneas SB1 y datos hexadecimales. [main.py de ESP32](../../firmware/esp32_bridge/main.py) recibe la trama y la intercambia con la STM32 por GPIO27↔PA3. El enlace de un hilo es UART half duplex, **38400, 8N1, open drain**. El puente espera su eco y después la respuesta, con timeout de 250 ms. INFO y el probe de diagnóstico usan operaciones propias. El intercambio operativo **03/83** transporta el contenido KVT opaco.
4. **La STM32 interpreta la orden.** [host_pa3.c](../../firmware/stm32/Platform/STM32F103/host_pa3.c) recibe por USART2 y usa temporizador y DMA para responder por el mismo hilo. [host_control.c](../../firmware/stm32/App/Services/host_control.c) valida la sesión. [knx_protocol.c](../../firmware/stm32/App/Protocol/knx_protocol.c) valida el telegrama y [knx_mapping.c](../../firmware/stm32/App/Protocol/knx_mapping.c) asocia la dirección de grupo con una luz y una función. El evento llega a Gateway.
5. **Gateway decide y DALI aplica.** Si el switch de A la tiene seleccionada, manda el control local. Cuando A está disponible para KNX, ON recupera el último nivel encendido o arranca desde el mínimo si aún no hay uno. DALI envía el nivel al driver 0. OFF se envía como comando dirigido.
6. **Vuelve el estado.** El firmware consulta al LCM por DALI. Una observación válida reporta el encendido de A por **0/0/3** o el de B por **0/0/8**. La respuesta atraviesa ESP32 y Python hasta KNX Virtual. El indicador de D4 muestra estado binario. La confirmación TX_CON positiva acredita el envío del telegrama de vuelta al enlace KNX. El estado luminoso reportado procede de la consulta DALI.

### Sesión y formatos

La apertura usa **HELLO → consulta de READY → ACTIVATE**. Mientras el puente corre se mantienen intercambios con la STM32. La época identifica esa sesión. Si dejan de llegar intercambios válidos, la STM32 vence la sesión tras 3 s y cancela las rampas remotas. Un relanzamiento negocia otra época y acepta acciones nuevas. Los controles locales pueden seguir operando si DALI está disponible.

[KVT v1](../../firmware/stm32/App/Protocol/kvt.c) usa el encabezado A5 5A, versión, tipo, secuencia de 8 bits, longitud de 16 bits little-endian, payload y CRC. El telegrama TP encapsulado tiene su propio checksum. RX_IND lleva una indicación desde KNX. TX_REQ solicita enviar al bus virtual y TX_CON devuelve confirmación. STATUS y ERROR llevan estado de sesión o errores. El transporte SB tiene su propia secuencia. [Contrato READY/ERROR/KVT](../decisions/0007-ready-error-kvt-pa3.md).

## Cómo se calcula el brillo

- **Modo local.** [local_inputs.c](../../firmware/stm32/App/Services/local_inputs.c) estabiliza los switches y filtra el ADC de J3. La calibración real usa los extremos 30 y 2000 y la inversión necesaria para que el brillo suba en sentido horario. J1/PA0 selecciona B y J2/PA1 selecciona A. Al seleccionar, la luz adopta la lectura actual de J3/PA4. Al deseleccionar, conserva la última consigna y vuelve a admitir órdenes remotas.
- **Modo KNX.** Los bytes 0D y 05 del demo piden subir y bajar. En Gateway_Debug se interpretan como el comienzo de un cambio sostenido, con un recorrido lógico completo de 4 s. 08 y 00 son Break y detienen la actualización de la consigna. La política está en la frontera con Gateway y el modo finito DPT 3.007 sigue disponible en el código. [Decisión sobre el perfil de KNX Virtual](../decisions/0008-dimming-mantenido-knx-virtual.md).
- **Nivel real de cada equipo.** [gateway.c](../../firmware/stm32/App/Domain/gateway.c) distingue objetivo, último nivel enviado y nivel observado, y usa revisiones para detectar resultados desactualizados. [brightness.c](../../firmware/stm32/App/Domain/brightness.c) convierte la posición normalizada a un nivel compatible con el mínimo y máximo consultados a cada LCM. OFF se trata por separado. El porcentaje expresa la posición del mando dentro del rango programado del driver.
- **Envío al bus.** [dali_executor.c](../../firmware/stm32/App/Services/dali_executor.c) atiende ambos equipos por turnos, respeta el intervalo entre transacciones y verifica niveles. El arranque configura el fade corto de código 1 si hace falta. Un valor superior a cero se transmite como Direct Arc Power Control. El nivel cero usa OFF. El periférico DALI transmite con TIM1/DMA por PA8 y captura las respuestas con TIM2 en PB10. [Ejecutor, temporización y pruebas](rtos-principal.md).

En GDB, **g_shb_rtos.iterations** permite comprobar el avance de las cuatro tareas. **panic**, **ready_mask**, **dali_phase** y **dali_faults** ayudan a ubicar un fallo. **g_shb_pa3** y **g_shb_host** ayudan a distinguir el enlace eléctrico de la negociación del host. Para comprobar progreso, compará dos capturas con la CPU ejecutándose entre ellas. Para probar la respuesta de las luces, dejá correr la CPU. Las [pruebas automatizadas del gateway](rtos-principal.md) y el [registro de la prueba física](../../tests/results/knx-dimming-mantenido-20261126.json) cubren aspectos distintos del recorrido.

## Propuesta de escenas con efectos

Sí, se pueden agregar con el montaje actual. Una escena fija recuerda niveles. Una escena con efecto activa un generador de consignas en **Task_Gateway**, usando el reloj que ya usa el dimming. Task_DALI continúa enviando los cambios dirigidos. El generador trabaja por luz y guarda por separado el nivel manual previo, para que una animación no lo vaya sobrescribiendo.

| Escena propuesta | Primer ajuste de banco |
| --- | --- |
| Respiración | Ciclo suave de 6 s entre 20 % y 70 % del recorrido útil de cada driver, con una consigna aproximadamente cada 200 ms. Se puede implementar con una tabla precalculada. |
| Intermitente lento | 1 s encendido y 1 s apagado. Comprobar el aspecto con el fade corto actual. |
| Detener | Termina el efecto y recupera la consigna previa de las luces que seguían bajo control de la escena. |

Los valores son puntos de partida. **El fade del driver de código 1 tiene una referencia nominal de 0,707 s** y la transición visible depende del salto y del equipo. Conviene empezar lento, medir con una luz y después probar las dos. El ejecutor debe poder coalescer niveles y seguir haciendo consultas sin tratar cada transición como un fallo. [Guía del fade corto](control-switch.md).

Para el disparo desde KNX, usaría una dirección de grupo nueva con **DPT 18.001**, comando de activación de escena. CH7 o CH8 de D4 son candidatos si están libres y ofrecen **Scene Control** en el proyecto ETS instalado. Para la primera versión bastan tres activaciones y el catálogo en firmware. [D4 KliX, KNX Association](https://support.knx.org/hc/en-us/articles/4505424169874-D4-KliX) · [Especificación DPT 18.001](https://support.knx.org/hc/es/article_attachments/15392631105682).

Probaría primero con reloj simulado la fase, los límites por luz, la parada y la prioridad local. Para una luz seleccionada localmente, el switch y el pote prevalecen. Una orden manual ON/OFF o de brillo reemplaza el efecto en el canal al que se acepta la orden. Conviene cancelar la escena ante pérdida de la sesión remota o fallo DALI del canal, con pruebas de recuperación y sin reinicio automático del efecto. La implementación y la validación física quedan como trabajo futuro.
