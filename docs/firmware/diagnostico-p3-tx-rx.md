# Diagnóstico físico P3: TX y RX del lado MCU

Preparado 12/11/2026 para el compañero encargado del osciloscopio. **No ejecutado ni validado por redactar esta guía.** Usuario confirma osciloscopio **Tektronix TBS1042**; modelo/cantidad/atenuación real de sondas aún no confirmados. Ahora solicita realizar la medición, superando la preferencia previa de dejarla al compañero. Ajustar menús y límites a sus manuales.

## Estado que motiva esta medición

OFF a 0 sin efecto ni readback, verify0 sin respuesta y consulta broadcast p3_probe (0xFF91) silenciosa tanto con LED como en la comparación posterior sin LED. En ambos probes: una solicitud, 55 ms, cero flancos capturados y errores DMA/RX=0. Un intento anterior de scan abortó con BAD_REPLY; conservar historia. Corto no confirmado. En la última reproducción OFF con mediciones completas: J6=18 V, PA8 ODR/IDR=1/1, PB10=0 al detenerse; eso acredita reposo puntual, no transmisión válida. La comparación sin LED no incluyó nueva tensión J6.

No cambiar direcciones, firmware, DIP ni tolerancias para hacer pasar la prueba. Ver [evidencia sin LED](../../tests/results/p3-probe-02-no-led-silent-20261112.json) y [guía P3](banco-p3.md). El último ELF local preparado es P3_Debug/smarthouse_bridge_p3.elf, SHA-256 98cdc74e208c14c09ebd3e613aab00de7a0331fcc065f7ccf6c3d5cb73f3e38c; no se recibió comparación matched del usuario para atribuirla como medida.

## Conexiones y dominios

Preparar sondas con todas las alimentaciones retiradas y puntas fijadas sin riesgo de tocar pines vecinos. En esta captura usar solo lado MCU, referencia TP6:

| Canal | Punta | Referencia | Señal nominal |
|---|---|---|---|
| CH1 | TP7 / PA8 | TP6 / GND MCU | TX; reposo alto, bajo activa transmisión |
| CH2 | TP8 / PB10 | TP6 / GND MCU | RX invertido; reposo bajo si bus alto |

