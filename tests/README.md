# Pruebas y evidencias

| Carpeta | Contenido |
| --- | --- |
| [unit/](unit/) | Regresiones Python de framing KVT, transporte ESP32 y herramientas de banco. |
| [firmware/](firmware/) y [firmware-p3/](firmware-p3/) | Pruebas C del gateway y P3 con dobles de hardware. |
| [fixtures/](fixtures/) | Vectores y capturas de entrada para ensayos reproducibles. |
| [procedures/](procedures/) | Procedimientos de banco, incluidos los ensayos que requieren hardware. |
| [results/](results/README.md) | Registros fechados, resultados de banco y límites de cada ensayo. |
| [integration/](integration/) y [hil/](hil/) | Alcance de los ensayos que necesitan integración o hardware en el bucle. |

Las pruebas propias de KNXBridge se ejecutan desde
[Software/python/KNXBridge](../Software/python/KNXBridge/README.md).
El [informe](../informe/capitulos/09_validacion.tex) distingue las
regresiones en PC de la validación en placa. Los registros del cierre
integrado están en [el ensayo 158](results/knx-dimming-mantenido-20261126.json).
