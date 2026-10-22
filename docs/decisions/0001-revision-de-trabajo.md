# ADR 0001: revisión de trabajo recuperada

Estado: adoptada para organización y desarrollo local; no liberada para fabricación. Fecha: 22/10/2026.

Se copia **el conjunto completo** de `SmartHome Bridge/SHBRIDGE1.0 - copia-20260907T104340Z-1-001/SHBRIDGE1.0 - copia/`: proyecto, raíz, cuatro hojas y PCB. El PCB coincide con la fuente 028 del expediente (SHA-256 original `2657b61889ad74e103380c598dde152607f8ed61c9c9eac79d8389ac3cecce36`). La selección se apoya en disponer de todas las hojas y en verificar su conectividad contra el PCB, no en tomar su fecha como aprobación.

BOM_READY (06/09) permanece íntegro en `resources/archive/kicad-20260906/`. Sus fuentes no se han intercambiado con las de trabajo. Los archivos de posiciones y Gerbers históricos quedan en archivo, sin declararlos liberación de esta copia.

Cambios locales permitidos en esta importación: bibliotecas/tablas relativas al proyecto y sustitución de rutas absolutas de modelos 3D por `${KIPRJMOD}/libs/models/...`. Los modelos no recuperados se documentan; no se inventan. No se cambian redes, valores, geometría ni placement. Las cuatro hojas, raíz y proyecto se copian sin cambios. La conectividad se comprueba con una netlist recién exportada, porque la netlist histórica de auditoría conserva R14=3,92 y está desactualizada respecto de R14=3,9 en las fuentes seleccionadas.

Los footprints personalizados se recuperan del PCB cuando no existe archivo de biblioteca portable. Se consideran recursos recuperados a verificar, sin atribuirles aprobación del fabricante. Las advertencias de biblioteca/courtyard permanecen visibles.

La fabricación, MPN instalados de Q2/Q3/Q4, D3 y montaje de borneras/sockets siguen pendientes de comprobación. El manifiesto `resources/archive/import-manifest.json` conserva origen y hash de cada archivo importado; las diferencias deliberadas de portabilidad se documentan aquí.

Actualización documental: WRL antes no extraídos localizados en ZIP de bibliotecas y restaurados mediante receta con hashes. Sin cambiar selección ni PCB; manifiesto import-20261022.
