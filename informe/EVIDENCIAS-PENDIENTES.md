# Evidencias y espacios por completar

## Para Manuel · cierre del informe del 30/11/2026

- **Primero, reemplazar las vistas provisionales de §8.1.** La foto del
  frente debe mostrar las dos luminarias y los mandos. En la foto del
  dorso deben verse los drivers, la placa y el **ESP32-WROOM**, con su
  cable USB a la PC y el enlace a J7 identificables. Si una sola toma no
  permite seguir J7, agregar una foto de detalle.
- Los lugares reservados usan
  [montaje-frente.jpg](figuras/montaje-frente.jpg) y
  [montaje-dorso.jpg](figuras/montaje-dorso.jpg). Al sustituirlos,
  actualizar la leyenda de la figura del [capítulo 8](capitulos/08_puesta_en_marcha.tex),
  quitar la indicación de «provisionales» y recompilar.
- **El proyecto ETS ya está adjunto y verificado.** Falta confirmar
  la versión de KNX Virtual. Si se conserva evidencia de banco,
  priorizar la traza correlacionada y la captura instrumental que
  se indican abajo. Registrar los resultados con el alcance observado.

## Estado de las evidencias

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
| [ ] | §9.5 Medición y pulsos DALI | La figura de TP7 del 12/11 ya está incorporada como evidencia cualitativa. Falta una captura diferencial del bus con condiciones de medida, o el registro original de los 18 V si se conserva. La observación térmica queda cualitativa. |
| [ ] | Configuración física final (§8.1) | Confirmar alimentación de la STM32 y posición de JP7, corriente DIP por cada driver, referencia de los módulos LED y componentes montados que difieran de la BOM. |
| [ ] | Fotos definitivas del montaje (§8.1) | [Frente provisional](figuras/montaje-frente.jpg) · [Dorso provisional](figuras/montaje-dorso.jpg). Falta que se vea la ESP32 y su conexión en el dorso. |
| [x] | Export ETS6 (anexo A) | [KV v2.5 - demo.knxproj](evidencias/ets/KV%20v2.5%20-%20demo.knxproj). Verificados los seis grupos, sus tipos y sus asociaciones a D4. |
| [ ] | Detalle del LED | Pendiente si se conserva una toma del LED fijado a su disipador. |

- [ ] **Versión de KNX Virtual.** El export acredita ETS6, build 8718. El nombre del proyecto es KV v2.5 - demo. Falta identificar la versión del ejecutable KNX Virtual usado en el banco.

La aceptación funcional de ON/OFF y regulación mantenida/STOP de ambas
luces ya consta en el ensayo 158; los espacios anteriores piden incorporar
extractos trazables al informe. La campaña física de recuperación ante
resets, desconexiones, lease y fallos DALI continúa pendiente. READY/ERROR
ya está implementado: no debe figurar como contrato sin definir.

## Qué registrar en las próximas capturas

1. **Detalle opcional del montaje.** Buscar una toma de J6/J7 o del LED
   fijado al disipador si se quiere documentar el cableado o el montaje térmico.

2. **Trazabilidad de una operación.** Guardar un registro breve con orden
   generada desde KNX Virtual, datos del driver consultado y feedback,
   usando marcas de tiempo, canal y valores que permitan correlacionarlos.
   Una captura de ETS6 ayuda a respaldar el mapping y la versión del
   proyecto. Si la misma interfaz está ocupada por el puente, usar la
   traza de Python para el ensayo integrado y reservar ETS6 para su
   propia captura de configuración.
3. **Captura instrumental, si se dispone de ella.** Priorizar una forma de
   onda con escala y punto de medida identificados. Adjuntar el registro
   original de los 18 V si se conserva. Distinguir una captura en TP7 de
   una medición diferencial del bus DALI.

## Redacción y referencias pendientes

- [x] **Arquitectura (cap. 4).** Actualizada sobre `fedcac0`: responsabilidades, diagrama, mapping y ADR; revisar con el equipo antes de entregar.
- [x] **Firmware (cap. 6).** Desarrollados perfiles, tareas, temporización, operaciones DALI, prioridad local, sesión, diagnóstico y límites de validación.
- [x] **Software de PC (cap. 7).** Desarrollados topología, dependencias fijadas, conversión de telegramas, sesión y uso. El export identifica la versión de ETS6; queda por verificar el ejecutable de KNX Virtual.
- [x] **Montaje (cap. 8).** Redactados conexiones, entorno, programación, procedimiento y alcance instrumental. Incluye vistas frontal y posterior provisionales. Faltan la foto del dorso con la ESP32 y las condiciones cuantitativas.
- [x] **Discusión (cap. 10).** Redactada con el alcance de la demostración, la precisión de regulación y la observación térmica.
- [x] **Gestión y costos (cap. 11).** Redactado con el anteproyecto, el costo del lote de JLCPCB y las compras de materiales del montaje.
- [x] **Apéndice A.** Incluye fuentes, BOM histórica identificada, índice E01–E08, hash del ELF cargado y guías. Incluye el export ETS. La revisión de BOM contra montaje y el cierre de evidencias se listan al final del anexo.
- [ ] **Metadatos de entrega.** Revisar integrantes, tutoría y fecha.

Para encontrar los avisos vigentes, ejecutar desde la raíz del repositorio:

```powershell
rg -n -F -e '\pendiente{' -e 'Foto pendiente' informe -g '*.tex' -g '!**/build/**'
```

Al completar un ítem, marcarlo acá y recompilar para revisar la página
donde se incluyó. Las observaciones de cierre también figuran en el
anexo A; no se sustituyen por imágenes o medidas ilustrativas.
