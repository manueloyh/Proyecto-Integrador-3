# OpenOCD local + GDB Hardware Debugging para P3

Flujo adaptado de tools/openocd de Obligatorio, revisado el 2026-11-11. Ese repo se consultó en modo lectura. Aquí se mantiene el proyecto smarthouse_bridge y la configuración P3_Debug de SmartHome Bridge.

## Preparación de esta PC

1. Ejecutar **find_cubeide_tools.bat**. Detecta OpenOCD, st_scripts y GDB en C:\ST y genera tool_paths.txt local.
2. El finder llama configure_profile.ps1: lee la plantilla, toma el ID real de P3_Debug y genera **Software/firmware/stm32/smarthouse_bridge P3 OpenOCD.launch**, tipo **GDB Hardware Debugging**, con la ruta real de GDB. Si ya existía un perfil, guarda una copia en build/p3-debug-profile-backups antes de reemplazarlo.
3. Refrescar el proyecto con F5; si el IDE conserva el tipo anterior, cerrar/reabrir el proyecto. Elegir el perfil bajo GDB Hardware Debugging, no bajo STM32 Cortex-M C/C++ Application.

Esta preparación no inicia servidor ni conecta una placa. Rutas y perfil local están ignorados por Git; la plantilla .launch.example y scripts sí se comparten. No hay rutas personales ni versiones de instalación fijadas en la plantilla. Si CubeIDE está en otra raíz, adaptar CUBEIDE_ROOT en el finder o completar tool_paths.txt con las tres rutas y ejecutar configure_profile.ps1.

## Servidor y depuración

Con drivers y 24 V apagados, conectar MCU/SWD como indica la [guía P3](../../docs/firmware/banco-p3.md).

1. Ejecutar **start_openocd.bat** y dejar abierta la consola. **Este paso sí conecta al ST-Link y ejecuta init/reset halt sobre la placa.** No se ejecutó durante la preparación del asistente.
2. Verificar que el servidor escucha en **127.0.0.1:3333**. Mantener un único OpenOCD y evitar localhost: el repo de referencia documenta una conexión IPv6 a otro servicio. Eso es un antecedente, no prueba del origen del PC=0 observado en SmartHome Bridge.
3. En CubeIDE seleccionar P3_Debug y Build Project. Debug Configurations → GDB Hardware Debugging → smarthouse_bridge P3 OpenOCD.
4. Confirmar el ELF P3_Debug/smarthouse_bridge_p3.elf para imagen y símbolos. Iniciar Debug **sí carga firmware**.
5. El perfil ejecuta reset halt antes/después de cargar y compara .isr_vector y .text. Exigir matched en ambas; si difieren, detenerse antes de interpretar variables. No se compara RAM sin inicializar.
6. Queda detenido tras reset, normalmente en Reset_Handler. Pulsar F8 para ejecutar startup y llegar a espera. Luego pausar en reposo para leer g_p3 con **Expressions** o p3_status.

El perfil carga ../bench/p3/p3.gdb desde el directorio de trabajo Software/firmware/stm32. Los comandos p3_scan, p3_assign0/1 y p3_verify0/1 reanudan y ponen un breakpoint temporal de hardware en p3_operation_finished. Al terminar, se detiene con resultado publicado y DMA liberada. No necesita Live Expressions. No pulsar Suspend durante BUSY para tomar una foto; esperar la parada final. Un solo driver físico para asignar.

## Comprobaciones sin hardware

find_cubeide_tools.bat /nopause permite preparación no interactiva. Para revisar la sintaxis del cfg se usa P3_OpenOCD.cfg y se sale con shutdown antes de init; **no ejecutar session.cfg como prueba offline**, porque contiene init/reset halt.

La configuración base, el perfil genérico y GDB/macros se validaron sin target; CubeIDE compiló P3_Debug con cero errores/advertencias. Esto no acredita conexión real, carga o respuesta DALI. Ver [guía de operación](../../docs/firmware/banco-p3.md) y evidencia de software en tests/results.
## Historial del diagnóstico de conexión — 2026-11-11

El usuario obtuvo detección de ST-Link V2J46S7 y voltaje reportado 3,241 V, pero init mode failed al acceder al target. Para el próximo intento se configura SWD a 100 kHz en P3_OpenOCD.cfg; no cambia el reloj/temporización del firmware. Revisar primero alimentación única, GND común y SWDIO/CLK por etiquetas. Este estado no acredita carga ni arranque de P3; ver bitácora 038.

Actualización: con BOOT0=1/BOOT1=0 el usuario informa conexión; con BOOT0=0 vuelve a fallar después de informar una carga. P3 se corrigió para permanecer despierto (sin WFI/WFE), evitando depender de DBG_SLEEP al conectar SWD después de energizar. Recompilar P3_Debug y cargar el ELF corregido con arranque de recuperación; exigir matched antes de restituir BOOT0=0 con alimentación quitada. Resultado físico pendiente; ver recuperación en docs/firmware/banco-p3.md y bitácora 041. El montaje actual usa exclusivamente 3,3 V del ST-Link como alimentación del módulo, sin USB-C.

## Estado al cierre

El usuario completó carga y ensayos funcionales con un LCM en la imagen con full SWJ, sin WFI y RX secuencial CH3. A queda en 0. Los párrafos anteriores registran etapas del diagnóstico, no fallas pendientes que obliguen a recuperar por ROM cada vez. Usar la [guía actual](../../docs/firmware/banco-p3.md) y el [cierre](../../docs/reports/cierre-sesion-20261111.md). Osciloscopio, B y actuación LED siguen pendientes.

## Aplicación de switches mantenidos

El mismo proyecto tiene **Local_Debug**, imagen Local_Debug/smarthouse_bridge_local.elf. Generar un perfil aparte con `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/openocd/configure_profile.ps1 -Configuration Local_Debug`. Se usa el mismo servidor externo, nunca dos a la vez. El perfil es **smarthouse_bridge Local OpenOCD** (GDB Hardware Debugging), conserva reset/compare/source y no arranca solo. F8 inicializa; después la CPU debe correr para leer J1/PA0 y J2/PA1. [Montaje, funcionamiento y diagnóstico](../../docs/firmware/control-switch.md). No se regenera CubeMX ni se reemplazan Debug/Release originales. P3_Debug sigue siendo el banco de comandos temporizados.
