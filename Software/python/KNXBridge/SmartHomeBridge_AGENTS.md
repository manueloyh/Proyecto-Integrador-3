# Instrucciones para Codex — SmartHome Bridge

## Fuente de contexto obligatoria

Antes de modificar este repositorio, **leer `SmartHomeBridge_Contexto_Completo.md` completo** (nombre actual del documento antes referido como `PROJECT_CONTEXT_SmartHomeBridge_Codex.md`) y [BITACORA.md](BITACORA.md). El contexto maestro contiene arquitectura, topología ETS/KNX Virtual, trazas reales, KVT Host Protocol v1, pruebas validadas, límites y plan de trabajo; la bitácora registra los incrementos posteriores. Si el contexto no está presente, solicitarlo antes de hacer cambios arquitectónicos.

## Contratos no negociables sin consulta

- Python es un **transceiver/interfaz KNX virtual**, no la capa de aplicación KNX↔DALI.
- Interpretar las GAs, DPT y APCI funcionalmente y efectuar el mapeo KNX↔DALI corresponde al **firmware STM32**.
- El payload de `KVT RX_IND` y `KVT TX_REQ` es **trama KNX TP lógica completa, incluido el check byte**.
- Preservar el formato **KVT v1** (`A5 5A`, versión `01`, TYPE, SEQ, LENGTH uint16 LE, payload, CRC-16/CCITT-FALSE LE).
- **GA `0/0/2` = orden ON/OFF; GA `0/0/3` = feedback.** D4 CH4 está enlazado a ellas y D7 CH2 se desvinculó.
- No actualizar a ciegas **XKNX 3.20.0** ni cambiar sus APIs internas sin ensayar el flujo KNX Virtual.
- `L_Data.con` es una confirmación de enlace local, no prueba de actuación DALI.
- Las funciones que generan `GroupValueWrite` de prueba en Python **simulan la STM32**: no deben acabar como lógica productiva de mapping.
- La eventual UI de PC será **solo visualización**.

## Forma de trabajo

1. Inspeccionar repositorio real y leer pruebas antes de refactorizar.
2. Exponer plan y cambios propuestos en pasos pequeños.
3. Crear tests de regresión con vectores hexadecimales reales antes de modificar conversores.
4. Diferenciar siempre validado, diseñado y pendiente.
5. Reportar comandos y resultados de tests; no atribuir pruebas que no se ejecutaron.
6. No agregar DALI, dimming, nuevos canales o UI durante refactor del transceiver sin pedido explícito.
7. Leer [BITACORA.md](BITACORA.md) para conocer el avance reciente y agregar una entrada al completar cada incremento significativo, con archivos afectados, decisiones, pruebas y resultados, limitaciones y próximo paso. Diferenciar verificaciones de software de validaciones experimentales; no atribuir ensayos que no se ejecutaron.

## Paso inmediato

Consultar el último incremento en la bitácora antes de elegir la siguiente tarea. Ya hay regresión KVT, parser incremental, conversores puros, adaptador XKNX RX/TX y enlace host en memoria con lecturas acotadas, polling, reset de sesión y FIFO TX limitada. Continuar con validación RX/TX en KNX Virtual y composición/documentación reproducible, manteniendo los vectores y la frontera Python/STM32. Los eventos de rechazo del enlace son diagnóstico local Python: no inventar paquetes KVT ERROR/STATUS. No fijar buffers, flow control ni tiempos UART a partir de la simulación. No afirmar deduplicación universal: cEMI no contiene el SEQ KVT. No importar en un mismo proceso los scripts históricos que instalan parches globales junto con el adaptador nuevo.
