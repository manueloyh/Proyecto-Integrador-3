# Evidencias y espacios por completar

## Prioridad para cerrar la demostración

Las rutas se indican desde la raíz del repositorio. El borrador 1 ya
incluye extractos de los registros disponibles, una matriz de requisitos
y un anexo de reproducción. Los ítems pendientes siguientes corresponden
a material que falta, no a secciones vacías del documento.
Para logs extensos, conservar el original en `tests/results/` y colocar
en el informe un extracto breve con la ruta del original. Un bloque
`verbatim` permite pegar las líneas del log como texto literal.

| Estado | Espacio en el informe | Archivo y contenido para completar |
| --- | --- | --- |
| [x] | Orden KNX hacia DALI | `informe/evidencias/knx-a-dali.tex` · Valores y dos tramas KVT reales del reporte158; aceptación visual identificada como evidencia distinta. |
| [ ] | Estado DALI hacia KNX | `informe/evidencias/dali-a-knx.tex` incluye los contadores y niveles observados disponibles. Falta una secuencia correlacionada de consulta DALI, respuesta y publicación KNX por operación. |
| [ ] | §9.5 Medición y pulsos DALI | `informe/evidencias/mediciones-dali.tex` · Adjuntar lo que se conservó de la lectura media de 18 V entre DALI_A y DALI_B y de los pulsos Manchester. Indicar instrumento, escala o carga cuando consten. La observación térmica queda cualitativa. |
| [ ] | Montaje general | `informe/figuras/montaje-vista-general.jpg` · Foto del banco con el puente ESP32-WROOM, la placa, los drivers y los mandos. Se incorpora automáticamente cuando exista. |
| [ ] | Detalle del LED | `informe/figuras/montaje-detalle-led.jpg` · Foto de un LED, su fijación y su placa de disipación. Se incorpora automáticamente cuando exista. |

- [ ] **Trazabilidad de la demostración (§4, §5.7 y capítulos 6–8).** El equipo confirmó ESP32-WROOM el 27/11. Arquitectura, pines, velocidades, mapping y sesión están incorporados sobre main `fedcac0`; la bitácora 156–158 conserva cargas, hashes y aceptación del 26/11. Completar versión exacta de ETS/KNX Virtual de la entrega y enlazar proyecto ETS, firmware y extractos de traza en el apéndice A.

La aceptación funcional de ON/OFF y regulación mantenida/STOP de ambas
luces ya consta en el ensayo 158; los espacios anteriores piden incorporar
extractos trazables al informe. La campaña física de recuperación ante
resets, desconexiones, lease y fallos DALI continúa pendiente. READY/ERROR
ya está implementado: no debe figurar como contrato sin definir.

La entrada directa con una señal externa quedó sin ensayar. La conclusión
describe ese alcance y la validación conserva el resultado funcional.

## Redacción y referencias pendientes

- [x] **Arquitectura (cap. 4).** Actualizada sobre `fedcac0`: responsabilidades, diagrama, mapping y ADR; revisar con el equipo antes de entregar.
- [x] **Firmware (cap. 6).** Desarrollados perfiles, tareas, temporización, operaciones DALI, prioridad local, sesión, diagnóstico y límites de validación.
- [x] **Software de PC (cap. 7).** Desarrollados topología, dependencias fijadas, conversión de telegramas, sesión y uso. Las versiones exactas de las aplicaciones de la entrega siguen en el ítem de trazabilidad.
- [x] **Montaje (cap. 8).** Redactados conexiones, entorno, programación, procedimiento y alcance instrumental. Las fotos y condiciones cuantitativas siguen pendientes según la tabla anterior.
- [x] **Discusión (cap. 10).** Redactada con el alcance de la demostración, la precisión de regulación y la observación térmica.
- [x] **Gestión y costos (cap. 11).** Redactado con el anteproyecto, el costo del lote de JLCPCB y las compras de materiales del montaje.
- [x] **Apéndice A.** Incluye fuentes, BOM histórica identificada, índice E01–E08, hash del ELF cargado y guías. La revisión de BOM contra montaje, el export ETS y el cierre de evidencias se listan al final del anexo.
- [ ] **Metadatos de entrega.** Revisar integrantes, tutoría y fecha.

Para encontrar los avisos vigentes, ejecutar desde la raíz del repositorio:

```powershell
rg -n -F -e '\pendiente{' -e 'Foto pendiente' informe -g '*.tex' -g '!**/build/**'
```

Al completar un ítem, marcarlo acá y recompilar para revisar la página
donde se incluyó. Las observaciones de cierre también figuran en el
anexo A; no se sustituyen por imágenes o medidas ilustrativas.
