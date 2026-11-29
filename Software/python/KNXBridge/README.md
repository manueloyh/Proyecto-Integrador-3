# Interfaz KNX virtual Python

> Estado158: control físico KNX Virtual→STM32→DALI aceptado por el usuario en A/B: ON/OFF, dimming mantenido y STOP. READY/ERROR/KVT: ADR0007; política específica del demo: ADR0008. [Guía operativa](../../../docs/firmware/knx-virtual-serial.md), [reporte](../../../tests/results/knx-dimming-mantenido-20261126.json). El puente está activo indefinidamente en COM6 por pedido explícito.

> Estado157,26/11/2026: nuevo puente serial real con READY/ERROR y KVT sobre ESP32/PA3. [Guía de ejecución](../../../docs/firmware/knx-virtual-serial.md), [ADR0007](../../../docs/decisions/0007-ready-error-kvt-pa3.md). Switching A/B físico confirmado; dimming completo pendiente de paso ETS100%. Los apartados de implementación solo en memoria son antecedentes o describen ese módulo específico.

Python transporta/adapta KNX; STM32 interpreta GA/DPT y realiza el mapping KNX↔DALI. Esta carpeta incorpora los avances que se desarrollaron por separado del repositorio de hardware/firmware. Ver [ADR 0003](../../../docs/decisions/0003-integracion-knxbridge-kvt.md).

## Entorno y pruebas

Entorno comprobado: Windows, Python 3.13.15 y XKNX 3.20.0. Desde la raíz del repositorio, en PowerShell:

```powershell
cd Software/python/KNXBridge
py -3.13 -m venv .venv
.venv/Scripts/python.exe -m pip install -r requirements.txt
.venv/Scripts/python.exe -B -m unittest discover -s tests -q
```

Recrear `.venv` si se trasladó desde otra carpeta. El entorno y las cachés están excluidos por el `.gitignore` raíz. `requirements.txt` fija XKNX; no es un lock de todas las dependencias transitivas.

La suite incluye pruebas negativas exitosas: entradas corruptas y fallos provocados que se rechazan como se esperaba. No conecta a KNX Virtual ni abre UART. Las pruebas asíncronas necesitan los sockets internos del event loop de Windows; en la sesión de desarrollo se ejecutaron fuera del sandbox restringido.

## Componentes

| Archivo | Responsabilidad |
|---|---|
| `host_protocol.py` | KVT v1, CRC y parser incremental con límites y polling |
| `knx_tp.py` | Conversión estructural cEMI↔TP estándar y check byte |
| `knx_transceiver.py` | KNX/IP, RX y una solicitud TX activa con confirmación |
| `host_link.py` | Bytes en memoria, FIFO TX y modo protegido optativo con HostSession |
| `host_session.py` | Modelo lógico READY, contexto y recuperación; composición en memoria disponible |
| `tests/` | Regresión automatizada y dobles de KNX/IP |

El enlace en memoria usa un cliente KNX inyectado en los tests; su implementación también puede componer XKNX real. No simula el estado físico de un balasto ni el firmware.

## Modelo de sesión READY

[HOST_SESSION.md](HOST_SESSION.md) documenta el modelo lógico OFFLINE/SYNCHRONIZING/WAIT_READY/ACTIVE/RECOVERING y sus pruebas. Rechaza tramas de aplicación antes de READY, descarta correlaciones antiguas y admite recuperación explícita. MemoryHostLink admite session_guard de forma explícita: exige READY antes de start(), protege RX/TX y descarta trabajo antiguo al recuperar. Las 205 pruebas locales cubren esa composición con dobles. El enlace sin guard y los scripts directos no tienen esta protección. READY/ERROR binarios y UART con MCU siguen pendientes del contrato compartido.

## Ensayos con KNX Virtual

Abrir KNX Virtual con la topología documentada y cerrar ETS. Estos comandos son manuales; TX envía un feedback a `0/0/3`, ON por defecto u OFF con `--state off`:

```powershell
.venv/Scripts/python.exe -B knx_transceiver_rx_test.py
.venv/Scripts/python.exe -B knx_transceiver_tx_test.py
.venv/Scripts/python.exe -B knx_transceiver_tx_test.py --state off
```

Ejecutarlos por separado. Cada ejecución TX envía una sola solicitud con SEQ=2A en una sesión nueva y finaliza; no alterna ON/OFF automáticamente. Mantener D4 CH4, `0/0/2` comando, `0/0/3` feedback e IA del túnel `1.0.255`; D7 CH2 permanece desvinculado. Verificar Tracer y D4 por separado: `L_Data.con` confirma enlace local, no actuación DALI.

Los scripts experimentales anteriores siguen disponibles. Algunos instalan interceptores globales al importarse; no importarlos junto con el adaptador en un mismo proceso.

## Estado y límites

La [bitácora](BITACORA.md) contiene comandos, resultados y tareas pendientes. El [contexto maestro](SmartHomeBridge_Contexto_Completo.md) conserva los vectores y la arquitectura; su nota inicial remite al avance actualizado.

KVT v1 y el comportamiento del software cuentan con regresión automatizada. Los ensayos históricos con KNX Virtual no sustituyen repetirlos sobre el adaptador nuevo. UART física, protocolo de errores locales hacia STM32 y firmware integrado siguen pendientes. No se implementó ni se acredita compatibilidad con NCN5121. Las pruebas Python no resuelven el retorno eléctrico MCU→PC documentado en hardware.