Ambas referencias van al **mismo GND MCU**. No conectar pinzas de masa a J6, DALI_B, GND_DALI, salida LED o red. No puentear el limitador ni retirar la tierra de protección del osciloscopio. El bus y su fuente tienen un dominio distinto: esta prueba no mide directamente DA. Revisar aislamiento y método antes de cualquier medición posterior allí. [Esquemáticos](../hardware/lectura-esquematicos.md), [Tektronix: masas y sondas](https://www.tek.com/en/documents/whitepaper/abcs-probes-primer).

Conservar montaje de un único LCM, DIP 350 mA, LED desconectado para comparación, Vo+/Vo− separados y protegidos. Alimentación MCU según banco vigente; no añadir fuentes en paralelo. Energizar MCU y comprobar P3 inicializado/pausado antes del bus y driver. J6 se mide con multímetro **entre ambos bornes**, no con pinza de masa del scope.

## Ajuste inicial propuesto y captura única

- Sondas ×10 y canales configurados con la misma atenuación; acoplamiento DC, entrada de alta impedancia.
- Escala inicial 1 V/div referida a la punta; señales lógicas nominales de 0–3,3 V. Ajustar posición para separar trazas.
- Tiempo 5 ms/div, captura total aproximadamente 50 ms, pretrigger 10 %; en TBS1042 el registro es de 2500 puntos: no exigir 1 MS/s a esta escala. Guardar tasa efectiva indicada; la vista amplia no caracteriza flancos rápidos.
- Trigger CH1 por flanco descendente, umbral aproximado 1,5 V, modo Single. No usar un auto-trigger como prueba de que hubo transmisión.
- Armar Single y ejecutar **una sola** macro p3_probe. No F8/Suspend durante la operación; esperar el hook terminal. Si no dispara, conservar ese hecho y comprobar conexión/configuración de trigger antes de inferir ausencia de TX. No dejar un tren continuo de pruebas.

Guardar captura completa con escalas, modelo, canales/atenuación y una ampliación de los semibits. Guardar CSV si existe. Anotar tensión J6 antes/después y estado de alimentaciones. Copiar:

```gdb
p3_status
p edge_count
p overrun
p captured
```

No resetear, regrabar ni enviar otra orden antes de guardar. Al terminar, apagar driver y fuente del bus; mantener MCU solo si hace falta leer evidencia, después apagarla antes de manipular sondas/cables.

## Expectativas nominales, no mediciones

- CH1 debe mostrar una única trama para 0xFF91 y volver a alto. Semibit configurado 417 µs; algunos intervalos entre flancos duran dos semibits. Hay start, 16 bits y stop; el vector tiene 38 semibits y se completa en el orden de 16 ms. Ver p3_protocol.c/p3_target.c para codificación exacta.
- CH2 debería reflejar la actividad del bus, invertida respecto de su nivel lógico; durante la solicitud puede aparecer eco de TX. El firmware descarta ese eco y abre captura **después** de la trama forward. Por eso edge_count=0 no prueba que PB10 nunca haya cambiado durante TX.
- Una respuesta a presencia debería ser un byte 0xFF separado de la solicitud. Registrar su inicio y semibits. El receptor de banco usa envolvente inicial 1–11 ms respecto de su referencia forward_end y ventana de 24 ms; son condiciones de código, no certificación IEC ni motivo para fabricar flancos ausentes.

## Cómo orientar el siguiente paso

| Observación real | Qué revisar después |
|---|---|
| Sin trama CH1, una vez verificado trigger/punta | GPIO/temporizador/DMA/configuración/imagen; contador frames no demuestra salida física |
| CH1 transmite, CH2 no refleja la solicitud | Cadena TX al bus, alimentación del bus o camino RX; los dos canales MCU no distinguen por sí solos cuál |
| CH1 y eco CH2 presentes, sin backward | Comprobar forma y tiempos forward, conexión/entrada/alimentación del LCM y luego respuesta física; no asumir daño |
| CH2 muestra backward pero mailbox no lo captura/decodifica | Ventana, ISR, polarity/timestamps y forma/timing medidos; conservar traza antes de modificar |
| Cualquier señal queda sostenida en estado activo o cae alimentación | Interrumpir ensayo y revisar esa condición; no insistir con scans/assign |

No declarar una causa solo por esta tabla; conservar incertidumbre y elegir la siguiente medida a partir de la captura real. Sin oscilograma actual, iluminación y enlace del banco actual siguen sin aprobar.

## Ajuste concreto del Tektronix TBS1042

Manual oficial consultado: [TBS1000, 077-0760-00](https://download.tek.com/manual/TBS1000-Oscilloscope-User-Manual.pdf), apartados Probe Attenuation, Acquire, Horizontal y Trigger Controls. El TBS1042 es de dos canales, con registro de 2500 muestras. En vista de 50 ms, el cálculo orientativo es unos 20 µs por punto; comprobar tasa real del instrumento. Es suficiente para localizar el paquete, no para certificar tiempos de subida/caída. No cambiar a un osciloscopio de más memoria por inferencia.

1. Con driver/fuente/MCU apagados, CH1 a TP7, CH2 a TP8; ambas pinzas exclusivamente TP6. Si solo hay una sonda, comenzar por CH1 y registrar que RX no se midió simultáneamente. No unir tierras de otros dominios. Mantener LED fuera y salidas protegidas.
2. Para cada canal activo, botón 1 o 2, Coupling=DC, Probe → Voltage → Attenuation=10X **si la sonda física es ×10**; poner su selector en ×10 si existe. Las sondas fijas se configuran por el factor impreso, sin asumirlo. No energizar para ajustar una pinza suelta.
3. VOLTS/DIV de cada canal: 1 V/div referida a la punta. Usar POSITION vertical para separar las trazas. SEC/DIV: 5 ms/div. Horizontal POSITION: marca de trigger cerca de la primera división desde la izquierda para conservar unos 40–45 ms posteriores.
4. ACQUIRE → Sample. TRIG MENU → Type=Edge, Source=CH1, Slope=Falling, Mode=Normal, Coupling=DC. Ajustar TRIGGER LEVEL a unos 1,5 V.
5. Alimentar/inicializar MCU, comprobar P3 pausado en reposo y después alimentar bus y único driver. Para ver niveles en reposo sin flancos, usar temporalmente Mode=Auto y adquisición en RUN; volver después a Mode=Normal antes de SINGLE. Sin transmitir todavía, CH1 debería estar nominalmente a 3,3 V y CH2 cerca de 0 V si el bus está alto. No usar esos niveles nominales como medición sin leer la escala.
6. Pulsar SINGLE y ejecutar p3_probe una sola vez desde GDB. El instrumento debe disparar al primer flanco de TX y detenerse tras la captura. No usar FORCE TRIG para simular una captura válida ni AUTOSET como comprobación del paquete aislado. No pausar CPU durante la operación.
7. Guardar foto completa con escalas, trigger y ambas trazas, junto con p3_status y captura. Después puede ampliarse el registro detenido para ver medios bits, conservando antes la vista completa; ampliarlo no añade resolución temporal a las muestras existentes.

Estos ajustes están preparados; aún no se informó conexión de sondas, captura ni resultado físico del osciloscopio. Verificar cantidad/atenuación de sondas antes de atribuir voltajes.

## Seguimiento con un solo canal: TP7 observado, TP8 pendiente

12/11: usuario confirma captura CH1 en TP7. [Foto TX](../../tests/results/p3-scope-20261112/tp7-ch1-01.jpeg) y [registro](../../tests/results/p3-scope-20261112/tp7-ch1-01.json): pulsos y retorno alto visibles; sin aceptación todavía de atenuación absoluta, bits o tiempos precisos. La foto usa 2,5 ms/div. No hay traza RX simultánea.

Para captura secuencial, apagar las alimentaciones antes de mover punta de TP7 a **TP8**, manteniendo referencia exclusivamente TP6. Reusar **CH1**, 1 V/div con atenuación coincidente, **5 ms/div**, trigger **CH1/Edge/Rising**, ~1,5 V y T cerca del borde izquierdo. RX es invertido: reposo bajo; el primer nivel bajo del bus debería producir subida en RX. Armar SINGLE después de inicializar P3 y energizar bus/driver; ejecutar una sola p3_probe. Guardar foto y estado antes de otra operación. El eco de TX no es respuesta del driver; buscar actividad separada después de la solicitud. Si RX no dispara, comprobar ajustes/punta y registrar la ausencia sin forzar trigger. No conectar la masa al bus para conseguir una señal.

## Condición de seguridad informada después de las primeras capturas

12/11: usuario informa ausencia de señal TP8, sin foto/configuración detallada, y confirma **tomacorriente sin tierra de protección**. Suspender uso de este TBS1042 hasta corregir esa alimentación con PE verificada/cable correcto; no es un instrumento de entradas aisladas por carecer de PE. No emplear pinza a placa como reemplazo de PE ni usarlo flotante para medir DALI. Ver manual oficial General Safety Summary y Safety Class. La foto TP7 se conserva como observación con esta limitación del montaje; no habilita nuevas mediciones energizadas. Al retomar con instrumental correctamente alimentado, diferenciar RX plano de Single esperando trigger y revisar punta/masa/atenuación antes de atribuir falla a un componente.

## Medir el diferencial del bus: opciones pendientes de revisar

El bus puede medirse; la limitación actual es el método/equipo y la toma sin PE confirmada. Con TBS1042 correctamente conectado a PE, una sonda diferencial con rangos de modo común/diferencial y categoría adecuados es una opción de un canal. Otra posibilidad es pseudo-diferencial de dos sondas/resta, según [FAQ oficial Tektronix](https://www.tek.com/tw/support/faqs/how-can-i-make-differential-measurement-passive-probes), después de verificar referencias/aislamiento de la fuente de 24 V, driver y resto de conexiones. Esa resta no proporciona aislamiento. Aún no se autoriza un punto de masa del dominio DALI por inferencia: DALI_B es retorno a través del limitador y no equivale a GND_DALI.

[Nota Tektronix sobre medidas flotantes](https://download.tek.com/document/51W_10640_1.pdf): usar el scope sin PE no lo convierte en instrumento de entrada aislada; no anular su protección ni alimentar el scope mediante aislamiento como sustituto de una sonda adecuada. Repetición histórica de la práctica no verifica ese método. Marca/modelo de fuente 24 V y segunda sonda se solicitaron y siguen pendientes. La especificación de withstand entre DA y entrada en la ficha LCM no acredita por sí sola referencia a tierra/SELV de todo el montaje.

## Hipótesis de aisladores y captura directa sin resultado

12/11: usuario informa medición punta/pinza entre bornes del bus, sin captura de señal, y sospecha aisladores quemados. Se conserva como hipótesis: faltan borne de referencia, PE, factor de sonda, escala/coupling, estado de trigger, tensión/polaridad y pruebas U3/U4. Un trigger de lógica a 1,5 V puede no disparar con la forma real de bus; no concluir ausencia de modulación si Single sigue esperando. Tampoco inferir montaje seguro de que el instrumento continúe encendido. No repetir esa conexión antes de revisar método/fuente/referencias. TX U3 y RX U4 no se declaran ambos averiados por el silencio de la cadena. [Registro de la observación](../../tests/results/p3-scope-20261112/suspected-isolator-direct-bus-attempt.json).
