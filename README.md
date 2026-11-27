# Proyecto Integrador 3 - SmartHome Bridge

Prototipo académico de Ingeniería en Electrónica y Telecomunicaciones, Universidad ORT Uruguay.

Para operar el montaje, seguí la **[guía de puesta en marcha](docs/firmware/knx-virtual-serial.md)**. El **[referencia del firmware y tabla DALI–KNX](docs/firmware/referencia-firmware.md)** reúne arquitectura, decisiones de diseño, código y pruebas. [CONTINUAR.md](CONTINUAR.md) reúne el estado técnico para el equipo.

SmartHome Bridge combina **control local** (contactos, reóstatos y analógicas acondicionadas) con un **gateway lógico KNX↔DALI**. La STM32 interpreta KNX y realiza el mapeo; el PC transporta/adapta mensajes y presenta estados. El bus DALI y su fuente/PHY son reales; KNX TP1 físico y certificación quedan fuera del alcance.

```mermaid
flowchart LR
  K[KNX Virtual] <-->|KNXnet/IP| P[PC / Python]
  P <-->|KVT v1 sobre USB serie| E[ESP32]
  E <-->|UART half duplex por J7| M[STM32 / cuatro tareas FreeRTOS]
  L[Entradas locales] --> M
  M <-->|PA8 TX / PB10 RX| D[PHY y bus DALI]
  D <--> G[Equipo DALI real]
  P --> V[UI de estados prevista]
```

El perfil principal **Gateway_Debug** integra cuatro tareas estáticas y ejecutor DALI, con J1→B1/J2→A0. El banco confirmó switching y dimming mantenido con STOP en las dos luces desde KNX Virtual. [Guía y pruebas](docs/firmware/rtos-principal.md).

## Escribir el informe

El proyecto LaTeX está en [informe/](informe/README.md). Abrir
`informe/informe.code-workspace` en VS Code para editar capítulos y compilar
el PDF con Tectonic. Incluye el índice de trabajo y un primer borrador de
diseño electrónico; los apartados pendientes están señalados explícitamente.

## Empezar el firmware

Leer [SHBRIDGE V1 — Arquitectura y contrato de implementación STM32](docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md): documento de entrega del 2026-11-09 con módulos, tareas, eventos, arbitraje, protocolos, memoria, fases y pruebas. [ADR 0004](docs/decisions/0004-arquitectura-firmware-v1.md) fija su precedencia y los datos de integración que deben completarse. Debug/Release conservan la prueba PWM; P3_Debug contiene la utilidad de banco DALI validada con un equipo. El documento describe el gateway V1, separado de ese banco.

## Empezar por el hardware

1. [Lectura completa de los esquemáticos](docs/hardware/lectura-esquematicos.md): redes, componentes, polaridades y consecuencias para firmware.
2. [Revisión seleccionada y procedencia](docs/decisions/0001-revision-de-trabajo.md).
3. [Esquemáticos PDF](hardware/exports/recovered-20260907/SHBRIDGE1.0.pdf), para revisar sin KiCad.
4. Abrir `hardware/kicad/SHBRIDGE1.0.kicad_pro` en KiCad 10.0.6.
5. [Bitácoras nuevas y KVT](docs/reports/incorporacion-materiales-20261022.md).
6. [Verificación inicial](docs/reports/verificacion-inicial.md) y [entorno/build](docs/firmware/entorno-y-compilacion.md).

## Estado real

