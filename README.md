# Proyecto Integrador 3 - SmartHome Bridge

Prototipo académico de Ingeniería en Electrónica y Telecomunicaciones, Universidad ORT Uruguay.

SmartHome Bridge combina **control local** (contactos, reóstatos y analógicas acondicionadas) con un **gateway lógico KNX↔DALI**. La STM32 interpreta KNX y realiza el mapeo; el PC transporta/adapta mensajes y presenta estados. El bus DALI y su fuente/PHY son reales; KNX TP1 físico y certificación quedan fuera del alcance.

```mermaid
flowchart LR
  K[KNX Virtual] <-->|KNXnet/IP| P[PC / Python]
  P <-->|KVT v1 / UART física pendiente| M[STM32 / FreeRTOS previsto]
  L[Entradas locales] --> M
  M <-->|PA8 TX / PB10 RX| D[PHY y bus DALI]
  D <--> G[Equipo DALI real]
  P --> V[UI de estados prevista]
```

## Empezar el firmware

Leer [SHBRIDGE V1 — Arquitectura y contrato de implementación STM32](docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md): documento de entrega del 2026-11-09 con módulos, tareas, eventos, arbitraje, protocolos, memoria, fases y pruebas. [ADR 0004](docs/decisions/0004-arquitectura-firmware-v1.md) fija su precedencia y los datos de integración que deben completarse. El proyecto STM32 todavía contiene la prueba PWM; el documento describe el firmware a desarrollar.

## Empezar por el hardware

1. [Lectura completa de los esquemáticos](docs/hardware/lectura-esquematicos.md): redes, componentes, polaridades y consecuencias para firmware.
2. [Revisión seleccionada y procedencia](docs/decisions/0001-revision-de-trabajo.md).
3. [Esquemáticos PDF](hardware/exports/recovered-20260907/SHBRIDGE1.0.pdf), para revisar sin KiCad.
4. Abrir `hardware/kicad/SHBRIDGE1.0.kicad_pro` en KiCad 10.0.6.
5. [Bitácoras nuevas y KVT](docs/reports/incorporacion-materiales-20261022.md).
6. [Verificación inicial](docs/reports/verificacion-inicial.md) y [entorno/build](docs/firmware/entorno-y-compilacion.md).

## Estado real

- Fuentes KiCad recuperadas del árbol local del 07/09, sin mezclar PCB y hojas de otras instantáneas. No son una nueva liberación de fabricación.
- Núcleo V1 en C11 implementado y probado en PC: entradas, brillo, arbitraje de dos equipos, protocolos y piezas de planificación/sesión. Ver [firmware/stm32/README.md](firmware/stm32/README.md). Todavía no hay gateway integrado ni FreeRTOS; la aplicación original PA8 PWM queda preservada como referencia.
- Interfaz Python incorporada en [`KNXBridge/`](KNXBridge/README.md): KVT v1, conversión TP/cEMI, transceiver RX/TX y enlace host en memoria. Pruebas de software registradas en su [bitácora](KNXBridge/BITACORA.md); integración física pendiente. Ver [ADR 0003](docs/decisions/0003-integracion-knxbridge-kvt.md).
- Captura KNX ON/OFF disponible en `tests/fixtures/prueba.xml`; no acredita integración con STM32/DALI.
- Integración UART, contrato de errores hacia STM32 y retorno físico MCU→PC pendientes. J7 sólo conecta RX a PA3; PA2 está libre en la carrier.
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
