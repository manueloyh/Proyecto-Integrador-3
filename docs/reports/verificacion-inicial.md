# Verificación inicial - 22/10/2026

Repositorio local organizado sobre el conjunto completo seleccionado en ADR 0001. No se aplicaron cambios eléctricos ni de comportamiento del firmware.

| Comprobación | Resultado |
|---|---|
| Netlist nueva frente al PCB | 55 componentes, valores coincidentes, 135 pads conectados coincidentes |
| Jerarquía | Raíz y cuatro hojas activas; sin 04_DALI_PSU mezclado |
| Preservación importación | 90 fuentes de firmware/esquema/proyecto coinciden con originales tras normalizar LF |
| KiCad ERC 10.0.6 | 0 errores, 2 advertencias |
| KiCad DRC 10.0.6 | 0 errores, 3 advertencias; 0 conexiones pendientes |
| Paridad esquema/PCB | 12 advertencias por TP1–TP8 y H1–H4 exclusivos de PCB |
| PDF | Exportado y revisado visualmente: raíz y cuatro hojas; disposición original conservada |
| Build ARM GCC 13.3.1 | Completado desde fuentes con script portable; sin warnings en el build final |
| Uso de memoria del build | text=8044 B, data=12 B, bss=1644 B; no es presupuesto de FreeRTOS |
| Ensayo físico / programación | No ejecutados |

Flash cargable aproximada de este build: text+data=8056 B; RAM reservada por data+bss=1656 B, incluyendo reservas del linker. No acredita uso máximo de stack ni jitter ni ejecución en el MCU. SHA-256 y fuentes en `tests/results/build-inicial.json`.

ERC advierte que KICADSTM32 no figura habilitada en la configuración efectiva del CLI y que la copia del símbolo Bluepill no coincide con la biblioteca recuperada. Se preserva el símbolo embebido utilizado en el esquema; no se actualizó desde biblioteca. DRC añade courtyard ausente en U3/U4 y la advertencia de disponibilidad/habilitación de KICADSTM32. Las tablas locales y footprints recuperados están incluidos, pero antes de actualizar desde biblioteca se debe resolver/revisar esa concordancia en el entorno KiCad del equipo. No se ocultaron avisos ni se redujo su severidad.

El DRC rellenó zonas sólo en memoria y no guardó el PCB. Las modificaciones textuales al PCB de trabajo se limitan a URI relativas de modelos 3D; no se cambiaron pads/redes/pistas/zonas/placement. El CLI informó sustitución de la fuente tipográfica Century Schoolbook por Noto Sans; no cambia la conectividad y debe considerarse en consultas visuales de PCB.

La prueba fuente conserva la discrepancia 1200 Hz comentados frente a 133,33 Hz nominales por configuración. No se infiere que el ELF histórico ni la placa real tengan esa frecuencia. No se programó el nuevo binario.

## Reproducir

- `python tools/verify_hardware.py` comprueba conectividad, valores, pines y vigencia de exportaciones.
- `python tools/verify_hardware.py --check-import` añade comprobación de preservación inicial.
- `python tools/build_firmware.py` con ARM_GCC_BIN o toolchain en PATH.
- `python tools/export_hardware.py` con KICAD_CLI o KiCad en PATH para actualizar exportaciones después de cambios; revisar reportes, no asumir aprobación.

Los comandos usan librería estándar de Python, y las tareas compartidas no contienen rutas personales. CI ejecuta la verificación de archivos en Linux; no se ejecutó un runner remoto en esta etapa.
