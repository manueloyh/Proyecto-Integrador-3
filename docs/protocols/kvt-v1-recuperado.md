# KVT Host Protocol v1 recuperado

> Registro histórico de la incorporación documental `68ac692`. Las fuentes que aquí se declaran ausentes se incorporaron después en [KNXBridge](../../Software/python/KNXBridge/README.md). Consultar [ADR 0003](../decisions/0003-integracion-knxbridge-kvt.md) y [bitácora activa](../../Software/python/KNXBridge/BITACORA.md) para TX_CON, parser, límites y pruebas del software. Este documento y sus fixtures se conservan como evidencia documental; no se atribuyen pruebas físicas nuevas.

Estado: diseño documentado y vectores comprobados en PC; contrato de integración incompleto. Fuente: `resources/archive/import-20261022/bitacora-knx-python.md`, secciones 13–29 y 37–41. La fecha y el entorno de los ensayos descritos no se acreditan sólo con el documento.

## Frontera funcional recuperada

`KNX Virtual → KNXnet/IP → Python/XKNX → cEMI → representación KNX TP → KVT → futura UART → STM32`.

STM32 conserva interpretación KNX, DPT, mapeo y DALI. Python adapta representación y transporte. La analogía con NCN5121/TP-UART es funcional: la bitácora declara que no reproduce su protocolo propietario. Esta evidencia supera la etapa del expediente donde sólo se había pedido estudiar NCN5121; cEMI por UART deja de ser la opción predeterminada.

## Formato recuperado

| Campo | Bytes | Contenido |
|---|---:|---|
| SYNC | 2 | A5 5A |
| VERSION | 1 | 01 |
| TYPE | 1 | Servicio |
| SEQ | 1 | 00..FF, vuelta a 00 |
| LENGTH | 2 | Longitud del payload, little-endian |
| PAYLOAD | LENGTH | En RX_IND/TX_REQ: representación TP con check byte KNX |
| CRC16 | 2 | Little-endian |

Tamaño total: `9 + LENGTH` bytes. LENGTH representa hasta 65535, pero **no hay límite operacional aprobado**; no obliga a reservar buffers de 64 KiB en una C8.

Servicios reservados: `01 KNX_RX_IND`, `02 KNX_TX_REQ`, `03 KNX_TX_CON`, `04 ERROR`, `05 STATUS`. Sólo el camino RX y construcción/lectura de frames están descritos como probados. No se definen payloads de TX_CON/ERROR/STATUS. SEQ permite correlación; no define por sí mismo ACK, retransmisión ni deduplicación.

CRC-16/CCITT-FALSE: polinomio 0x1021, init 0xFFFF, RefIn=false, RefOut=false, XorOut=0. Cubre `VERSION | TYPE | SEQ | LENGTH | PAYLOAD`, sin SYNC ni CRC. El check KNX es una capa distinta dentro del payload.

## Vectores documentados y recalculados

| Caso | cEMI recibido | Representación TP |
|---|---|---|
| ON | 2900BCE010010001010081 | BC10010001E1008133 |
| OFF | 2900BCE010010001010080 | BC10010001E1008032 |

Para estos ejemplos estándar sin Additional Information se conserva ctrl1, origen/destino y APDU; routing/length combina `(ctrl2 & 0xF0) | (data_length & 0x0F)`. Check KNX: `0xFF XOR cada byte anterior al check`. No extrapolar a tramas extendidas ni metadatos adicionales.

| Caso | Frame KVT completo | CRC numérico |
|---|---|---|
| ON, SEQ=2A | A55A01012A0900BC10010001E1008133AE93 | 93AE |
| ON, SEQ=00 | A55A0101000900BC10010001E10081334CE0 | E04C |
| OFF, SEQ=01 | A55A0101010900BC10010001E100803229C0 | C029 |

Alterar `frame[12] ^= 0x01` en el primer vector cambia E1→E0 y produce CRC calculado E51A frente al recibido 93AE, como dice la bitácora. Los CRC, checks KNX y corrupción se recalcularon con Python estándar. Fixtures: `tests/fixtures/kvt-v1/documented-vectors.json`; comando: `python -m unittest discover -s tests/unit -p "test_*.py" -v`.

## Evidencia y límites

La bitácora reporta conexión KNX Virtual→XKNX, captura raw con monkey patch de `CEMIHandler.handle_raw_cemi`, conversión, encapsulado, round-trip en memoria y corrupción. Menciona Python 3.13.15 y xknx 3.20.0 en otra máquina. Son **versiones y resultados declarados**, no instalaciones ni pruebas repetidas aquí.

No llegaron `knx_test.py`, `knx_cemi_test.py`, `host_protocol_test.py`, `host_protocol.py` ni `knx_bridge_rx_test.py`. No se reconstruyeron ni presentaron como originales. Tampoco hay nuevos logs/capturas independientes para repetir esa integración. Los tests añadidos comprueban vectores documentados, no un parser de producción recuperado.

Falta máximo de payload, timeouts parciales, resincronización cuando SYNC aparece dentro del payload, baud/paridad, saturación, duplicados y retorno físico MCU→PC. Faltan TP→cEMI, TX_REQ/TX_CON, origen KNX efectivo en tunneling y consumidor de estado. La doble marca SYNC y CRC no demuestran recuperación acotada de un parser de flujo.

Se conserva KVT v1 como diseño recuperado, sin sustituirlo por otro framing ni afirmar compatibilidad comercial. El contrato se completará desde esta base tras revisar fuentes originales y pendientes.
