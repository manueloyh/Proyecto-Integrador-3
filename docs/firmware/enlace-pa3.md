# Enlace de diagnóstico ESP32 y STM32 por PA3

> Estado158: READY/ERROR y KVT operativo; switching A/B y dimming/STOP confirmados por el usuario. [Guía](knx-virtual-serial.md) y [política de botones ADR0008](../decisions/0008-dimming-mantenido-knx-virtual.md). Puente indefinido activo; no lanzar otro dueño de COM6. Las notas de pendientes siguientes son históricas.

> Estado157: op03/83 transporta KVT con control READY/ERROR según [ADR0007](../decisions/0007-ready-error-kvt-pa3.md); op02 conserva diagnóstico. Ya cargado en ambas placas; switching A/B confirmado. [Guía](knx-virtual-serial.md). Dimming completo pendiente de paso ETS100%.

> **Estado156,26/11/2026:** diagnóstico físico aceptado con timeout normal250ms. Se cargó Gateway_Debug corregido:24solicitudes/respuestas sin errores;20mediciones PC de82–101ms y dos probes después de reiniciar ESP32. El escaneo de pilas se mueve de Task_DALI al idle (una pila/250ms) para evitar demorar Task_KNX. No se cambia baudrate ni ventana ESP32. [Reporte156](../../tests/results/pa3-latencia-corregida-20261126.json). READY/ERROR/KVT y sesión KNX siguen pendientes. Los estados fechados anteriores conservan su alcance histórico.

> Resultado155,26/11/2026: enlace bidireccional observado con tres respuestas STM1 en591–677ms al usar una ventana de2s solo en RAM ESP32. El timeout normal250ms todavía falla; no declarar aceptada esa configuración. Flash Gateway_Debug matched, cuatro tareas avanzando, panic0. Falta perfilar la latencia y el error RX inicial. [Reporte155](../../tests/results/pa3-swd-latencia-20261126.json).

> Investigación152,26/11/2026: USB COM6 y archivos de la ESP32 verificados. El primer peer causa3 se repitió sin aislamiento confirmado; el usuario aclara que G27 aún tenía cable. Se aplica corrección ESP32 Pin antes de UART porque el orden anterior desconecta TX de la matriz GPIO (observado198→256). No se cambian STM32, baudrate, framing ni ventanas. Después de confirmar G27 libre, la corrección en RAM pasó tres ensayos y main.py quedó actualizado/verificado. Dos --peer aislados posteriores pasaron el eco y terminaron en el timeout esperado del STM32 ausente. Retomar ahora la reconexión; peer STM32 aún pendiente. [Detalles](../../Software/firmware/esp32_bridge/README.md).

> Actualización150,26/11/2026: reloj y avance de cuatro tareas confirmados148; control local autónomo de ambos drivers y nuevo sentido horario aceptados149–150. El diagnóstico PA3 es ahora el siguiente ensayo. Todavía no se recibió salida --peer. Las notas de pendientes de cierre147 y de paquetes/parches siguientes son antecedentes.

Estado al cierre147: el usuario informó ejecución de las cuatro tareas y panic=0
con la corrección146. La segunda muestra de contadores y las consultas --peer
no se ejecutaron por falta de tiempo. No hay aceptación física del enlace PA3.
Retomar según el [cierre del25/11](../reports/cierre-sesion-20261125.md).

Actualización146: la primera carga Gateway_Debug compiló con0 errores y ambas
secciones matched, pero se detuvo antes de ejecutar tareas por discrepancia de
bits de prioridad NVIC. Aplicar la [corrección medida](prioridades-nvic.md) y
comprobar panic=0 y cuatro iterations crecientes antes del cableado siguiente.

Incremento145 del25/11/2026. La consulta USB del puente ESP32 se confirmó por
salida del usuario. Se agrega al Gateway_Debug un peer de diagnóstico por J7/PA3.
La prueba física de este peer queda pendiente. La sesión de aplicación KNX,
READY/ERROR y la composición serial del transceiver aún deben completarse.

## Extremo STM32

USART2 recibe por PA3 a38400 8N1 con BRR208 para APB1 de8MHz. El error nominal
respecto de38400 es +0,16%. PA3 es RX hardware; la transmisión en la misma línea
se genera con TIM3_UP y DMA1 canal3 escribiendo BSRR de GPIOA. El pad PA3 usa
open drain durante TX y entrada con pull-up en RX. El código nunca activa PA2.
TIM1/TIM2 conservan el backend DALI. DMA3 tiene prioridad inferior al DMA5 DALI.
Las IRQ USART2 y DMA3 no llaman APIs de FreeRTOS.

Se conserva una solicitud en vuelo. Después de recibir la trama completa se
esperan al menos10ms para que ESP32 retire su eco. La respuesta de47bytes usa
8N1, ocho bits LSB-first y reposo alto; el último dato DMA es un stop alto.
Un watchdog de80ms restaura RX/libera PA3 ante falta de finalización DMA.
El timer de transmisión sigue funcionando durante una pausa de depuración,
para completar los datos DMA y terminar en reposo alto.