- Fuentes KiCad recuperadas del árbol local del 07/09, sin mezclar PCB y hojas de otras instantáneas. No son una nueva liberación de fabricación.
- Proyecto STM32: Debug/Release conservan el PWM recibido. P3_Debug agrega el banco DALI: un LCM probado en scan, errores/recuperación y asignación 0→1→0 con retención tras los cortes informados. A queda en 0, LED desconectado; gateway/FreeRTOS productivos separados.
- Interfaz Python incorporada en [`KNXBridge/`](KNXBridge/README.md): KVT v1, conversión TP/cEMI, transceiver RX/TX y enlace host en memoria. Las pruebas de software y la integración física por ESP32 están registradas en su [bitácora](KNXBridge/BITACORA.md). Ver [ADR 0003](docs/decisions/0003-integracion-knxbridge-kvt.md).
- Captura KNX ON/OFF disponible en `tests/fixtures/prueba.xml`; no acredita integración con STM32/DALI.
- J7 conecta PA3 y GPIO27 para el ida y vuelta UART half duplex. READY/ERROR y KVT operan sobre ese enlace. La campaña física de recuperación ante cortes sigue pendiente.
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
| `informe/` | Fuentes LaTeX del informe, bibliografía y configuración de edición |
| `tests/` | Vectores, procedimientos y futuras pruebas ejecutables |
| `resources/archive/` | Manifiestos y revisiones históricas seleccionadas |
| `tools/` | Build portable y verificación de conectividad |

La carpeta recibida `SmartHome Bridge/` permanece intacta y está excluida de Git. [Catálogo histórico](resources/archive/README.md). Repositorio privado: [manueloyh/Proyecto-Integrador-3](https://github.com/manueloyh/Proyecto-Integrador-3). Sin licencia global elegida ni autorización general para redistribuir documentos de terceros. Equipo/roles y colaboradores por confirmar.

## Núcleo del firmware principal

firmware/stm32/App incorpora selección local por equipo, brillo progresivo, dimming KNX relativo y mapping A2/14/3-B6/7/8 bajo0/0, con KVT/TP y feedback desde observaciones válidas. El recorrido completo es de 4 s. El núcleo pasó 53.285 comprobaciones nativas y la compilación de seis módulos Cortex-M3. El perfil Gateway_Debug enlaza las tareas, los periféricos y el transporte PA3/ESP32. [Integración y pruebas](docs/firmware/nucleo-principal.md), [evidencia](tests/results/nucleo-principal-software-20261124.json).

## Firmware de prueba P3

El proyecto CubeIDE existente firmware/stm32 (smarthouse_bridge) incorpora P3_Debug. Las [herramientas OpenOCD](tools/openocd/README.md) generan el perfil local smarthouse_bridge P3 OpenOCD de tipo GDB Hardware Debugging e inician el servidor externo en 127.0.0.1:3333. Compilar, cargar y operar desde el IDE siguiendo la [guía P3](docs/firmware/banco-p3.md). Las fuentes se enlazan desde firmware/bench/p3; arranca sin tráfico y asigna 0/1 solo por orden explícita, con un driver físico por vez. Importación/build CubeIDE y pruebas PC aprobados; tanda funcional de un driver aprobada por las salidas aportadas por el usuario. Debug/Release originales conservados; gateway V1 separado.

Antecedente del11/11: [cierre del 11/11](docs/reports/cierre-sesion-20261111.md) y [resultados con un LCM](tests/results/P3-UN-DRIVER-20261111.md). En esa fecha A quedó en0 y B/coexistencia, LED/térmica seguían pendientes. El cierre actual del19/11 documenta los avances posteriores.

Control local de banco por selección: J1/PA0 habilita edición de A0 y J2/PA1 de B1. J3/PA4 regula y apaga los equipos seleccionados; deseleccionar retiene la última consigna y reseleccionar adopta el pote actual. Calibración30..2000 conservada. Perfil130 con ADC5 ms, objetivos50 ms/canal, fade código1 (0,707 s nominales) y verificación posterior a los envíos. El usuario informa respuesta rápida con saltos en128 y confirma satisfacción con el fade corto130; no se midió su duración óptica. [Guía de Local_Debug](docs/firmware/control-switch.md), [decisión de arquitectura](docs/decisions/0005-control-local-por-seleccion.md).

Cierre actual y próximo trabajo: [sesión del19/11/2026](docs/reports/cierre-sesion-20261119.md). Se retoma con el firmware final KNX↔DALI, reconciliando arquitectura y banco antes de integrar.
