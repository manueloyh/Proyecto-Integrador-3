# ADR0008 — Modo mantenido del perfil KNX Virtual

Fecha26/11/2026. Adoptado para cumplir el comportamiento acordado por el usuario: hold sube/baja, soltar detiene, recorrido completo4s. Complementa ADR0005/0007; no altera el wire KVT/READY ni el mapping.

## Evidencia y corrección del diagnóstico anterior

En157 el usuario confirma switching A/B pero no percibe regulación. La captura real muestra0D/05 y Break08/00 en0/0/14; una lectura SWD sin halt muestra target=sent=observed216 y una rampa finita250ms. El núcleo estaba ejecutando pasos6,25%, no el recorrido mantenido esperado.

Se había propuesto cambiar el emisor a100%. Al revisar ETS directamente, D4 CH4 tiene Dimming Steps=16 y su desplegable solo ofrece8/16/32/64. No hay opción de un paso/100% en este producto. Se descarta esa propuesta, se deja16 sin cambios y no se descarga ETS. Cerrar el panel de monitor fue solo un cambio de disposición visual.

## Política explícita de aplicación

El perfil del banco `bench_mapping.h` habilita `SHB_KNX_VIRTUAL_HOLD_DIMMING=1`. En Task_Gateway, un comando relativo con step no cero inicia movimiento en la dirección recibida hasta el extremo encendido; ambas variantes de Break detienen. Se conserva pendiente por debajo del máximo4s la misma velocidad de recorrido. Subir desde OFF enciende en MIN y avanza; bajar desde OFF lo conserva apagado; bajar regulando llega a MIN encendido. ON/OFF sigue separado. Selección local y cierre host cancelan la rampa conforme al núcleo existente.

Esto es una política configurada del receptor para los botones del demo, no una afirmación de que todos los telegramas DPT3 significan100%. El frame original no se modifica y PC/ESP32 siguen opacos. La API pura shb_gateway_relative conserva pasos finitos según StepCode; las pruebas originales de los16 valores siguen pasando. Compilar con SHB_KNX_VIRTUAL_HOLD_DIMMING=0 selecciona esa política finita para otro perfil. No se convierte esta decisión de banco en regla universal de interoperabilidad KNX.

La implementación utiliza el comando interno de rango completo del núcleo, con límite temporal y STOP ya existentes, evitando duplicar generación de rampas. No hay reenvío automático desde PC ni generación de órdenes semánticas en Python.

## Verificación

Regresión de Task_Gateway con ambos canales y confirmaciones KNX simuladas: movimiento después de1200ms ante0D, stop08, bajada05, stop00, máximo alcanzado tras4500ms de ejecución y salida OFF restaurada. El núcleo finito sigue verificando0D en250ms. El banco físico y los resultados posteriores quedan en bitácora158 y su reporte; pruebas nativas no acreditan LEDs.

Resultado158: CubeIDE y nativos de ambas variantes aprobados; firmware cargado/Verified OK. El usuario confirma A/B dimming y STOP. [Evidencia](../../tests/results/knx-dimming-mantenido-20261126.json). No hay aceptación de campaña física de recuperación ni certificación KNX.
