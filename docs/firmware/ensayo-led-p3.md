# Ensayo breve de LED con el banco P3

Procedimiento iniciado el12/11/2026 y actualizado para ambos drivers. A=0 y B=1 se verificaron en el bus compartido. El usuario confirmó ON/OFF por comandos y el control de ambos switches. La coincidencia exacta de nivel y la aceptación térmica siguen pendientes. El pulso al máximo está implementado y compilado, con verificación física pendiente. Los registros históricos conservan el montaje de cada tanda.

## Montaje

- Vo+ del driver al + del LED y Vo− al −. Un LED por driver. ST-Link alimenta solamente la MCU; el bus usa la fuente 24 V y el driver su propia entrada de red.
- Conservar aislamiento y alimentación del [banco P3](banco-p3.md). Cambiar conexiones o DIP solo desenergizado. No conectar el segundo driver ni ejecutar assign en esta tanda.
- Montaje informado: chapa 20×20 cm, 3,1/3,6 mm según unidad, TIM y separación 25 mm de la tabla. Todavía sin aceptación térmica para operación sostenida.
- El LED puede encender al energizar el LCM según su configuración anterior. Estas órdenes no cambian POWER ON LEVEL ni SYSTEM FAILURE LEVEL. Tener accesible el corte de alimentación del driver y no mirar directamente al COB.

## Cargar en CubeIDE

1. Con driver y fuente del bus apagados, refrescar Software/firmware/stm32, proyecto smarthouse_bridge, y seleccionar **P3_Debug**. Hacer Clean/Build. Debug/Release siguen siendo el PWM original.
2. Usar **GDB Hardware Debugging / smarthouse_bridge P3 OpenOCD** y un solo servidor externo. Cargar **P3_Debug/smarthouse_bridge_p3.elf**; exigir matched para .isr_vector y .text.
3. Desde Reset_Handler/SystemInit: F8 una vez, esperar un segundo, pausar y ejecutar p3_status. Esperado state=1, command=0, clock_hz=8000000 y errores=0. p3_light_status debe mostrar version=1 de la extensión de iluminación.
4. Si faltan macros, desde Software/firmware/stm32 ejecutar source ../bench/p3/p3.gdb. También se necesita el ELF nuevo: el anterior no tiene iluminación.
5. Energizar fuente del bus y luego driver, esperar estabilización. Las macros reanudan y paran solas; no F8 ni Suspend durante la operación.

## Primera secuencia

Ejecutar primero, sin encender deliberadamente:

```gdb
p3_off0
p3_status
p3_light_status
```

Debe apagar el LED e informar DONE/OK (state=3/result=1), off_level=0 y off_attempted=1. QUERY ACTUAL LEVEL con byte cero es respuesta válida; silencio se conserva como 0x100. Registrar salida y observación visual. Si falla, guardar evidencia y no pasar al pulso.

Después:

```gdb
p3_on0
p3_status
p3_light_status
```

Solicita **código DALI 160** durante unos dos segundos, consulta el nivel y manda OFF al finalizar. Debe verse luz breve y luego apagado. Comprueba OFF antes del pulso y vuelve a comprobarlo al final. Esperado requested=160, observed=expected, off_level=0, off_attempted=2 y DONE/OK. La duración configurada es 2000 ms más intercambios y guardas; no es medición externa. observed conserva el readback del pulso aunque last_rx termine en cero por la consulta final.

Revisada esa primera evidencia, pueden hacerse pulsos separados con p3_level0 180 y p3_level0 200. Leer ambos estados y observar luz/apagado después de **cada** macro. No ejecutar toda la tanda antes de revisar resultados.

## Pulso dirigido a B con ambos drivers en el bus

Esta extensión usa las direcciones verificadas A=0 y B=1. Recompilar y cargar P3_Debug, comprobar .text matched y usar el p3.gdb actualizado. Véase la [verificación de ambas direcciones](../../tests/results/p3-two-drivers-verify-20261116.json).

1. Dejar A apagado. Con ambos conectados, ejecutar p3_off1. Tras la parada, leer p3_status y p3_light_status. Observar que B se apague y comprobar off_level=0.
2. Ejecutar p3_on1. B debe encender brevemente y apagarse. A debe permanecer apagado durante toda la operación. Dejar correr hasta la parada automática.
3. Leer p3_status y p3_light_status. Registrar lo observado en ambos LED, el nivel informado durante el pulso y off_level. La comparación exacta puede devolver VERIFY_FAILED si observed difiere de expected. Esto se registra junto con lo observado físicamente.
4. Para elegir otro nivel, usar p3_level1 N con un código entero de 1 a 200. p3_on1 equivale a p3_level1 160.

