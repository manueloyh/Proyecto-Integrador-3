# Figuras del informe

Guardar aquí únicamente las figuras utilizadas, con nombres descriptivos.
Los diagramas vectoriales generados en LaTeX pueden mantenerse como `.tex`.
Para esquemas y PCB, preferir PDF vectorial exportado desde KiCad; para fotos,
mantener resolución suficiente y registrar placa, fecha y condiciones.

Cada figura debe tener leyenda, referencia en el texto y procedencia. No usar
capturas de una versión histórica para ilustrar una revisión distinta.

El capítulo de montaje usa dos vistas aportadas por el equipo,
tomadas el 24/11/2026 en el laboratorio:
[montaje-frente.jpg](montaje-frente.jpg) y
[montaje-dorso.jpg](montaje-dorso.jpg). La tabla de conexiones del
capítulo 8 describe el montaje integrado. Si se incorporan fotos de ese
montaje en otra revisión, identificar A, B y los mandos en el frente,
y la ESP32-WROOM con USB y J7 en el dorso.

## Exportaciones KiCad incorporadas

`kicad/` contiene cuatro esquemáticos en PDF vectorial, las caras superior
e inferior del PCB en PDF y un render 3D desde arriba en PNG.
Están referenciados desde el capítulo 5 y el apéndice de esquemáticos.

Origen: `hardware/kicad/SHBRIDGE1.0`, revisión seleccionada en el ADR 0001.
Exportación actualizada el 23/11/2026 desde `main` en `fb7e4ea`, con KiCad
10.0.6. `kicad/procedencia.json` registra hashes de los archivos fuente,
hojas, recortes y capas. No se modificaron los esquemas ni el PCB.

Para regenerar desde la raíz del repositorio, con Python, `pypdf` y Pillow:

```powershell
python tools/export_report_figures.py --kicad-cli "ruta/a/kicad-cli.exe"
```

Se requiere `pdftoppm` en PATH o mediante `--pdftoppm`. Agregar `--render-3d`
para regenerar también el PNG, que tarda más. Los originales temporales
y las vistas de revisión quedan en `informe/build/kicad-export/`.

El render usa una proyección ortográfica superior con fondo transparente,
recortada alrededor del PCB. Se muestra una sola variante de U1, con zócalos y
pines SWD verticales (`YAAJ_BluePill_PinSockets_V_SWD_cp.wrl`). El script
selecciona ese modelo en una copia temporal de la placa. Si falta el
archivo, consultar `tools/restore_bluepill_models.py` para recuperarlo.

Los esquemáticos se recortan mediante una caja que engloba todos los
elementos visibles; no se redibujan ni se eliminan componentes. El PCB se
centra automáticamente en la página. Se combinan dos exportaciones vectoriales:
cobre en gris claro y serigrafía en negro para mantener las referencias legibles
sobre las zonas y evitar amarillo sobre blanco. Solo se ajusta el color del
PDF; no se cambian geometrías, textos ni coordenadas. La cara inferior se
refleja para mostrarla mirando desde abajo. Las zonas se rellenan para la
exportación, sin guardar la placa. Son figuras de consulta, no Gerbers.

La fuente Century Schoolbook del PCB no está instalada en esta PC; KiCad
la sustituye por Noto Sans Regular. La vista 3D representa los modelos del
diseño, no el montaje físico ni la posición de los shunts utilizada en banco.
