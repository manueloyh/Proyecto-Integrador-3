# ADR 0003: integración de KNXBridge y alcance de KVT v1

Fecha: 2026-10-22. Estado: aplicado al software Python incorporado; integración física y firmware pendientes.

## Contexto

El repositorio organizaba hardware y firmware y dejaba el contrato host abierto en el ADR 0002. En paralelo se desarrolló una interfaz Python con XKNX 3.20.0, ensayos históricos con KNX Virtual y una suite automatizada. Al incorporar `Software/python/KNXBridge/`, sus 22 archivos de código/pruebas/documentación coincidían byte por byte con la copia de desarrollo.

La instrucción del usuario conserva Python como transceiver y transporte; GA/DPT/mapping/DALI corresponden a STM32. KVT v1 y el payload TP lógico completo son decisiones explícitas de esa línea de desarrollo, no inferencias de documentos históricos.

## Decisión

- Incorporar `Software/python/KNXBridge/` en su ubicación actual, conservando módulos, pruebas, simuladores y bitácora. `software/pc_bridge/` enlaza a la implementación, sin duplicar fuentes.
- Preservar KVT v1: `A5 5A`, versión `01`, TYPE, SEQ, LENGTH uint16 LE, payload y CRC-16/CCITT-FALSE LE sobre versión hasta payload. RX_IND/TX_REQ transportan TP lógico completo con check byte.
- Mantener XKNX 3.20.0, Python 3.13 y la suite reproducible. Excluir entorno virtual, cachés y artefactos regenerables.
- Conservar una TX activa, asociación estructural de L_Data.con, estados 00/01/02, recuperación tras resultados inciertos y eventos locales para errores cuyo formato KVT no se definió.
- Mantener parser y enlace de memoria con límites configurables. Sus valores no son requisitos de UART ni presupuestos de memoria STM32.

## Relación con ADR 0002

Este ADR supera la condición de «sin implementación/contrato abierto» para la interfaz Python incorporada. El texto original del ADR 0002 se conserva como historia, incluidas opciones estudiadas; no se adopta un emulador NCN5121 ni se sustituye KVT por COBS/SLIP sin otra decisión explícita.

Siguen abiertos el contrato de errores locales hacia firmware, dimensionamiento embebido, UART física, retorno MCU→PC y pruebas integradas. No se autoriza cableado, cambios de pines ni reemplazo del firmware existente. J7 solo RX y PA2 sin retorno funcional siguen siendo restricciones documentadas.

## Evidencia y límites

Ver `Software/python/KNXBridge/BITACORA.md`, entradas 001–009. Las 154 pruebas de software incluyen dobles KNX/IP; no acreditan hardware, DALI ni UART. Los ensayos históricos no equivalen a ensayar nuevamente el adaptador integrado. La correlación no elimina la ambigüedad de confirmaciones tardías idénticas.

No se modifica firmware, hardware, fabricación ni licencia. Esta incorporación local no publica ni fusiona cambios remotos.