El OFF usa 0x0300, el nivel directo 0x02NN y las consultas a B usan 0x03 como byte alto. La maniobra incluye OFF comprobado antes y después del pulso. Si una trama falla, el intento de apagado también se dirige a B.

## Pulso al máximo configurado

Cargar el P3_Debug recompilado y el p3.gdb actualizado. Ejecutar **p3_max0** para A o **p3_max1** para B. La rutina consulta el máximo del equipo seleccionado, comprueba OFF previo y envía RECALL MAX LEVEL por dirección individual. Esta orden aplica el máximo sin la rampa de DAPC. Tras dos segundos comprueba el nivel y envía OFF al mismo driver. Consultar p3_status y p3_light_status tras la parada automática.

En A, p3_diagnose0 informó maximum=254 y actual_level=254. Con esa configuración, p3_max0 debe informar requested=expected=254. Para B se usa el máximo que responda a su propia consulta. Los comandos p3_level0 y p3_level1 mantienen su tope de 200. [Referencia DALI de Tridonic](https://resources.tridonic.com/PDB/Ressource/Web_TR/brochures/es/DALI-manual.pdf).

## Semántica y límites

- p3_on0 equivale a p3_level0 160. Se aceptan enteros **1–200**, códigos DALI, no porcentajes. OFF a 0 es 0x0100 y DAPC a 0 es 0x00LL; no se usa broadcast.
- Se consulta presencia 0x0191, MIN LEVEL 0x01A2 y MAX LEVEL 0x01A1 antes del pulso. expected limita requested al rango informado. min=0, max=255, min>max o min>200 rechazan el pulso. No se escribe configuración persistente para forzar otro rango.
- El LCM-40DA especifica primer escalón de regulación del 6 %. Varios códigos bajos pueden dar el mismo mínimo. Código 128 no significa 50 %: la curva DALI es logarítmica.
- QUERY ACTUAL LEVEL 0x01A0 compara el nivel informado con expected tras dos segundos y con cero tras OFF. Un fade previo lento puede impedir coincidencia dentro de esa ventana: registrar el fallo sin reconfigurar fade automáticamente.
- **DONE/OK acredita comunicación y readback**, no luz, corriente, potencia ni temperatura. Anotar por separado el encendido/apagado observado. Aquí no se consultan fallas de lámpara.
- g_p3_light contiene version, requested, minimum, maximum, expected, observed, off_level y off_attempted. Conserva la última operación de iluminación; scan/verify no lo actualizan. g_p3 conserva su ABI v1 de 88 bytes en 0x20000000.

## Fallos y apagado

Ante error se intenta OFF de limpieza y se conserva el primer error. off_attempted cuenta intentos; solo un readback cero confirma lo informado por el driver. Campos no observados quedan en 0x100.

**El apagado temporizado depende de que la CPU siga ejecutándose.** Pausa, reset, pérdida de bus o fallo pueden impedir OFF o disparar el nivel de respaldo del LCM. No es un enclavamiento de seguridad. Si no se apaga, cortar alimentación del driver sin tocar bornes. No desconectar el LED energizado ni usar pausa del debugger como corte de potencia.

## Registro

Por operación: fecha, hash ELF, driver/dirección, DIP, código, p3_status, p3_light_status y observación de luz/apagado. Temperaturas solo si se midieron, indicando punto/método; IR sobre aluminio brillante no acredita Ts/Tj. **Resultados físicos actuales: pendientes de salidas del usuario.**

Fuentes: [ficha oficial LCM-40DA](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF), [comandos DALI de Microchip](https://onlinedocs.microchip.com/oxy/GUID-0CDBB4BA-5972-4F58-98B2-3F0408F3E10B-en-US-1/GUID-DA5EBBA5-6A56-4135-AF78-FB1F780EF475.html), [resultado previo sin LED](../../tests/results/P3-UN-DRIVER-20261111.md).

## Diagnóstico de silencio — p3_probe

Actualización del 12/11: OFF y presencia en 0 no recibieron respuesta; el último verify0 terminó con cero flancos capturados. En otra reproducción se midió J6=18 V y PA8 ODR/IDR=1/1, PB10=0 después del comando. Un corto no está confirmado. No se declara que la dirección haya cambiado ni que el PHY esté validado.

Se incorpora **p3_probe**, una sola QUERY CONTROL GEAR PRESENT broadcast 0xFF91. Solo se usa con **un driver físico** en el bus. No cambia dirección ni niveles de luz, no inicia commissioning y no escribe parámetros. Permite consultar presencia aunque la dirección corta sea distinta o no esté asignada; no determina cuál es esa dirección. No usar como contador ni detector de colisiones con varios equipos.

Necesita recompilar/cargar el nuevo **P3_Debug/smarthouse_bridge_p3.elf**, con driver/fuente del bus apagados durante la carga, matched y arranque normal. El ELF anterior no admite operación 8 y la rechaza como BAD_COMMAND; cargar solo macros no alcanza. ABI del mailbox v1 no cambia.

Con P3 inicializado/pausado y bus/único driver alimentados, comprobar nivel de reposo y ejecutar:

```gdb
p3_probe
p3_status
p edge_count
p overrun
p captured
```

Esperar parada automática sin F8/Suspend. Éxito esperado: DONE/OK, frames=1, answers=1 y last_rx=255; solo demuestra respuesta válida del único equipo a broadcast. Silencio: FAILED/NO_REPLY, last_rx=256; captura sin flancos no distingue TX ausente, driver que no recibe o camino RX sin señal. Respuesta inválida conserva BAD_REPLY. Si no responde, no reasignar ni repetir barridos por intuición: revisar TX/RX físicamente con el compañero según esquema/método de instrumentación, que siguen pendientes.

Copiar evidencia antes de reset/otra orden y apagar driver/fuente del bus después de recogerla. La prueba nueva sigue pendiente de resultado físico; no habilita todavía ON ni aceptación térmica.

### Resultado y siguiente comparación (12/11)

El usuario probó p3_probe: NO_REPLY, una solicitud y cero flancos RX; no demuestra daño ni causa raíz. Prefiere ahora repetir sin LED, manteniendo DIP 350 mA, DA y firmware. Desconectar carga solo con driver desenergizado y salida descargada; no unir Vo+/Vo− y dejarlos protegidos. Mantener revisión de aislamiento/alimentación. Ensayo breve de consulta, sin ON/assign ni hot-plug. Registrar p3_probe/status/captura/J6 para ambos montajes; si reaparece respuesta, describir diferencia asociada a carga sin adjudicar causa por inferencia. Osciloscopio sigue reservado al compañero si hace falta aislar TX/RX.

**Resultado posterior sin LED:** p3_probe también quedó NO_REPLY y sin flancos; no recuperó enlace. Ver [evidencia](../../tests/results/p3-probe-02-no-led-silent-20261112.json) y [siguiente captura TX/RX](diagnostico-p3-tx-rx.md), pendiente para el compañero. No cambiar código ni reasignar para suplir esa medición.

### Recuperación con otra placa (12/11)

Usuario informa reemplazo de la placa averiada y p3_probe ahora DONE/OK: 0xFF recibido, una respuesta y errores cero. [Registro](../../tests/results/p3-probe-03-replacement-board-ok-20261112.json). No identifica componente dañado ni revalida dirección 0. Continuar con verify0, después OFF/readback y confirmar si el LED se reconectó antes de un pulso. No se trasladan supuestas mediciones «perfectas» a valores/capturas no aportados. No se modifica firmware para explicar este cambio de hardware.

### Primer pulso con luz observada: 160 solicitado / 159 informado

12/11: usuario pudo apagar/prender LED; p3_on0 terminó apagado tras unos segundos. Eso corresponde a su temporización de 2000 ms y OFF final. Estado tuvo seis respuestas y errores cero, pero VERIFY_FAILED por observed=159 con expected=160; off_level=0. [Evidencia completa](../../tests/results/p3-led-pulse160-observed159-20261112.json). No confundir autoapagado deliberado con protección del driver. La discrepancia de un código no se acepta silenciosamente: próximo pulso propuesto 180 para comparar, sin tocar fade ni ampliar tolerancia. Actuación visual y apagado final observados no equivalen a operación sostenida/aceptación térmica ni lectura exacta aprobada.

### Pulso 180 y clasificación funcional

El siguiente p3_level0 180 informa observed=176, requested/expected=180, seis respuestas, errores cero y OFF final=0. Usuario confirma que los comandos funcionan. [Evidencia](../../tests/results/p3-led-pulse180-observed176-20261112.json). El desfase es cuatro códigos; no justifica aceptar ±1. ON/OFF observado se distingue del chequeo exacto de dimming a tiempo fijo. Antes de cambiar la tolerancia o fade, consultar su configuración/estado y evolución temporal con diagnóstico apropiado. No se afirma todavía transición inconclusa ni cuantización como causa comprobada.
