# Protocolos

La bitácora recupera una decisión posterior a la guía: **KNX TP dentro de KVT v1**, con SYNC A5 5A, versión/tipo/secuencia, longitud LE y CRC16/CCITT-FALSE. [Formato y evidencia](kvt-v1-recuperado.md).

ADR 0002 conserva esa base con integración pendiente: fuentes Python, retorno/confirmación/error, buffers, recuperación serial, baud y retorno físico MCU→PC. No se declara emulación compatible NCN5121/TP-UART.

`tests/fixtures/prueba.xml` contiene indicaciones CommonEmi ON/OFF. Los vectores KVT se preservan aparte: capas diferentes, sin acreditar integración STM32/DALI.
