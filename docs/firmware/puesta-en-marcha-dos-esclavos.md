# Cuando lleguen los dos esclavos DALI

Los dos esclavos ya están disponibles; todavía no se conectaron porque falta
resolver la disipación de los LED. Hay un [target integrado compilado](target-v1.md),
sin HIL y con configuración inicialmente inhibida. El wire READY/ERROR sigue
pendiente por decisión del usuario. Terminar las verificaciones de
[continuación](continuacion-v1.md) antes de operación completa. Esta guía no es un
procedimiento de instalación de 220 V.

## Información que conviene guardar ahora

Por cada driver: fabricante/modelo, foto de etiqueta, manual, tipo DALI, lámpara
compatible, dirección corta comisionada y configuración MIN/MAX/fade. Registrar
qué driver corresponde a SLAVE_1 y SLAVE_2; esos IDs internos no son sus direcciones.
V1 no implementa commissioning: realizarlo previamente con una herramienta apta,
documentar el resultado y exigir direcciones distintas entre 0 y 63.

## Antes de conectar el bus

Seguir la [lectura de esquemáticos](../hardware/lectura-esquematicos.md) y el
[procedimiento T-DALI-01](../../tests/procedures/T-DALI-01.md), con identificación
del montaje real. La carrier ya incluye una fuente/limitador DALI; no conectar
otra fuente de bus por inferencia. J4 recibe la alimentación externa de 24 V del
dominio DALI; J6 expone DALI_A/B. No confundir esos bornes con alimentación de red.

J5 solo alimenta la MCU. Para datos PC/STM32 hace falta UART lógica 3,3 V:
J7 lleva RX y masa MCU; el retorno PA2 no está cableado funcionalmente en la
carrier. Resolver B6 con montaje identificado antes de declarar enlace bidireccional.
Registrar JP7 y evitar poner fuentes de 5 V en paralelo. Medir reposo y polaridades
antes del primer forward; el antiguo PWM continuo no sirve para esa prueba.

## Completar configuración y firmware

1. Copiar la plantilla de configuración del núcleo a una configuración de placa
   revisada. Habilitar únicamente canales con dirección corta real confirmada.
2. Completar tabla KNX: CMD_ONOFF, CMD_BRIGHTNESS, STATE_ONOFF,
   STATE_BRIGHTNESS, ONOFF_VALID, BRIGHTNESS_VALID y FAULT para cada equipo.
   Configurar IA de retorno coincidente con el túnel. No copiar las GAs sintéticas
   de los tests ni extender el banco histórico de un canal por suposición.
3. Medir extremos ADC y sentido del reóstato. No usar límites 0/4095 como
   calibración del montaje sin comprobarlos. Registrar posiciones de jumpers.
4. Seleccionar perfil DALI y validar tiempos, fade y niveles iniciales 170/220/254
   con los equipos reales. Esos niveles no significan 20/60/100 % de luz medida.
5. Compilar con `python tools/build_firmware_v1.py`, revisar mapa/configuración y
   realizar revisión antes de grabar por SWD conforme al procedimiento de banco.
   `build_firmware.py` produce PWM; `--synthetic` es solo enlace/memoria y nunca
   debe programarse. No habilitar LED sin disipación ni abrir KNX saltando B1.

## Primera campaña y uso esperado

Empezar con un canal configurado y luego repetir con dos. Al arrancar, ambos
deseados son OFF; se ejecutan los intentos INIT_OFF. READY significa fin de esa
inicialización, no que el apagado haya sido observado ni que el bus esté sano.
Abrir la compuerta KNX solo tras consultar READY vigente con el contrato acordado.

| Acción | Comportamiento esperado |
|---|---|
| Cambiar cualquiera de los interruptores | Un toggle del último deseado de su equipo |
| Orden KNX ON/OFF | Cambia solo ese equipo y conserva su brillo |
| Brillo KNX 1–100 % | Selecciona LOW/MED/HIGH; no enciende si estaba OFF |
| Mover POT tras brillo KNX | Recupera el brillo de ambos equipos para control físico |
| Leer estado por KNX | Consulta física y Response válido o diagnóstico de invalidez |
| Esclavo desconectado | Fallo acotado; el otro sigue siendo atendido |
| Reconectar PC | Consulta nueva de sesión; no reproduce órdenes antiguas |

Probar niveles 20/21 y 60/61 %, rebote, órdenes rápidas, silencio y respuestas
contradictorias. El feedback de brillo representa **equivalente de banda observada**:
0, 20, 60 o 100 %. No refleja la consigna exacta ni una medición fotométrica.
Un estado inválido no equivale a OFF. Preservar flags de validez separados.

Completar la matriz A01–A28 del documento V1 con commit/ELF, configuración, capturas
y resultado por caso. Sin esa evidencia no declarar integración física terminada.
