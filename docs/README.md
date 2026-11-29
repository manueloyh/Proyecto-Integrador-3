# Documentación de SmartHome Bridge

## Operación y diseño

- [Puesta en marcha con KNX Virtual](firmware/knx-virtual-serial.md)
- [Referencia del firmware y tabla KNX–DALI](firmware/referencia-firmware.md)
- [Esquemáticos, alimentación y entradas](hardware/lectura-esquematicos.md)
- [Decisiones de arquitectura](decisions/) y [contrato de diseño V1](architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md)
- [Protocolos de transporte](protocols/README.md)

## Desarrollo y validación

- [Bitácora en PDF](../output/pdf/SmartHome-Bridge-Bitacora.pdf). Comparación entre anteproyecto, Gantt y desarrollo, seguida por la reproducción íntegra de los registros.
- Fuentes del PDF: [bitácora principal](../Software/python/KNXBridge/BITACORA.md), [registro KNX/Python recuperado](../resources/archive/import-20261022/bitacora-knx-python.md) y [planificación recuperada](../resources/archive/expediente-control/SHBRIDGE_Recopilacion_Maestra.md#143-planificación-almacenada).
- [Informes de sesión](reports/) y [resultados originales de pruebas](../tests/results/README.md). Las fechas identifican la configuración de cada ensayo.
- [Informe académico](../informe/README.md), [export de ETS6](../informe/evidencias/ets/KV%20v2.5%20-%20demo.knxproj) y [evidencia del cierre integrado](../tests/results/knx-dimming-mantenido-20261126.json).

La [fuente LaTeX de la bitácora](../informe/bitacora.tex) se compila con LuaLaTeX y lee los dos Markdown directamente. El PDF adjunta los originales. La revisión histórica de origen identifica la ubicación anterior de los archivos cuando una entrada contiene rutas de esa etapa.
