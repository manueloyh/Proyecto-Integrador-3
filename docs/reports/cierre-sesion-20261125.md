# Cierre de sesión — 25 de noviembre de 2026

El usuario pide guardar el avance en un commit local y continuar el26/11/2026.
La última prueba indicada no llegó a ejecutarse. El enlace físico ESP32↔STM32
y KNX hacia LED permanecen pendientes. No se afirma publicación en GitHub.

## Avance y evidencia

- ESP32 WROOM-32, CP210x COM3, chip informado ESP32-D0WD-V3 rev3.1 y Flash4MB.
  MicroPython v1.26.1 grabado. La corrección de buffers compatibles permitió
  la respuesta real `USB OK: SHB-ESP32/1;GPIO27;38400;8N1;OD`.
- Gateway_Debug incorpora un diagnóstico de lectura por PA3: USART2 RX,
  TX open drain con TIM3_UP/DMA1Ch3 y framing C/Python correlacionado. El
  diagnóstico mantiene cerrada la sesión de aplicación KNX.
- El usuario informó compilación CubeIDE con0 errores y .isr_vector/.text
  matched. El primer arranque se detuvo con panic=1 antes de ejecutar tareas.
  bt identificó port.c:340; la máscara de prioridad leída fue0xE0, frente al
  valor configurado0x50. Se conserva ese fallo y su corrección.
- El perfil de banco ahora usa3 bits, kernel0xE0, umbral FreeRTOS0xA0,
  DMA PA3 0xC0, USART2 0xE0 y TIM2 DALI0. CMSIS y FreeRTOS de proveedor
  permanecen sin editar y las aserciones siguen activas. Revalidar el perfil
  si se cambia el módulo. La lectura no identifica el silicio.
- Después de la corrección, el usuario informa panic=0 y las cuatro tareas
  ejecutadas. No entregó una segunda muestra de avance ni reloj tras corregir.

| Campo observado en el último GDB | Valor |
|---|---|
| iterations Inputs/KNX/Gateway/DALI | 1322 / 1322 / 5296 / 796 |
| stack libre, palabras de32 bits | 170 / 318 / 264 / 392 |
| queue_full | 0 / 0 / 0 |
| ready_mask / host_online | 0 / 0 |
| dali_last_result / dali_faults | 4,4 (IO_ERROR) / 5,5 |
| panic | 0 |

Los fallos DALI son compatibles con el montaje indicado con fuente y drivers
apagados. Esta lectura no valida la salida luminosa, rendimiento sostenido ni
el enlace PA3. La [salida íntegra](../../tests/results/gateway-arranque-bus-apagado-20261125.json)
conserva el alcance de la observación del usuario.

## Verificación de software conservada

28 pruebas Python raíz y suite C aprobadas:50 prioridades NVIC,453 PA3,147
framing,53285 núcleo,44 ejecutor,2065 PHY y79430 cuerpos de tareas. Regresión
P3 del incremento145 aprobada, sin cambios posteriores en sus fuentes. El
enlace Cortex-M3 de comprobación con Clang/LLD pasó; GCC del entorno del
asistente no pudo iniciar y se conserva esa limitación. El usuario compiló
con CubeIDE en su equipo. El binario de aceptación se genera allí.

La suite C y las28 pruebas Python se repitieron en el checkout real antes del
commit, con resultado aprobado. [Reporte de cierre](../../tests/results/cierre-software-20261125.json).

Reportes: [USB](../../tests/results/esp32-usb-correccion-20261125.json),
[PA3](../../tests/results/pa3-diagnostico-software-20261125.json),
[NVIC](../../tests/results/gateway-nvic-3bits-20261125.json).
Los tests con dobles no sustituyen las pruebas físicas pendientes.

## Retomar el26/11

1. Revisar primero el estado real de alimentación y conexiones. Fuente24V y
   ambos drivers desenchufados. ESP32 separado y sin USB para verificar arranque.
2. Usar Gateway_Debug y el perfil smarthouse_bridge Gateway OpenOCD, una sola
   instancia del servidor. Mantener el esquema ST-Link3,3V ya verificado.
   Con CPU en marcha, obtener una nueva lectura de SystemCoreClock y dos
   muestras de g_shb_rtos.iterations separadas por ejecución. Esperar8MHz,
   panic=0 y avance de las cuatro tareas. ready_mask=0 sigue siendo esperable.
3. Terminar debug/OpenOCD y retirar todas las alimentaciones antes de cablear.
   ESP32 G27→J7.2, GND→J7.1. Mantener independientes las fuentes y separados
   GND MCU, GND_DALI y DALI_B. No unir rieles de3,3/5V entre placas.
4. Alimentar STM32 primero y ESP32 después. Con BOOT0=0 y sin depurador que
   detenga la CPU, ejecutar desde la raíz del repositorio dos veces:

   ```powershell
   python .\Software/python\esp32_bridge_probe.py --port COM3 --peer
   ```

5. Conservar ambas salidas. Esperar STM32 OK, reloj8000000, errores RX/TX0 y
   contadores en avance. La primera respuesta puede mostrar tx_frames=0.
   Ante error, conservar estado antes de resetear. La guía [PA3](../firmware/enlace-pa3.md)
   detalla el diagnóstico. Mantener DALI apagado durante todo ese ensayo.

Después se completarán READY/ERROR/KVT físico y la integración serial con el
transceiver KNX, antes de la campaña de actuación sobre los LED.

Se indicó cierre seguro: retirar primero USB de ESP32 si está conectado y luego
ST-Link, con fuente24V y drivers desenchufados. El usuario no confirmó aún que
ese apagado se haya realizado. No hay recordatorio automático programado.
