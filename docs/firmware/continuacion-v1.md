# Continuación del firmware V1

Estado al 09/11/2026. Referencia normativa de diseño: [arquitectura V1](../architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md).
Esta entrega implementa una parte de F2/F3 y piezas puras de F5/F6. No completa F1,
F4 ni una integración en placa. Seguir por entregas pequeñas, compilables y revisables.

## 1. Reproducir la base antes de editar

```sh
python tools/test_firmware_core.py --cc gcc
python -m unittest discover -s tests/unit -p "test_*.py" -v
python tools/verify_hardware.py
```

Leer [App/README](../../firmware/stm32/App/README.md) y los headers públicos.
Las pruebas nativas no necesitan esclavos, ETS ni interfaz serial. El informe de
ejecución y hashes se genera en `build/firmware-core/report.json`.

## 2. Entregas todavía desarrollables sin esclavos

1. **DALIManager completo con puerto de driver inyectable.** Consumir el planner
   existente; implementar INIT_OFF de 500 ms, máximo dos intentos, actuación de
   2000 ms y consulta de 4000 ms contando residencia; verificación de status/nivel,
   supersession, recuperación y resultados independientes de GET_STATE. Modelar
   el perfil de bits/status/fade como configuración validada. Probar silencio,
   respuesta contradictoria, resultado obsoleto y equipo ausente sin bloquear al otro.
2. **Publicación KNX y TX_CON.** Ordenar flags/fault antes de valores; no publicar
   número para valor inválido. Responder Read con Response, no Write. Añadir una
   única TX pendiente, SEQ variable y plazo de 8 s; sin reintento transparente tras
   incertidumbre. Probar duplicados, respuesta ajena y reconexiones.
3. **ADR común PC/MCU para READY/ERROR (B1).** Acordar versiones, opcodes,
   correlación/epoch, longitudes y errores locales con fixtures C/Python. Hasta
   entonces usar el puerto lógico probado, sin emitir TYPE 04/05 inventados.
4. **FreeRTOS estático.** Incorporar versión y licencia verificadas del kernel,
   exactamente cuatro tareas y tres colas del documento V1. Agregar adaptadores
   explícitos entre eventos y APIs del núcleo; presupuestos de créditos, fallo por
   pérdida de TOGGLE y notificaciones ISR. No duplicar colas en el planner.
5. **Build integrado separado del PWM.** Revisar `.ioc`, relojes, startup,
   SysTick/TIM4, linker, lista de fuentes y port Cortex-M3; actualizar build portable
   y CI. Mantener un target de referencia PWM claramente identificado. Verificar
   `.map` total dentro de 64 KiB Flash y 20 KiB RAM; tamaños reales de eventos y
   estructuras RTOS. La compilación aislada de App no cubre esto.
6. **Drivers y dobles.** UART DMA circular con contabilidad HT/TC/NDTR, RX/TX
   independientes, detección de pérdida y recuperación de sesión; DALI Output
   Compare/captura con tolerancias y perfil explícitos. Ningún semibit por tick.

## 3. Datos externos para habilitar hardware

| Bloqueo V1 | Registrar antes de habilitar |
|---|---|
| B1 | Contrato de control host y fixtures interoperables |
| B2 | GAs/DPT/flags reales de los 7 objetos de cada equipo e IA de retorno |
| B3 | Modelos y dos direcciones cortas comisionadas distintas |
| B4 | Edición/perfil DALI, ventanas, status, MIN/MAX y fade del equipo |
| B5 | MCU/HSE montados, jumpers, polaridades observadas y calibración ADC |
| B6 | Adaptador UART 3,3 V, retorno por PA2 y alimentación/dominos revisados |

No elegir direcciones de ejemplo para completar estos datos. Si falta un valor,
canal inhibido y diagnóstico explícito. Conservar GND MCU, GND_DALI y DALI_B
separados; ninguna modificación física forma parte de esta implementación.

## 4. Criterio para dar por terminada una etapa

Entregar fuentes y comando reproducible, tests pertinentes, resultado real y
límites. Cuando haya ELF integrado: mapa, configuración y SHA. Cuando haya HIL:
instrumentos, polaridades/tiempos y capturas por caso A01–A28. No presentar
respuesta simulada como observación del esclavo ni TX_CON como éxito DALI.
