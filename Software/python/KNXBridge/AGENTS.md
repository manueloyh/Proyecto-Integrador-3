# Instrucciones de la interfaz Python

Aplican las instrucciones de `../../../AGENTS.md`. Antes de modificar esta carpeta, leer completamente `SmartHomeBridge_AGENTS.md`, `SmartHomeBridge_Contexto_Completo.md` y el estado más reciente de `BITACORA.md`.

Mantener KVT v1 y TP lógico completo; GA/DPT/mapping/DALI pertenecen a STM32. Ejecutar las pruebas desde esta carpeta con `python -B -m unittest discover -s tests -q` usando Python 3.13 y las dependencias fijadas. Los scripts experimentales se conservan; varios instalan parches globales y no se deben importar junto al adaptador productivo.

Registrar cambios y evidencia en la bitácora. La integración inicial en este repositorio se documenta en el ADR 0003 y la entrada 009; no equivale a validar UART, firmware o DALI.
