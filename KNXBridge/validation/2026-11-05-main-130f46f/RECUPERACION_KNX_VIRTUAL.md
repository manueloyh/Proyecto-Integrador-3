# Recuperación previa a la validación KNX Virtual

Fecha de registro: 2026-11-05. Fuente: capturas y mensajes aportados por el usuario; el asistente no ejecutó estas descargas.

## Evidencia observada

- ETS y KNX Virtual mostraban interfaz IP Tunneling 127.0.0.1:3671 e IA 1.0.255.
- La configuración inicial mostraba D4 y D7 Unloaded, con sus direcciones 1.0.1 y 1.0.2. D20 estaba Loaded.
- Al intentar descargar la aplicación de D4, ETS mostró Enter BCU Key / aviso BAU password. El aviso no demuestra por sí solo una contraseña elegida por el usuario.
- Se indicó el workaround oficial de KNX Virtual, conservando una copia del estado local antes de reinicializarlo: https://support.knx.org/hc/en-us/articles/11445761582866-BCU-Key-Workaround . No se inspeccionó ProgramData para verificar el procedimiento aplicado.
- La captura posterior mostró D4 en 15.15.255, Unloaded; D20 permanecía Loaded en 1.0.255.
- Después de la descarga de dirección indicada al usuario, su captura mostró D4 en 1.0.1, todavía Unloaded.
- La última captura muestra D4 (KX.tp, KliX), SN 00FA-00250400, ProgVersion v1.0, Status Loaded e IA 1.0.1. Es evidencia de recuperación de dirección/aplicación de ese dispositivo virtual. No prueba todavía sus direcciones de grupo ni recepción de telegramas.
- En la misma captura, D7 sigue en 15.15.255 y Unloaded. No se atribuye recuperación de D7 ni de los demás dispositivos.

![D4 Loaded en 1.0.1](d4-loaded.png)

## Siguiente comprobación

Inspeccionar en ETS D4 CH4: objeto 31 Switching OnOff asociado a 0/0/2 y objeto 33 Switching Feedback asociado a 0/0/3, según la topología histórica del ensayo. Todavía no se recibieron esas propiedades. No asumir que esos objetos cubren el alcance futuro de dos equipos DALI.

Luego verificar/restituir D7 por separado conservando su CH2 desvinculado del comando/feedback del gateway. RX/TX del adaptador de main, Tracer y respuesta visual siguen pendientes.

No se modificó código Python, firmware, protocolo KVT ni hardware por esta recuperación.

## Actualización posterior — proyecto descargado y enlaces comprobados

Las siguientes capturas del usuario actualizan el estado anterior de D7 y completan la comprobación de los enlaces de grupo del proyecto ETS:

- D4 en ETS: objeto 31, CH4 Switching OnOff, asociado a 0/0/2; objeto 33, CH4 Switching Feedback, asociado a 0/0/3; ambos de 1 bit.
- D7 en ETS: objeto 1 de CH1 conserva 0/0/1. Los objetos 11 (CH2 OnOff) y 12 (CH2 Info OnOff) no tienen dirección de grupo asignada.
- Tras informar el usuario que descargó todo a los dispositivos del proyecto, la tabla de KNX Virtual muestra v1.0 y Loaded para D4 (1.0.1), D7 (1.0.2), D0 (1.0.3), D2 (1.0.4) y D20 (1.0.255).
- Otros dispositivos de la tabla siguen Unloaded. No forman parte de esta comprobación del banco en S2.

![Objetos de grupo de D4](ets-d4-grupos.png)

![CH2 de D7 sin direcciones de grupo](ets-d7-grupos.png)

![Dispositivos del proyecto Loaded](dispositivos-loaded.png)

Resultado: recuperación de dirección/aplicación visible para los cuatro dispositivos del proyecto y configuración de grupos del banco comprobada en ETS. Quedan pendientes la conexión del adaptador Python, RX ON/OFF, TX_REQ/TX_CON, Tracer y comportamiento visual de D4/D7. Estas capturas no prueban tráfico ni ejecución de UART/STM32/DALI.

Próximo paso: cerrar ETS, mantener KNX Virtual abierto e iniciar knx_transceiver_rx_test.py con captura de consola. Comprobar conexión e IA antes de accionar D4 CH4. No se ejecutaron scripts Python ni nuevas pruebas automatizadas durante este registro documental.
