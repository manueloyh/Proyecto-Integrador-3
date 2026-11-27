# Evidencias y espacios por completar

## Prioridad para cerrar la demostración

Las rutas se indican desde la raíz del repositorio. Los archivos LaTeX
de la tabla se crean cuando haya material. Al compilar, el informe
incluye cada archivo en su sección y desaparece el aviso correspondiente.
Para logs extensos, conservar el original en `tests/results/` y colocar
en el informe un extracto breve con la ruta del original. Un bloque
`verbatim` permite pegar las líneas del log como texto literal.

| Estado | Espacio en el informe | Archivo y contenido para completar |
| --- | --- | --- |
| [ ] | §9.6 Orden KNX hacia DALI | `informe/evidencias/knx-a-dali.tex` · Captura o extracto de la orden de ETS con dirección de grupo y valor, dirección del driver y actuación observada. |
| [ ] | §9.6 Estado DALI hacia KNX | `informe/evidencias/dali-a-knx.tex` · Consulta al driver, respuesta y valor publicado en el objeto KNX correspondiente. Identificar en el log qué líneas pertenecen a la misma operación. |
| [ ] | §9.5 Medición y pulsos DALI | `informe/evidencias/mediciones-dali.tex` · Adjuntar lo que se conservó de la lectura media de 18 V entre DALI_A y DALI_B y de los pulsos Manchester. Indicar instrumento, escala o carga cuando consten. La observación térmica queda cualitativa. |
| [ ] | Fig. 8.1 Vista general | `informe/figuras/montaje-vista-general.jpg` · Foto del banco con el puente ESP8266, la placa, los drivers y los mandos. |
| [ ] | Fig. 8.2 Detalle del LED | `informe/figuras/montaje-detalle-led.jpg` · Foto de un LED, su fijación y su placa de disipación. |

- [ ] **Configuración de la demostración (§4, §5.7 y capítulos 6–8).** Registrar fecha, configuración de ETS, forma de conexión PC–ESP8266, pines y velocidad del tramo serie, y versión o commit del firmware de ambos microcontroladores. Actualizar el texto con esos datos y enlazar la configuración en el apéndice A.

La entrada directa con una señal externa quedó sin ensayar. La conclusión
describe ese alcance y la validación conserva el resultado funcional.

## Redacción y referencias pendientes

- [ ] **Arquitectura (cap. 4).** Vincular las decisiones a los ADR y ubicar el firmware de la demostración respecto de los perfiles de banco y la rama V1.
- [ ] **Firmware (cap. 6).** Completar perfiles, temporización, operaciones DALI, entradas locales, diagnóstico y configuración de la demostración.
- [ ] **Software de PC (cap. 7).** Completar topología y versiones, conversión de telegramas, enlace y modo de ejecución.
- [ ] **Montaje (cap. 8).** Completar instrumentación, condiciones de prueba y referencias a carga y arranque.
- [x] **Discusión (cap. 10).** Redactada con el alcance de la demostración, la precisión de regulación y la observación térmica.
- [x] **Gestión y costos (cap. 11).** Redactado con el anteproyecto, el costo del lote de JLCPCB y las compras de materiales del montaje.
- [ ] **Apéndice A.** Enlazar la BOM final, planos, pinout, configuración ETS, revisiones de firmware, evidencias y guías de reproducción.
- [ ] **Metadatos de entrega.** Revisar integrantes, tutoría y fecha.

Para encontrar los avisos vigentes, ejecutar desde la raíz del repositorio:

```powershell
rg -n -F -e '\pendiente{' -e 'Foto pendiente' informe -g '*.tex' -g '!**/build/**'
```

Al completar un ítem, marcarlo acá y recompilar para revisar la página
donde se incluyó.
