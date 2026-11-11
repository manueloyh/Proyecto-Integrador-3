# P3 — Identificación SWD y respaldo previo

Fecha: 2026-11-11. Registro histórico de preparación, anterior a la carga y pruebas del usuario. No se completó respaldo desde el asistente. Después se leyeron device_id=0x10010414/flash_kib=256, se cargó P3 y se completó la tanda con A; marcado real pendiente. Para operar usar la [guía vigente](../../docs/firmware/banco-p3.md), no interpretar los resultados iniciales de enumeración como el estado final.

**Flujo vigente solicitado:** usar el proyecto CubeIDE existente y su configuración P3_Debug con OpenOCD, según la [guía P3](../../docs/firmware/banco-p3.md). Los comandos CLI de este registro son una alternativa anterior, no un requisito del flujo IDE.

## Fotos aportadas

- Módulo STM32 con USB-C, marcado de familia STM32F103; sufijo no legible con certeza. Cristal rotulado 8.000, dato visual, no frecuencia medida.
- Módulo fuera de la carrier, en protoboard con conexiones de otro proyecto. La foto no acredita conexión eléctrica MCU-carrier ni verifica el cableado SWD completo.
- Carrier SmartHome Bridge V1.0 armada, sockets sin módulo en la captura; J4 sin cables y J6 con dos conductores hacia un driver. JP7 aparenta estar abierto; verificar físicamente y por continuidad sin energía, sin inferir estado solo de la imagen.
- Driver de la foto: LCM-40DA, S/N RB37195483, etiqueta Vmax=110 V. DIP parcialmente visible; no se declara su posición aprobada. Su foto no demuestra que esté desenchufado de la red.
- ST-Link mini de diez pines, pinout de su carcasa registrado en el procedimiento principal. No usar colores como identificación.

## Secuencia inicial propuesta — registro histórico

1. Con toda alimentación retirada, mantener driver desenchufado de red y fuente de 24 V apagada. Para identificar/resguardar firmware no hace falta instalar el módulo en la carrier. Aislar los accesorios de otro proyecto de la protoboard antes de alimentarlo; no alterar BOOT por inferencia.
2. Alimentar el módulo por su propio USB-C como única fuente. Si todavía está fuera de la carrier, JP7 no interviene. Si se instala en la carrier usando ese USB, JP7 abierto y J5 sin alimentar. La alternativa J5 del carrier exige JP7 cerrado y USB del módulo sin cable.
3. ST-Link: SWDIO (2 según su carcasa) a PA13/IO; SWCLK (6) a PA14/CLK; GND (3 o 4) a GND MCU. Salidas 3,3/5 V del ST-Link sin conectar. Identificar los terminales reales del módulo; no traducir por orientación o colores de foto. No se usa RST no verificado.
4. Conectar ST-Link al PC. En STM32CubeProgrammer elegir ST-LINK, puerto SWD y frecuencia inicial 1000 kHz; Connect. Registrar S/N del programador, Device ID, nombre/familia detectados, Flash size y tensión de target indicada (si está disponible). El nombre de familia/Device ID no acredita por sí solo el código comercial completo ni autenticidad del chip; contrastar inscripción y tamaño.
5. Antes de programar, guardar la Flash del firmware anterior. Para C8 confirmado, leer desde 0x08000000, tamaño 0x10000 (65536 bytes), a un archivo .bin nuevo bajo build/p3-backup/. Si se detecta otro tamaño/modelo, ajustar el alcance antes de leer, sin escribir nada. Calcular SHA-256 y conservar log del programa. El respaldo de Flash no incluye automáticamente Option Bytes ni EEPROM/almacenamiento externo; no es garantía de restauración integral de otro proyecto.
6. Si falla por protección de lectura, detener: no usar Read Unprotect/RDP regression, borrado, actualización del programador ni cambios de Option Bytes como solución automática. La regresión de protección puede borrar Flash.

CLI equivalente para el C8 ya confirmado (no se ejecutó sobre hardware):

```powershell
# $p3Programmer debe apuntar al STM32_Programmer_CLI.exe de la instalación local.
# La carpeta debe existir y el nombre de salida debe ser nuevo.
& $p3Programmer -c port=SWD freq=1000 -u 0x08000000 0x10000 $p3BackupFile
Get-FileHash -LiteralPath $p3BackupFile -Algorithm SHA256
```

La conexión SWD puede detener el programa anterior. Hacerla con la potencia externa desconectada. La ayuda local de STM32CubeProgrammer 2.20.0 confirma -u/--upload como lectura de memoria hacia archivo; no contiene orden de borrado ni programación en el comando propuesto.

## Resultado inicial de esta preparación

Consulta ejecutada: STM32_Programmer_CLI -l st-link. Resultado: No ST-Link detected! Se encontró la herramienta instalada, pero no se conectó ningún target. No se conoce aún modelo/memoria por SWD ni se dispone de backup. Esto no diagnostica por sí solo un fallo del adaptador: puede estar desconectado, sin driver USB o no disponible en este entorno.

## Continuación hacia commissioning

Con identificación y respaldo resueltos, preparar una imagen separada de banco para la familia confirmada. No cargar el PWM de main ni el ELF sintético de la rama V1. La utilidad de commissioning STM32 ya está implementada/compilada como banco separado; ver [guía P3](../../docs/firmware/banco-p3.md); la inspección de fotos y el respaldo no asignan direcciones DALI.

Antes de la transacción P3: módulo conectado a la carrier con orientación verificada, única alimentación MCU, fuente aislada 24 V en J4 y un solo LCM en J6. Salida LED sin carga únicamente bajo un montaje revisado con bornes protegidos y condiciones del fabricante comprobadas; la ficha especifica hasta 110 V en vacío y no se presupone funcionamiento idéntico al de un LED conectado. No conectar LED con driver energizado.

Referencias: [campaña P0-P7](T-LED-LCM40DA-01.md), [lectura de esquemas](../../docs/hardware/lectura-esquematicos.md), [STM32CubeProgrammer UM2237](https://www.st.com/resource/en/user_manual/um2237-stm32cubeprogrammer-software-description-stmicroelectronics.pdf).

Montaje posterior ensayado: alimentación única del módulo desde 3,3 V rotulados del ST-Link mini, GND/SWDIO/SWCLK, J5 sin cable y JP7 abierto; usuario sin cable USB-C. No unir fuentes. El pinout se toma de la etiqueta del adaptador. [Resultados finales](../results/P3-UN-DRIVER-20261111.md).
