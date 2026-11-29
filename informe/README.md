# Informe de SmartHome Bridge

Proyecto LaTeX del informe de Proyecto Integrador 3. El documento principal
es `main.tex`; el formato A4, los márgenes y el estilo bibliográfico IEEE son
una base de trabajo, pendiente de contrastar con la pauta institucional.

**Borrador 1 — 27/11/2026.** Incluye resumen, objetivos y criterios,
fundamentos, arquitectura, diseño electrónico, firmware, software PC,
montaje, validación, discusión, costos, conclusiones y anexos. La matriz
de requisitos y el índice E01–E08 distinguen aceptación funcional, comprobación
de software y ensayos pendientes. El PDF se genera en `build/main.pdf`;
la copia para revisión se denomina
`build/SmartHome_Bridge_Informe_Tecnico_Borrador_1.pdf`.

## Abrir y compilar en esta PC

1. Abrir `informe.code-workspace` con VS Code. Mantiene la configuración del
   informe separada de las tareas de firmware del repositorio.
2. Abrir `main.tex` o un capítulo. **Ctrl+Alt+B** compila con LaTeX Workshop;
   **Ctrl+Alt+V** abre el PDF en una pestaña del editor. Al guardar un `.tex`
   se vuelve a compilar. **Ctrl+Shift+B** ejecuta la tarea equivalente.
3. El PDF queda en `build/main.pdf`; los logs y SyncTeX también quedan en
   `build/`. Los productos generados se excluyen de Git.

Compilación por terminal PowerShell, desde esta carpeta:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\compilar.ps1
```

Se necesita [Tectonic](https://tectonic-typesetting.github.io/), disponible
en esta PC, y la extensión `james-yu.latex-workshop`, ya instalada. La primera
compilación puede descargar paquetes y necesita Internet; las siguientes
usan su caché. No se requiere instalar una distribución TeX adicional.

Si otra terminal o VS Code no encuentra Tectonic, agregarlo al PATH o definir
`TECTONIC_BIN` con la ruta al ejecutable **antes de abrir VS Code**. El script
también acepta `-TectonicPath <ruta>`. No guardar rutas personales en el Git.
En Linux/macOS se puede crear `build/` y ejecutar directamente:

```sh
tectonic --synctex --keep-logs --keep-intermediates --outdir build main.tex
```

## Organización

| Ruta | Contenido |
| --- | --- |
| `configuracion/datos.tex` | Título, integrantes, tutores, fecha y revisión documental. |
| `configuracion/preambulo.tex` | Paquetes, tipografía y formato compartido. |
| `preliminares/portada.tex` | Portada del informe. |
| `capitulos/` | Un archivo por capítulo, numerado en orden de lectura. |
| `figuras/` | Diagramas editables y figuras utilizadas. |
| [EVIDENCIAS-PENDIENTES.md](EVIDENCIAS-PENDIENTES.md) | Espacios del informe, archivos esperados y tareas de cierre. |
| `bibliografia/referencias.bib` | Bibliografía compartida. |
| `anexos/` | Documentación de apoyo y reproducción. |

Los nombres de integrantes y tutores se recuperaron del anteproyecto; revisar
los metadatos antes de entregar. La revisión documental actual contrasta
la arquitectura y el firmware con main `fedcac0` (27/11/2026). Las
referencias de carga y ensayo corresponden a los registros del 26/11,
no a una nueva comprobación de hardware durante esta revisión.

Los capítulos 4, 6 y 7 describen el montaje con **ESP32-WROOM** confirmado
por el equipo: Gateway_Debug, cuatro tareas FreeRTOS, enlace PA3,
READY/ERROR/KVT y regulación mantenida de ambas luces. La recuperación
física ante fallas y las mediciones cuantitativas siguen pendientes.

## Dónde empezar a escribir

El primer borrador desarrollado es
`capitulos/05_diseno_electronico.tex`: dominios, fuente del bus, limitación,
TX/RX, entradas, conectores y testpoints. Se basa en
`../docs/hardware/lectura-esquematicos.md` y en la revisión SHBRIDGE1.0
seleccionada por el ADR 0001. Incluye un diagrama vectorial y cálculos
nominales explícitamente separados de las mediciones pendientes.

La [bitácora de desarrollo en PDF](../output/pdf/SmartHome-Bridge-Bitacora.pdf)
se edita en [bitacora.tex](bitacora.tex), un documento LaTeX independiente
del informe. Reproduce los dos registros Markdown íntegros y conserva
sus originales como adjuntos. Usa LuaLaTeX con Segoe UI, Segoe UI Symbol y
Consolas. Desde esta carpeta, ejecutar:

~~~powershell
New-Item -ItemType Directory -Force build
latexmk -lualatex -outdir=build -jobname=SmartHome-Bridge-Bitacora bitacora.tex
~~~

El PDF regenerado queda en build/. El PDF enlazado en el repositorio
corresponde al anexo de presentación.

El [registro de evidencias pendientes](EVIDENCIAS-PENDIENTES.md) indica
dónde incorporar logs, fotos y datos de configuración. Orden sugerido
para continuar:

1. Revisar los objetivos y criterios de aceptación de los capítulos 1 y 3
   al incorporar los ensayos de integración.
2. Revisar el capítulo 5 contra los componentes instalados; agregar fichas
   primarias, tolerancias, PCB y justificaciones de dimensionamiento.
3. Revisar los capítulos de arquitectura, firmware y software ya
   desarrollados contra la configuración final de entrega. READY/ERROR
   está implementado bajo ADR 0007; el modo mantenido sigue ADR 0008.
4. Completar las evidencias que faltan: el capítulo 9 ya incluye los
   valores de órdenes capturados y el alcance de los contadores de retorno.
5. Cerrar los puntos del anexo A: fotos, export ETS, correlación por
   operación, caracterización y campaña física pendiente.

## Cómo editar y ampliar

- Escribir en el archivo del capítulo correspondiente. Los comentarios
  `% !TeX root = ../main.tex` permiten compilar desde archivos incluidos.
- Para agregar un capítulo, crear su `.tex` y agregar `\input{...}` en
  `main.tex`. Para apartados del mismo capítulo usar `\section` y `\subsection`.
- Dar una etiqueta con `\label{...}` a figuras/tablas y referenciarlas con
  `\ref{...}`. Guardar la figura en `figuras/` y citar su procedencia.
- Agregar referencias en el `.bib` y usar `\cite{clave}`; Tectonic ejecuta
  las pasadas y BibTeX necesarias. Las referencias actuales son internas:
  completar fuentes primarias y normas al redactar los fundamentos.
- Usar `\pendiente{...}` para faltantes explícitos. Antes de entregar,
  buscar todos esos marcadores y resolverlos; no basta con ocultarlos.
- Mantener circuito y cálculos en el capítulo 5, montaje en el 8, mediciones
  en el 9 e interpretación en el 10. No duplicar la misma evidencia.
- Cada ensayo debe indicar fecha, revisión, configuración, método, criterio
  y archivo de resultados. Una prueba de software no acredita una medición
  eléctrica ni la integración física completa.

Los esquemas y logs originales siguen en sus carpetas del repositorio.
El informe referencia esas fuentes; no mantiene copias editables paralelas.
