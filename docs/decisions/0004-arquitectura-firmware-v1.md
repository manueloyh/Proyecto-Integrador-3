# ADR 0004: arquitectura V1 para implementación del firmware

> Actualización141 (24/11/2026): [ADR0006](../decisions/0006-tareas-y-ejecutor-dali.md) y [guía RTOS](../firmware/rtos-principal.md) describen el target compilado de cuatro tareas, ejecutor DALI y asignación física J1→B/J2→A. El esquema histórico de TOGGLE/bandas/pines no reemplaza esas decisiones. PA3/ESP32 y READY/ERROR siguen pendientes.
Fecha: 2026-11-09. Estado: adoptada como base de diseño para desarrollo; implementación e integración física pendientes.

Actualización del23/11/2026: [ADR 0005](0005-control-local-por-seleccion.md) sustituye la semántica local de switches/pote, sus pines y la regulación por bandas. El resto de contratos se conserva salvo las partes de arbitraje/feedback que requieren reconciliación al integrar KNX.

## Contexto y autorización

El usuario pidió concretar la arquitectura en un Markdown y publicarla en main para que otro integrante implemente el firmware. El prompt maestro del equipo define dos equipos DALI y una distribución de cuatro tareas que difiere de la arquitectura preliminar de un equipo. Las fuentes STM32 actuales siguen siendo la prueba PWM de PA8; la interfaz Python implementa KVT/TP y conserva TYPE 04/05 sin payload operacional definido.

## Decisión

La fuente de entrada para firmware es [SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md](../architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md). Este documento fija alcance, capas y propietarios, pines, cuatro tareas y tres colas estáticas, modelo deseado/observado, arbitraje, bandas de brillo, planificación DALI, KVT existente, configuración, presupuestos y matriz de aceptación.

La antigua distribución DaliService/HostLink/Control/Inputs y el MVP de un equipo de arquitectura.md quedan superados para V1. Se mantiene el historial Git y se convierte ese archivo en entrada al documento vigente. Ningún cambio de firmware o hardware forma parte de este commit documental.

Se concretan como decisiones de diseño: créditos/reservas de colas, conversión informativa de bandas observadas a 20/60/100 %, límites iniciales de aplicación, buffers/perfil operacional UART acotados y criterios de memoria. Son requisitos a verificar, no resultados medidos ni configuraciones aplicadas a Python.

## Compatibilidad y límites

Se conserva ADR 0001 para revisión física y ADR 0003 para KVT v1 y frontera Python/STM32. No se inventan GAs, direcciones cortas, polaridades medidas o cableado existente. Los payloads READY/ERROR permanecen por cerrar con un ADR y fixtures compartidos; la interfaz lógica requerida queda definida y es desarrollable con dobles. No declarar UART con READY interoperable mientras ese contrato no exista.

La tabla B1–B6 identifica requisitos de integración y responsables. La tabla de fases permite desarrollar dominio/drivers mediante dobles sin bloquear todo el trabajo por los datos de banco. La selección del perfil temporal IEC/dispositivo es obligatoria antes del ensayo DALI real.

## Entrega y revisión

Este commit publica documentación de arquitectura y sus entradas. Los cambios locales de campaña KNX, su bitácora y la opción OFF del script permanecen fuera de este commit; el documento diferencia la base remota y esa evidencia local. La publicación se realiza sobre main por instrucción explícita del usuario.

No se programó una placa, regeneró CubeMX, modificó el PHY ni afirmó certificación. La aceptación de la arquitectura no es aceptación de un firmware inexistente.

## Comprobaciones de esta entrega

- Seis archivos documentales revisados, 25 enlaces locales resueltos y bloques de código balanceados; sin caracteres Unicode de reemplazo.
- Cinco vectores KVT del MD aceptados por parse_host_frame; payloads TP aceptados por validate_tp_frame; dos cEMI calculados coinciden con los incluidos.
- Presupuestos de colas, créditos y suma de reservas de memoria recalculados, coherentes (11858 B parciales, no total SRAM).
- `.venv` de KNXBridge: `python -B -m unittest discover -s tests/unit -p "test_*.py" -q` desde raíz; seis pruebas de vectores documentados, OK.
- `git diff --check` sin errores de whitespace. No se modificó código ejecutable ni hardware; no se repitieron ensayos HIL/build STM32 por este cambio documental.

## Actualización de software — 2026-11-09

Después del commit documental b805659, se incorporan a publicación las fuentes/pruebas de la sesión lógica READY y su composición optativa con MemoryHostLink, el ensayo TX OFF y los registros KNX Virtual. Suite KNXBridge: 205 pruebas, OK; vectores documentales raíz: 6, OK. Ver [guía de sesión](../../Software/python/KNXBridge/HOST_SESSION.md) y [bitácora](../../Software/python/KNXBridge/BITACORA.md).

Esto supera el estado de cambios locales sin publicar descrito en la entrega documental original. B1 sigue abierto: no hay payload binario READY/ERROR, transporte UART ni firmware interoperable acreditado. No se cambia la arquitectura de hardware ni se atribuyen ensayos DALI físicos.
