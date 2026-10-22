# Archivo histórico y procedencia

`SmartHome Bridge/`, en la raíz local, conserva íntegros los materiales recibidos y está ignorado por Git. No se copia su árbol de 2,14 GB al historial.

- `import-manifest.json`: origen relativo a esa carpeta, destino, tamaño y hash antes de adaptar portabilidad.
- `inventario-materiales.json`: 5902 archivos originales y sus hashes; inventario inicial.
- `inventario-paquetes.json`: miembros seleccionados de ZIP, incluidos BOM_READY, firmware y expediente.
- `expediente-control/`: documentos de control y manifiesto de las 58 fuentes históricas verificadas.
- `kicad-20260906/`: BOM_READY íntegro como revisión anterior.
- `manufacturing-20260907/`: paquetes y CPL históricos, no una liberación nueva.
- `protocols/`: guía anterior al cierre de contrato serial, aún pendiente.

El firmware ZIP original y el expediente completo se recuperan desde los materiales originales usando el inventario; no se duplican sus bytes masivos aquí. Si se comparte el repositorio en otra máquina, se deberá acordar almacenamiento compartido del archivo histórico y permisos de redistribución. No afirmar que las rutas locales constituyen un backup remoto.

No se eligió licencia global ni se revisó completamente la redistribución de todos los documentos de terceros. Preservar avisos de copyright existentes. No subir a un remoto sin revisar ese alcance.

## Segunda incorporación

import-20261022 conserva cuatro originales nuevos, manifiesto de 1919 miembros permitidos, catálogo de paquetes y receta de modelos. Embebidos excluido. Bitácora documenta KVT y desarrollo PC, sin fuentes Python. Ver informe de incorporación.