Las tramas tienen la envolvente SB compartida con el puente. Solo EXCHANGE02
con payload vacío y nonce distinto de cero pide diagnóstico. La respuesta82
conserva secuencia/nonce y contiene32bytes, formato <4s7I. Marcador STM1 y campos
clock_hz, ready_mask, host_online, rx_errors, tx_errors, rx_frames y tx_frames.
Se conserva g_shb_pa3 para observar errores/contadores mediante gateway_peer_status.
Paquetes de aplicación siguen sin admitirse en esta etapa.

## Aplicar fuentes y compilar

Las fuentes143–146 y los scripts ya están incorporados a main desde3d2dfea.
Con el checkout actualizado no reaplicar STM32_PA3.patch ni otros parches del
paquete histórico. El usuario ya cargó Gateway_Debug, comprobó reloj/tareas y
probó control local con el nuevo sentido del pote. No se requiere otra carga
únicamente para ejecutar el diagnóstico PA3 existente.

En CubeIDE refrescar F5 y seleccionar Gateway_Debug. Clean/Build debe compilar
App/Protocol/bridge_wire.c y Platform/STM32F103/host_pa3.c, además de las fuentes
anteriores. El archivo esperado sigue siendo Gateway_Debug/smarthouse_bridge_gateway.elf.
El perfil existente Gateway OpenOCD usa ese ELF. Comprobar coincidencia de
.isr_vector y .text al cargarlo. La carga y el funcionamiento local posteriores se registran en148–150; la consulta --peer física sigue pendiente.

## Estados de alimentación para preparar el cableado

1. Desenchufar de la pared ambos drivers DALI y la fuente de24V.
2. Retirar USB del ESP32, del ST-Link y cualquier otra alimentación MCU/carrier.
3. Preparar y revisar las dos conexiones de datos/masa con todo apagado.

| ESP32 | Carrier STM32 |
|---|---|
| G27, GPIO27 | J7.2, línea de datos hacia PA3 por R20 |
| GND | J7.1, GND MCU |

Las alimentaciones se mantienen independientes. ESP32 recibe su USB y STM32 usa
el esquema ST-Link3,3V ya verificado para la carrier. GND MCU, GND_DALI y DALI_B
conservan sus dominios documentados. La masa del enlace es exclusivamente J7.1.
Conservar J5/JP7 y fuentes según el montaje confirmado antes del ensayo.

## Primer ensayo con fuente de bus y drivers apagados

La preparación y la grabación STM32 se hacen con fuente24V y ambos drivers
apagados; ESP32 permanece separado durante la carga. Después de terminar esa
etapa, retirar toda alimentación antes de colocar los dos cables anteriores.
Al volver a alimentar, STM32 primero y ESP32 después. Antes de retirar potencia
de STM32, retirar el USB de ESP32 para evitar aplicar señal a una MCU apagada.

Gateway_Debug puede correr autónomo, con BOOT0=0 y reinicio después de cerrar
debug/OpenOCD; no es necesario depurar mientras se prueba el montaje. Si se usa
depurador, reanudar con F8. El probe necesita CPU corriendo. Desde la raíz del
repositorio (COM3 fue el puerto observado; usar el actual):

```powershell
python .\Software\python\esp32_bridge_probe.py --port COM3 --peer
```

Esperado STM32 OK con clock_hz=8000000, host_online=0, rx_errors=tx_errors=0 y
al menos una trama RX. La primera respuesta puede mostrar tx_frames=0 porque
su contador se toma antes de transmitirla. La repetición debe aumentar contadores.
ready_mask=0 es esperable con el bus y los drivers sin alimentación; conservar
los fallos DALI de esa condición como diagnóstico y no exigir ready_mask3 aquí.

Capturar salida completa de dos consultas. Si hay depurador disponible, consultar además gateway_peer_status al terminar.
Si hay error, conservar contadores/fase antes de resetear. Esta prueba verifica
el transporte de diagnóstico. La aceptación KNX hacia los LED requerirá cerrar
la sesión y ejecutar la campaña funcional con las alimentaciones preparadas.

## Verificación de software

Las pruebas nativas agregan147 comprobaciones de framing y451 del backend PA3
sobre registros dobles, incluyendo8N1, eco inhibido, stop alto, plazo10ms,
watchdog, error DMA, overflow, nonce y wrap. Se repiten las suites del núcleo,
ejecutor, PHY DALI, cuatro tareas y P3. Los dobles no miden tensión ni jitter.

El GCC instalado en la sesión falla al iniciar por reubicación DLL. LLVM/Clang23
sí permite pruebas nativas y compilación/enlace Cortex-M3. Para LLD se usa una
copia temporal del linker con MEMORY declarado antes de ORIGIN y sin la anotación
GNU READONLY; el linker del repositorio se conserva para CubeIDE/GCC. Se omite
solo una advertencia nueva de Clang sobre variable upstream de FreeRTOS sin uso,
sin editar proveedor. El enlace de comprobación reserva13524B RAM, deja6956B y
usa20216B deFlash, sin heap. Son cifras de enlace Clang y no high-water físico.
El binario de aceptación será el generado en CubeIDE en la laptop del usuario.
