# Cierre del banco DALI y control por switch — sesión del12/11/2026

Cierre documental y publicación preparados el **13/11/2026**. Leer primero este documento y CONTINUAR.md al retomar. La bitácora071–103 conserva fallos, correcciones y alcance de cada prueba.

## Resultado funcional confirmado

El usuario observó ON/OFF por comandos P3 y luego confirmó «Anduvo perfecto el switch, prende y apaga». Aclaró expresamente que fue con **J1/PA0**, que la entrada estaba bien y que el programa se había quedado en un «estado raro». Retiró la sospecha de daño: **no registrar J1/PA0 como quemados**. El cambio provisional a J2/PA1 se retiró antes de publicar. No se recibió un registro posterior que permita identificar la causa exacta del estado extraño ni comprobar limpieza del aviso de lámpara.

La observación acredita actuación funcional en el ensayo informado, sin extrapolar exactitud de dimming, estabilidad térmica, duración o gateway KNX. [Registro del resultado](../../tests/results/local-switch-05-visual-pass-20261112.json).

## Configuración que debe conservarse

| Elemento | Configuración final |
|---|---|
| Entrada | J1.1 GND MCU ↔ switch mantenido de contacto seco ↔ J1.2 |
| GPIO | PA0 activo bajo: abierto1, cerrado0; muestreo5 ms/antirrebote30 ms |
| Pull-up | JP1 pines1–2, R1=10 kΩ ya montada; sin resistencia adicional ni pull-up interno |
| Filtro | JP2 abierto para esta tanda |
| Driver | Un LCM-40DA en dirección corta0; segundo driver no ensayado |
| Carga | LED24 W conectado, atornillado a chapa con pasta térmica según usuario |
| Corriente | DIP350 mA para estos ensayos |
| Proyecto | CubeIDE existente Software/firmware/stm32, smarthouse_bridge |
| Control por switch | Local_Debug/smarthouse_bridge_local.elf; perfil GDB Hardware Debugging smarthouse_bridge Local OpenOCD |
| Comandos manuales | P3_Debug/smarthouse_bridge_p3.elf; perfil P3 OpenOCD, distinto del local |

Local_Debug arranca OFF, requiere apertura inicial y mantiene ON mientras el contacto está cerrado, con código160 limitado al rango del equipo y techo200. Abierto solicita OFF. La CPU debe correr; pausar detiene el muestreo y la lógica. No incorpora potenciómetro ni ADC. [Guía de cableado, carga y diagnóstico](../firmware/control-switch.md).

## Cambios de software incluidos

- Comandos p3_off0, p3_on0 y p3_level0 para prueba manual temporizada, con consultas y OFF final. El pulso sigue durando2 s; Local_Debug es la aplicación mantenida sin ese temporizador.
- Consultas de presencia, MIN/MAX, FADE TIME/RATE, ACTUAL LEVEL y STATUS; diagnóstico separado sin alterar la ABI88 bytes del mailbox P3.
- Aplicación local de un switch, historial circular, apertura inicial, sondeo, recuperación de errores y parada solicitada local_stop. Un único emisor de DALI en primer plano; TIM1/DMA y captura TIM2 conservados.
- Corrección de política de diagnóstico: STATUS bit1 (fallo de lámpara) permanece visible en estado/historial y permite un pedido deliberado ON. Bit0 (fallo de equipo) y errores de comunicación siguen inhibiendo. Éxito del intercambio no certifica lámpara sana ni luz observada; requested/sent/actual se conservan separados.
- Configuración Local_Debug y generador de perfil local OpenOCD dentro del proyecto existente. Debug/Release/P3_Debug preservados; no se regenera .ioc ni se reemplaza vendor.

## Diagnóstico y límites que deben conservarse

Se recuperó comunicación al reemplazar una placa anterior; no se identificó un componente específico dañado. El intento de medición de bus y las condiciones de osciloscopio quedan registrados en la guía instrumental; no declarar validación eléctrica completa por el éxito funcional.

Los pulsos previos reportaron160→159 y180→176 a tiempo fijo, aunque se observó encendido y OFF final. MIN149/MAX254 y FADE TIME/RATE89 (0x59) fueron leídos. El tiempo nominal del código5 es2,828 s y es compatible con una transición pendiente a los2 s, pero no demuestra por sí solo la causa exacta de las diferencias. No se amplió tolerancia ni se escribió fade/NVM para hacer pasar la comprobación.

El perfil local anterior repetía OFF OK y rechazo por STATUS2. La entrada física PA0 produjo1→0→1 y luego se confirmó actuación por switch. El último éxito no incluye un mailbox posterior, temperatura ni hash de imagen cargada; no inventar esos datos. El aviso de lámpara sigue sin cierre diagnóstico.

## Verificación y publicación

4337 checks portables de protocolo/commission,57998 de captura/ISR con registros dobles y61 de control local aprobados. También18 pruebas Python generales,205 KNX y comprobación de archivos hardware55 componentes/135 pads/cuatro hojas. CubeIDE P3_Debug y Local_Debug sin errores/advertencias. [Evidencia de entrega final](../../tests/results/entrega-control-local-20261113.json). Las pruebas PC no sustituyen hardware y la revisión de archivos no equivale a un nuevo ERC/DRC o medición de bus.

Usuario autoriza commit, push e integración en main. El checkout ya está en main: se integra directamente, sin crear una rama o merge artificial. No se publican productos de build, perfiles con rutas locales, secretos ni preferencias personales del IDE. Consultar el historial Git para el identificador final de entrega.

## Continuar después

1. Conservar J1/PA0 y repetir un ciclo breve ON/OFF si se retoma el banco; guardar local_status y observación visual, especialmente gear_status/actual/faults.
2. Si reaparece el «estado raro», capturar phase/historial/GPIO antes de reiniciar; distinguir CPU pausada, perfil, apertura inicial y fallos de transporte.
3. Estudiar evolución del nivel/fade y aviso de lámpara con diagnóstico de lectura, sin dar por resueltas las discrepancias exactas.
4. Luego, según pedido del equipo: térmica/700 mA, segundo driver, potenciómetro y gateway V1. Ninguno forma parte del resultado ON/OFF aprobado aquí.
