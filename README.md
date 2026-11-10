# Proyecto Integrador 3 - SmartHome Bridge

Prototipo académico de Ingeniería en Electrónica y Telecomunicaciones, Universidad ORT Uruguay.

SmartHome Bridge combina **control local** (contactos, reóstatos y analógicas acondicionadas) con un **gateway lógico KNX↔DALI**. La STM32 interpreta KNX y realiza el mapeo; el PC transporta/adapta mensajes y presenta estados. El bus DALI y su fuente/PHY son reales; KNX TP1 físico y certificación quedan fuera del alcance.

```mermaid
flowchart LR
  K[KNX Virtual] <-->|KNXnet/IP| P[PC / Python]
  P <-->|KVT v1 / integración física pendiente| M[STM32 / target FreeRTOS compilado]
  L[Entradas locales] --> M
  M <-->|PA8 TX / PB10 RX| D[PHY y bus DALI]
  D <--> G[Equipo DALI real]
  P --> V[UI de estados prevista]
```

## Empezar el firmware

Leer [arquitectura V1](docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md), [entrada al firmware](firmware/stm32/README.md) y [target V1](docs/firmware/target-v1.md). Hay un target CMSIS/FreeRTOS compilado, separado del PWM original; falta validación en placa y cerrar los datos/contratos de integración. ADR 0004/0005 fijan diseño y concretización.

## Empezar por el hardware

1. [Lectura completa de los esquemáticos](docs/hardware/lectura-esquematicos.md): redes, componentes, polaridades y consecuencias para firmware.
2. [Revisión seleccionada y procedencia](docs/decisions/0001-revision-de-trabajo.md).
3. [Esquemáticos PDF](hardware/exports/recovered-20260907/SHBRIDGE1.0.pdf), para revisar sin KiCad.
4. Abrir `hardware/kicad/SHBRIDGE1.0.kicad_pro` en KiCad 10.0.6.
5. [Bitácoras nuevas y KVT](docs/reports/incorporacion-materiales-20261022.md).
6. [Verificación inicial](docs/reports/verificacion-inicial.md) y [entorno/build](docs/firmware/entorno-y-compilacion.md).

## Estado real

- Fuentes KiCad recuperadas del árbol local del 07/09, sin mezclar PCB y hojas de otras instantáneas. No son una nueva liberación de fabricación.
- Núcleo V1 en C11 probado en PC y target CMSIS/FreeRTOS compilado: cuatro tareas, tres colas, manager/PHY DALI, UART DMA y feedback KNX. Configuración inicial inhibida; backend y RTOS no ejecutados en placa. La prueba PA8 PWM queda preservada.
- Interfaz Python incorporada en [`KNXBridge/`](KNXBridge/README.md): KVT v1, conversión TP/cEMI, transceiver RX/TX y enlace host en memoria. Pruebas de software registradas en su [bitácora](KNXBridge/BITACORA.md); integración física pendiente. Ver [ADR 0003](docs/decisions/0003-integracion-knxbridge-kvt.md).
- Captura KNX ON/OFF disponible en `tests/fixtures/prueba.xml`; no acredita integración con STM32/DALI.
- Backend UART compilado; integración física y contrato binario READY/ERROR pendientes. Sesiones lógicas C/Python probadas por software; Task_KNX sigue cerrada. J7 sólo conecta RX a PA3; PA2 está libre en la carrier.
- USB J5 sólo alimenta. La UI prevista muestra estados; las órdenes de demostración nacen en KNX Virtual o entradas locales.

## Organización

| Ruta | Contenido |
|---|---|
| `hardware/kicad/` | Revisión de trabajo y bibliotecas locales |
| `hardware/exports/` | PDF, netlist y comprobaciones de consulta |
| `hardware/manufacturing/` | Sólo futuras liberaciones aprobadas |
| `firmware/stm32/` | Proyecto existente, HAL y configuración C8 |
| `KNXBridge/` | Interfaz Python, pruebas y bitácora; ver instrucciones de ejecución |
| `software/` | Referencia al puente Python y alcance de la UI prevista |
| `docs/` | Arquitectura, decisiones, esquemáticos, planificación y resultados |
| `tests/` | Vectores, procedimientos y futuras pruebas ejecutables |
| `resources/archive/` | Manifiestos y revisiones históricas seleccionadas |
| `tools/` | Build portable y verificación de conectividad |

La carpeta recibida `SmartHome Bridge/` permanece intacta y está excluida de Git. [Catálogo histórico](resources/archive/README.md). Repositorio privado: [manueloyh/Proyecto-Integrador-3](https://github.com/manueloyh/Proyecto-Integrador-3). Sin licencia global elegida ni autorización general para redistribuir documentos de terceros. Equipo/roles y colaboradores por confirmar.
