# Continuación del firmware V1

Estado al 09/11/2026. Referencia normativa de diseño: [arquitectura V1](../architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md).
Hay núcleo portable, manager/feedback y un target CMSIS/FreeRTOS integrado y
compilado. F1/F4/F5/F6 aún no tienen aceptación HIL. Estado y comandos en
[target V1](target-v1.md). Los dos esclavos ya están disponibles, desconectados
por disipación LED pendiente. El usuario decidió mantener abierto el wire B1.

## 1. Reproducir la base antes de editar

```sh
python tools/test_firmware_core.py --cc gcc
python -m unittest discover -s tests/unit -p "test_*.py" -v
python tools/verify_hardware.py
```

Leer [App/README](../../firmware/stm32/App/README.md) y los headers públicos.
Las pruebas nativas no necesitan esclavos, ETS ni interfaz serial. El informe de
ejecución y hashes se genera en `build/firmware-core/report.json`.

## 2. Próximas entregas

1. **Revisar perfil y pruebas DALI.** Manager, puerto inyectable, INIT_OFF,
   deadlines, fade y resultados ya están implementados y probados con un doble.
   Completar modelo/edición y parámetros reales; medir primero reloj, reposo y
   forward/backward limitado. No repetir commissioning ni cambiar fade por inferencia.
2. **Validar feedback y TX_CON integrados.** Publicador y única TX pendiente ya
   tienen pruebas C (flags, Response, SEQ, duplicados, timeout). Falta medir UART
   y probar el circuito real PC/MCU con el contrato B1, sin reintentos transparentes.
3. **ADR común PC/MCU para READY/ERROR (B1).** Acordar versiones, opcodes,
   correlación/epoch, longitudes y errores locales con fixtures C/Python. Hasta
   entonces usar el puerto lógico probado, sin emitir TYPE 04/05 inventados.
4. **Validar FreeRTOS en placa.** Kernel V11.1.0 ya incorporado con licencia,
   cuatro tareas, tres colas y créditos estáticos. Medir stacks, máximos de colas,
   pérdida/reintento de eventos y jitter bajo carga. No confundir enlace con ejecución.
5. **Revisar target integrado para banco.** Build y CI ARM ya existen; `.ioc`
   original queda para PWM y V1 usa backend CMSIS (ADR 0005). Revisar configuración
   central, mapa y HSE real. Nunca cargar el ELF sintético de comprobación de memoria.
6. **HIL de drivers.** DMA circular, captura dual y compares ya están escritos y
   compilados; falta verificar registros, wraps, captura simultánea y recuperación
   con instrumentos. El test de 256 bytes backward prueba el decoder, no PB10 real.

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
