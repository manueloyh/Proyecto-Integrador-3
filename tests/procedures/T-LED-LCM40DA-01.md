# T-LED-LCM40DA-01 — Primera campaña física STM32/DALI/LED

Revisión H: 2026-11-11. Estado: P1/P2 informadas como realizadas por el usuario; P3 funcional aprobada para un LCM en scan, negativo/recuperación y asignación 0→1→0 con retención en los cortes informados. Segundo equipo y medición con osciloscopio pendientes; ver tests/results/P3-UN-DRIVER-20261111.md. Campaña sin aceptación térmica ni eléctrica integral. No es un procedimiento de instalación de red de alimentación ni una autorización de potencia continua.

## 1. Material y observaciones aportadas

- Dos LED Edison, denominación comercial EPSXHRBF / EPSX-HRBF. El usuario confirmó **24 W** y mantiene los datos de 700 mA/~35 V; la mención de 35 W de la descripción inicial queda corregida. CCT/CRI no condicionan esta campaña eléctrica; falta la hoja térmica y código de pedido completo del lote.
- Ambos drivers están etiquetados LCM-40DA, no DA2. A fue verificado y queda en dirección 0 después del ensayo 0→1→0; B todavía no verificado. No asumir dirección 1 para B ni ausencia de dirección sin scan.
- Fuente externa de 24 V para el dominio del bus del proyecto.
- Una chapa por LED de 20 × 20 cm, espesores aportados 3,1 y 3,6 mm. Pasta térmica y tornillos; separación confirmada **25 mm** entre chapa y tabla. Corrige los 2 mm iniciales. Registrar orientación y ventilación; son datos aportados, no mediciones independientes del asistente.
- Instrumentos: multímetro, osciloscopio y pistola IR. El usuario cree que el multímetro no admite termocupla: se considera medición de contacto no disponible hasta verificarlo. Modelos, emisividad, distancia/punto IR y tipo de sondas del osciloscopio pendientes de registrar.

## 2. Compatibilidad y límites documentales

PDF aportado: LCM-40DA-SPEC.PDF, ocho páginas, revisión impresa 2026-02-09, revisado por texto y render de tablas/esquema de dimming. [Ficha oficial](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF).

A 700 mA el driver especifica salida de corriente constante 2–57 V, potencia nominal 42 W y tolerancia de corriente ±5 %. Por los valores aportados, 35 V × 0,7 A ≈ 24,5 W eléctricos por LED: compatibilidad eléctrica nominal con el LED de 24 W confirmado; no es potencia ni corriente medidas. La etiqueta de 40 W del driver no obliga al LED a consumir 40 W. Cada LED usa su propio driver; no compartir una salida entre los dos por suposición.

DIP 700 mA: 1/2/3/6 ON, 4/5 OFF. DIP 350 mA: todos OFF. Revisar numeración/orientación física y cambiar con alimentación retirada. Para primer encendido térmico se propone corriente reducida de 350 mA, sujeta al LED confirmado. A esa selección la salida en vacío puede alcanzar 110 V; a 700 mA, 65 V. No considerar la salida inocua por el único hecho de alimentar un LED de unos 35 V; conexiones realizadas sin energía y sin hot-plug de carga.

El nivel de dimming de fábrica es 100 %; no suponer que INIT_OFF de la STM32 impide todo encendido previo del driver. La ficha indica mínimo DALI de 6 %: un nivel bajo no garantiza salida arbitrariamente próxima a cero. OFF es una orden aparte. Los niveles de diseño 170/220/254 no equivalen a porcentajes lineales de corriente/luz.

La ficha incluye NTC de compensación; no es una protección ya instalada en el LED. La protección térmica del driver tampoco certifica la temperatura del COB. Si después se añade NTC, estudiar su efecto sobre el dimming antes de usarlo en un ensayo de regulación.

La [hoja Edison EdiPower II HR v2, 2013, copia de referencia](https://triatron.ru/image/catalog/elements/pdf/049738.pdf) distingue variantes de 24/35 W y define un punto TP/Ts. No se ha demostrado que corresponda al código exacto instalado; no importar automáticamente sus máximos como límites del lote actual.

## 3. Montaje térmico y medición

Atornillar en los puntos/holder previstos, con contacto plano, sin rebabas y capa fina uniforme de TIM. No perforar el COB ni cargar el fósforo/lente. Evitar que pasta o tornillos contacten pads eléctricos; la pasta no se presume aislante. El torque y holder proceden del fabricante del LED.

La separación corregida de 25 mm deja un canal de aire mucho mayor que 2 mm y es un punto de partida de montaje a ensayar. No certifica operación continua por sí sola: registrar orientación, entradas/salidas de aire y temperatura de la tabla. Preferir montaje abierto, idealmente vertical, sin bloquear el espacio posterior y con separadores adecuados a temperatura. Validar por medición el conjunto realmente montado. El mayor espesor ayuda a repartir calor/inercia, pero no demuestra resistencia térmica al ambiente ni Tj.

Con pistola IR, aluminio brillante puede reflejar el entorno y dar lectura falsa. Usar una pequeña zona mate de emisividad conocida, material apto para la temperatura y montaje realizado sin energía, sobre la chapa junto al LED, no encima del COB o conexiones. Respetar distancia/punto del instrumento: el láser no define el diámetro medido. Esa lectura caracteriza la chapa; no demuestra Tj ni necesariamente Ts del LED. [Guía de Fluke](https://www.fluke.com/en-us/learn/blog/temperature/how-to-get-great-results-with-an-infrared-thermometer).

Para aceptar potencia continua hace falta identificar y medir el punto térmico del COB con resolución adecuada, preferentemente termocupla de contacto, y fijar un límite de ensayo con margen frente a su datasheet. No usar los 90 °C de Tcase del LCM como límite del LED. Definir límite/criterio de parada antes de energizar; detener ante calentamiento fuera de presupuesto, olor, decoloración, fallo de control o lectura térmica no fiable. No determinar temperatura tocando el conjunto o mirando directamente el COB encendido.

## 4. Alimentación y osciloscopio

- La fuente de 24 V alimenta J4 del circuito fuente/limitador DALI del proyecto; J6 es el bus. No aplicar 24 V directamente a DA+/DA− ni a PA8/PB10, al LED o a la entrada del LCM.
- Los LCM son AC/DC alimentados según su etiqueta/manual. Red, LED y DALI son circuitos distintos. El montaje de red corresponde a personal competente, con bornes y partes activas protegidos; esta guía no describe su cableado.
- Usar DA+/DA− para el bus y verificar la bornera de la versión DA. No confundirla con PUSH, que es función del lado de red. No usar SYN si se quiere independencia entre drivers.
- GND MCU, GND_DALI y DALI_B se mantienen separados conforme al esquema. No llevar salida LED al GND de la MCU por inferencia.
- Osciloscopio convencional: observar PA8/PB10 respecto a GND MCU. Para el bus aislado, definir sonda diferencial/medición aislada adecuada; no poner una pinza de masa referenciada a tierra en DALI_B o el dominio de potencia sin revisar el camino que crea. No retirar tierra de protección del osciloscopio.

Referencia del proyecto: [lectura de esquemáticos](../../docs/hardware/lectura-esquematicos.md).

### Alternativas de alimentación y montaje ensayado

Usar una única fuente USB de 5 V para la Bluepill y ST-Link como programador SWD. Si se alimenta por J5 del carrier, el esquema lo identifica como Micro-USB y JP7 debe unir esa entrada al módulo; no añadir otra fuente al rail. Si se usa el USB del propio módulo Bluepill, abrir JP7 según el expediente y no alimentar J5 simultáneamente.

ST-Link: GND a GND MCU, SWDIO a PA13, SWCLK a PA14 y NRST opcional al reset del módulo. El pin VAPP/VTref, si el modelo lo tiene como entrada de referencia, se conecta al 3,3 V del target; no es una salida de alimentación. No unir una salida de potencia 3,3 V del programador al rail ya alimentado por USB. Usar el ST-Link como única fuente solo si su documentación confirma salida regulada, corriente disponible y conexión adecuadas; La foto posterior identifica una carcasa mini de diez pines: según su propia etiqueta, 2=SWDIO, 6=SWCLK, 3/4=GND, 7/8=3,3 V y 9/10=5 V. No trasladar el pinout de otro mini ni asumir capacidad de corriente. Con alimentación USB del target, dejar 7/8/9/10 sin conectar. La función de RST en esta unidad no se ha verificado; no hace falta conectarlo para la revisión inicial. No aplicar 5 V al pin 3V3.

Montaje P3 ensayado el 11/11: usuario sin cable USB-C, alimentación única MCU desde salida 3,3 V rotulada del ST-Link mini, con GND/SWDIO/SWCLK; J5 sin cable y JP7 abierto. Usuario midió TP5–TP6=3,3 V. No se caracterizó corriente máxima del adaptador; no unir otra fuente. Las alternativas USB siguientes no cambian ese registro.

USB aquí es alimentación: J5 no transporta datos USB. Los 24 V del dominio DALI y la alimentación de los drivers se mantienen separados. Registrar conector, JP7 y modelo ST-Link antes de programar. [Manual oficial ST-Link/V2, VAPP](https://www.st.com/content/ccc/resource/technical/document/user_manual/65/e0/44/72/9e/34/41/8d/DM00026748.pdf/files/DM00026748.pdf/jcr%3Acontent/translations/en.DM00026748.pdf).

## 5. Campaña definida por etapas

### Condiciones comunes y decisiones de ensayo

- Un identificador por conjunto: L1/chapa 3,1 mm/driver A y L2/chapa 3,6 mm/driver B. Confirmar esa asociación al montar; no comparar chapas cambiando orientación, LED o corriente simultáneamente.
- Comenzar con LED sin energía y DIP 350 mA para los primeros ensayos con luz. No empezar a 700 mA ni usar 900/1050 mA en esta campaña.
- Conexiones/DIP y cambios físicos con alimentación retirada y descarga verificada. No hot-plug de LED ni amperímetro en paralelo con la salida.
- Medición de corriente en serie, conexiones hechas sin energía y rango/fusible adecuados del multímetro. Considerar hasta 110 V en vacío a 350 mA; sin sonda pasiva del osciloscopio a la salida del driver.
- Guardar antes de grabar: revisión de placa, commit, SHA del ELF, configuración, alimentación/JP7 e instrumentos. No usar PWM continuo, ELF sintético o ejemplo con direcciones ficticias.
- El corte de energía de los drivers debe poder hacerse independientemente del software. Un halt del debugger puede dejar el LED en su último nivel: no pausar en ON; llevar OFF antes del breakpoint o retirar energía de potencia.
- No se definen máximos térmicos del LED a partir de su potencia. P4 es prueba funcional breve; P5 es la aceptación térmica separada.
- Los rangos marcados «internos de banco» son criterios de detección para esta campaña, no una declaración de certificación IEC o valores máximos de componentes.

### P0 — Inspección del montaje y separación de circuitos

**Estado:** pendiente de inspección, con materiales/dimensiones ya informados.

1. Verificar los 25 mm, ventilación detrás, superficie plana, fijaciones y ausencia de contacto eléctrico de pads/cables con la chapa. Registrar pasta, soporte y orientación.
2. Con todo apagado, revisar borneras, polaridad del LED, aislamiento de partes de red, DIP y esquema real de alimentación. Un multímetro no certifica aislamiento de alta tensión.
3. Etiquetar L1/A y L2/B; fotografiar LED, etiquetas, DIP, vista lateral del hueco y conjunto.
4. Preparar zonas mates medibles en chapa cerca del LED, borde de chapa y tabla trasera, con material compatible con temperatura y spot IR. No tapar el COB.

**Aceptación:** identificación y conexiones revisadas, 25 mm documentados, ningún conductor expuesto/confusión entre red/LED/DALI/MCU, corte accesible. Lo no identificado se registra pendiente, sin «aprobado térmico».
#### Preparación concreta de P0 con placa completa

El usuario confirmó placa completa armada y fuente disponible. Es un dato aportado; revisión física, fuente aislada y ausencia de defectos todavía no verificadas. Configuración propuesta: J5 del carrier como única entrada USB de 5 V, JP7 cerrado; USB del módulo desconectado. Confirmar conector físico y orientación del módulo antes de alimentar.

| Conexión según el esquema activo | Preparación / estado al finalizar P0 |
|---|---|
| ST-Link SWDIO (2 en su etiqueta) → PA13/IO; SWCLK (6) → PA14/CLK; GND (3 o 4) → GND MCU | Cablear sin energía; ST-Link fuera del USB. Sus salidas 3,3/5 V desconectadas |
| Fuente externa aislada 24 V: positivo → J4.2; negativo → J4.1/GND_DALI | Identificar y revisar sin energizar; no llevar 24 V a J6 |
| J6.1/DALI_A → DA+; J6.2/DALI_B → DA− de cada LCM | Etiquetar cables; mantener ambos LCM físicamente separados de J6 durante P1/P2; después P3 usa uno por vez |
| Driver A: +V/−V → ánodo/cátodo L1; driver B: +V/−V → ánodo/cátodo L2 | Un driver por LED, polaridad verificada, bornes protegidos y sin energía; no unir salidas |
| Entradas de red de LCM y fuente | Desenchufadas, protegidas; montaje y revisión por personal competente; nunca red en protoboard |
| J1/J2/J3 y J7 | Sin accesorios para P0/P1/P2; revisar más adelante entradas y UART |

Ambos LCM: DIP 1–6 OFF para 350 mA, usando la marca ON del componente para identificar orientación. SYN y PUSH sin uso, sin puentes entre drivers; no añadir NTC sin diseño revisado. Dirección corta desconocida, sin dar 0/1 por programadas. El dimming al energizar puede ser 100 %; OFF por software no reemplaza el corte físico.

Inspeccionar placa por ambas caras: soldaduras, polaridad de componentes y conectores, orientación real de D3 y MPN de Q2/Q3/Q4 frente al expediente; no corregir componentes por inferencia. Identificar TP5/3,3 V y TP6/GND MCU. No unir GND MCU, GND_DALI ni DALI_B. El tab/salida del LM317 no es masa; evitar que tornillería o soportes creen conexiones no previstas.

Al terminar P0: alimentación USB/24 V/red desconectadas, drivers separados del bus, LEDs sujetos con TIM y 25 mm medidos, DIP a 350 mA, cables rotulados, corte de potencia accesible. El siguiente encendido será P1, solo MCU; fuente DALI y drivers siguen sin energía. No grabar el PWM de main ni el ELF sintético: el firmware de banco P1/P2 sigue pendiente de selección/implementación.

Evidencia a solicitar: placa por ambas caras y conectores/JP7, etiqueta de fuente y drivers, DIP legibles, LED/polaridad y foto lateral con regla de los 25 mm. Fotografías permiten revisar montaje visible; no certifican aislamiento ni funcionamiento.

### P1 — MCU y reposo, sin drivers conectados al bus

**Entrada:** P0 y alimentación MCU/SWD revisados. Sin red en los LCM ni energía en los LED.

1. Verificar rail de 3,3 V; rango interno de observación 3,15–3,45 V. Fuera del rango, detener y revisar regulación/instrumento antes del bus.
2. Usar firmware de banco que libere PA8 y no transmita al arrancar. Hacer tres encendidos y cinco resets; capturar PA8 respecto de GND MCU.
3. Registrar registros de HSE/PLL/clock. Si se necesita medir frecuencia independientemente, usar un pin de diagnóstico libre revisado, por ejemplo PA9; no sacar MCO por PA8 conectado al PHY.
4. Configurar captura suficiente para ver el arranque y registrar tasa de muestreo; objetivo al menos 1 MS/s. Comprobar reposo después de inicializar: PA8 ≥0,8×VDD (criterio interno).

**Aceptación:** ocho arranques/resets sin transmisión solicitada y sin pulso activo observado con la resolución declarada; registrar cualquier excursión antes de AF y no ocultarla. La observación de PA8 por sí sola no certifica ausencia de pulsos en el bus aislado; P2 completa esa medición.

**Evidencia:** capturas de encendido y reset, VDD y configuración de reloj. No medir Tj ni asumir que el antiguo PWM representa DALI.

### P2 — Fuente/PHY y un pulso acotado, todavía sin LCM conectados

**Entrada:** P1; revisión del limitador/montaje T-HW-01, alimentación del dominio DALI y método de medición del bus identificados. No ensayar corto ni PWM sostenido.

1. Alimentar J4 como corresponde al circuito del proyecto; medir J6 con multímetro flotante adecuado. Rango de reposo provisional de esta placa: **16–20 VDC**, coherente con el diseño regulado; es criterio interno que debe revisarse si la medida no coincide, no un rango normativo universal.
2. Con bus alto, PB10 debe estar LOW; no declarar bus sano con PB10 solo. Registrar voltajes de reposo y polaridad.
3. Firmware de banco: exactamente cinco pulsos activos de PA8 de **1 ms**, separados al menos **2 s**, y retorno a HIGH. No son tramas DALI de aplicación y no deben hacerse con drivers conectados.
4. Capturar PA8/PB10 en el dominio MCU: PA8 LOW debe producir PB10 HIGH, y al liberar PA8 debe volver LOW. Registrar retrasos y flancos perdidos. Medir amplitud del bus solo con el método diferencial/aislado aprobado.

**Aceptación:** cinco respuestas de polaridad coherente, sin nivel activo atascado, sin sobrecorriente/fault/tensión fuera del presupuesto revisado. La duración del pulso PA8 debe estar entre 0,98 y 1,02 ms como objetivo interno de temporización, considerando incertidumbre del instrumento. Esto verifica el pulso, no un decoder Manchester ni conformidad IEC completa.

### P3 — Commissioning desde nuestra STM32: un driver por vez

**Antecedente de preparación 2026-11-11, sustituido en estado por el cierre:** el usuario solicitó pasar directamente a P3 porque ya hizo pruebas P1/P2. Se registra esa declaración sin exigir repetirlas ni atribuirles los conteos/umbrales de este procedimiento sin evidencia. El usuario confirmó que el firmware actualmente cargado pertenece a otro proyecto; nombre, fuentes y binario todavía no identificados. Mantener los drivers y la fuente del bus sin energía mientras no se disponga de una imagen de banco revisada. No atribuir a ese firmware capacidad de commissioning ni reposo PA8 controlado. Fetch remoto de esta sesión: firmware/v1-integracion-banco sigue en 0249502 y documenta que no implementa commissioning; en esa rama no hay utilidad de P3. La entrega posterior separada de banco está en Software/firmware/bench/p3 y su guía de carga; no se fusionó ni grabó aquella rama.

**Decisión del usuario:** asignar las direcciones desde nuestra placa. Se incorpora una **utilidad de banco separada**, no comisionado automático al arrancar la aplicación V1. Implementada como entrega separada de banco en Software/firmware/bench/p3, compilada y probada en PC; ver [guía P3](../../docs/firmware/banco-p3.md). Posteriormente fue cargada por el usuario y validada funcionalmente con A; B y medición de forma de onda siguen pendientes. [Informe de banco](../results/P3-UN-DRIVER-20261111.md).

Objetivo de asignación deliberada: driver A → dirección corta **0**; driver B → **1**. Al cierre A está verificado en 0 después de 0→1→0; B debe escanearse y verificarse antes de asignar/afirmar 1.

1. Preparar y probar en PC el servicio de commissioning y su codificación/estados/deadlines antes de conectarlo a hardware. Pruebas: ningún equipo, uno ya direccionado, uno sin dirección, silencios/errores y salida anticipada sin falso éxito.
2. Con alimentación retirada, dejar un solo driver físicamente conectado al bus. Revisar su alimentación de red y bornes de salida protegidos; el LED no debe quedar energizado durante una búsqueda larga. La eventual operación sin carga requiere la revisión de su salida en vacío, no tocar esos bornes.
3. Escanear direcciones existentes para registrar el estado inicial; luego ejecutar de manera explícita inicialización, randomización, búsqueda de dirección aleatoria de 24 bits, programación y verificación del corto elegido, y TERMINATE. Repeticiones, ventanas y semántica YES/NO se implementan desde el perfil/protocolo comprobados, no mediante delays improvisados.
4. Leer/confirmar el resultado y repetir el ciclo de energía del driver con el banco seguro. Hacer **10 consultas de presencia** a la dirección asignada, espaciadas al menos 1 s; exigir 10 respuestas válidas. Sin respuesta no equivale automáticamente a «sin dirección»: diagnosticar bus/ventana/decoder.
5. Retirar energía, desconectar A y repetir con B para dirección 1. Etiquetar ambos al verificar, no antes como hecho medido.
6. Unir ambos solo después; hacer 10 consultas individuales a 0 y 10 a 1. No usar consultas broadcast para obtener dos respuestas simultáneas.

**Aceptación:** dos identidades físicas registradas con direcciones 0/1 verificadas y persistentes después del ciclo de energía, respuestas válidas y sin cambios de direcciones inesperados. Si la búsqueda encuentra una situación incompatible con un solo equipo, abortar antes de programar otro.

**Referencia técnica de implementación:** [Microchip AN1487](https://ww1.microchip.com/downloads/en/AppNotes/01487A.pdf), diagrama de commissioning. La utilidad debe tener entrada explícita, salida/deadline acotados y ningún borrado global al arranque. Asignar dirección modifica configuración persistente; no cambia MIN/MAX/fade/escenas por inferencia.

### P4 — Un driver/LED: consultas y pruebas funcionales breves a 350 mA

**Entrada:** P0–P3, LED montado, dirección conocida, perfil DALI de banco revisado. Modelos de instrumentos y rangos registrados. Mantener el segundo driver fuera del bus para esta primera captura.

1. DIP 350 mA (todos OFF), energizar según el banco protegido y mandar OFF; prever que el driver puede iluminar antes del primer OFF. No depender del software como único corte.
2. En OFF, realizar **10 pares QUERY_STATUS + QUERY_ACTUAL_LEVEL**, un par por segundo como máximo. Registrar bytes, tiempos y validez de cada respuesta. OFF debe quedar visualmente apagado y el nivel leído debe ser 0 tras asentarse; una falta de respuesta es desconocido, no OFF.
3. Guardar forward/backward de osciloscopio. Nominal: 1200 bit/s, medio bit 416,67 µs. En PA8, objetivo interno de esta campaña **408–425 µs por medio bit transmitido**, medido sobre al menos 20 intervalos conocidos; no confundir intervalos de dos medios bits. El perfil de ventana backward/guardas se fija antes de ejecutar conforme a driver/edición; no copiar límites DALI-2 por ser un driver DA.
4. Enviar nivel 170 durante **2 s**, después OFF al menos **10 s**; repetir tres veces. Hacer lo mismo para 220 y 254, manteniendo el límite de 350 mA. Total: nueve encendidos breves por conjunto.
5. En cada ciclo observar luz, consultar nivel, registrar temperatura IR antes/después y guardar el resultado de OFF. Si OFF no apaga en 1 s después de emitirse correctamente, cortar energía y no seguir acumulando ciclos.
6. Medir corriente/tensión con rango y método preparados sin energía. A 254 y DIP 350 mA, contraste nominal del driver: 332,5–367,5 mA (±5 %) más incertidumbre del instrumento. No exigir esa corriente a 170/220 ni suponer porcentajes lineales.
7. Repetir la misma prueba con B/L2, manteniendo montaje y orientación documentados.

**Aceptación funcional:** 20/20 respuestas numéricas válidas en OFF por conjunto, nueve encendidos/OFF sin pérdida de control y respuestas de nivel compatibles con la orden o diagnóstico preciso de limitación/fade. Los bytes de status se interpretan solo con masks verificadas. No se declara lux medido ni aprobación térmica continua.

**Parada preliminar:** corte ante anomalía, ausencia de control, temperatura sin lectura fiable o parche de chapa ≥**50 °C** en esta campaña breve. Este umbral es una decisión conservadora de banco, no un límite del LED ni prueba de que su unión está por debajo de máximo; una mala interfaz puede calentar el COB con la chapa aún fría. Sin medición de Ts no prolongar estos pulsos para «ver hasta dónde aguanta».

### P5 — Caracterización térmica estacionaria, condicionada a medir el COB

**Entrada adicional:** punto Ts/Tc y límite del LED de 24 W identificados en su ficha, medición de contacto o instrumento con resolución/emisividad adecuadas para ese punto, incertidumbre documentada. La pistola disponible sin esas condiciones no habilita esta etapa continua.

1. Fijar por escrito el límite de ensayo `Ts_limite = Ts_max_fabricante − margen`, con margen que incluya incertidumbre y reserva térmica (objetivo inicial de al menos 15 °C si la ficha lo permite). Nunca usar 90 °C del driver como límite del LED.
2. Ensayar cada conjunto a 350 mA y nivel 254. Registrar ambiente, Ts del COB, chapa junto al LED, borde, parte posterior de la tabla y carcasa del driver cada 30 s. Mantener la misma orientación y 25 mm.
3. Objetivo de estabilización interno: variación de Ts y punto de chapa ≤1 °C en los últimos 5 min, observación total mínima 15 min. A los 30 min sin estabilización, terminar como inconcluso; no aumentar corriente.
4. Corte inmediato al alcanzar Ts_limite, otro límite de material/ficha, pérdida de contacto de la sonda, fallo de control o un punto fuera del presupuesto. No esperar al máximo absoluto.
5. Solo si el escalón anterior pasa, enfriar y repetir a 500 mA; luego a 700 mA. Cambiar DIP sin energía. Si falta Ts fiable, los escalones continuos de 500/700 mA quedan bloqueados.
6. Repetir con ambos conjuntos encendidos simultáneamente en la disposición final: uno puede calentar aire/tabla del otro. No atribuir una diferencia de temperatura solo al espesor de la chapa si cambian LED, potencia o interfaz.

**Aceptación térmica:** todos los puntos dentro de límites con margen y estabilización al peor caso de ensayo. Registrar temperatura ambiente; no extrapolar a recintos/ambientes más calientes. La aprobación funcional P4 no sustituye este resultado.

### P6 — Dos equipos, entradas locales y fallo controlado

Primero repetir funcionalidad con DIP 350 mA y pulsos de hasta 2 s ON/10 s OFF mientras P5 no habilite continuidad. Usar modo de banco con límite de exposición que apague ambos y requiera rearme; no dejar el LED ON por un breakpoint.

- **Independencia:** cinco ciclos dirigidos a 0 y cinco a 1, dejando el otro OFF. Exigir 10/10 actuaciones independientes, sin eco de nivel en el otro.
- **Interruptores:** tres transiciones estables por sentido en cada interruptor, partiendo de estado conocido; una transición = un toggle del deseado del equipo correspondiente. Salida siempre OFF al terminar cada serie.
- **POT:** probar puntos a ambos lados de 20/21 y 60/61 %, calibración ya registrada, y movimiento tras brillo diferente por equipo. Comprobar banda y propiedad del brillo; la posición no debe encender el que esté OFF. No usar los números ADC crudos como calibración.
- **Fallo:** retirar alimentación antes de aislar del bus un driver; después ensayar al otro. Exigir progreso del presente y resultado inválido/timeout del ausente dentro del deadline configurado (presupuesto de actuación V1 2 s; lectura 4 s si se usa ese manager). No generar cortos ni desconectar LED en carga para simular fallos.
- **Reconexión:** retirar energía para restituir el driver, verificar que conserva dirección y consultar antes de declarar estado físico. La ausencia no se convierte en OFF confirmado.

**Aceptación:** independencia y arbitraje sin éxito ficticio; error acotado de un equipo no detiene al otro. Si falta firmware del modo de exposición, no ejecutar automáticamente toda esta serie con la aplicación normal.

### P7 — KNX/PC después del banco local

Pendiente del contrato B1 READY/ERROR y UART PA2/PA3 validada. No abrir la compuerta manualmente para saltar ese bloqueo.

Al habilitarse: probar cinco ciclos de cada GA de mando, lecturas de estado, reinicio MCU/PC y una ausencia de driver, relacionando solicitud, actuación, consulta real y feedback/validez. TX_CON KNX sigue siendo confirmación local; QUERY_ACTUAL_LEVEL tampoco es medición de lux o temperatura. Los perfiles de GAs de dos equipos deben existir en ETS antes de esta etapa.

### Estado de aceptación

| Etapa | Estado actual | Evidencia exigida |
|---|---|---|
| P0 | Materiales confirmados; inspección pendiente | Fotos/identificación/montaje/medición real del hueco |
| P1 | Usuario informa pruebas realizadas; firmware/mediciones/evidencia no aportados | VDD, ocho capturas de arranque/reset, ELF |
| P2 | Usuario informa pruebas realizadas; firmware/mediciones/evidencia no aportados | J6, cinco pares de flancos y reposo |
| P3 | Un LCM: scan, negativos/recuperación y 0→1→0 con retención aprobados; B pendiente | Informe y JSON de A; asignación/verificación B y coexistencia aún pendientes |
| P4 | No ejecutada | Queries, oscilogramas, nueve pulsos por conjunto, I/V y lecturas IR |
| P5 | Condicionada a medición Ts y ficha térmica | Curvas y límites por escalón, estabilización |
| P6 | No ejecutada | Conteos por equipo/entrada, banda y fallo recuperable |
| P7 | B1/UART/ETS pendientes | Correlación de extremo a extremo y validez |

## 6. Estado de firmware y registro

El target FreeRTOS/CMSIS disponible está en origin/firmware/v1-integracion-banco (punta revisada 0249502), no fusionado en main al preparar este plan. Sus defaults inhiben el banco y B1; no grabar el build sintético ni el PWM continuo de main para controlar estos drivers. Antes de cualquier programación: seleccionar entrega revisada, configuración real, ELF/SHA y método SWD/alimentación. No se cambió una configuración de hardware ni se programó una MCU al redactar este documento.

Registro por prueba: fecha/ambiental, modelo de los dos LED/drivers, dirección, corriente DIP, nivel DALI/curva, montaje/separación/orientación, emisividad/distancia IR, temperatura de placa/punto COB/driver claramente separadas, tensión/corriente con método, captura PA8/PB10/bus, firmware/ELF y resultado. La lectura QUERY_ACTUAL_LEVEL es un valor interno reportado por el driver, no una medición directa de lux o temperatura del LED.

Pendientes inmediatos al cierre: B y coexistencia; osciloscopio al compañero; ficha térmica del LED de 24 W y medición Ts; revisión del montaje a 25 mm; marcado MCU/MPN, perfil temporal/eléctrico y modelos de instrumentos. P3 fue cargado por el usuario y A está verificado en 0; no se afirma respaldo realizado. La asignación desde la placa se incluye ahora expresamente como herramienta de banco. El asistente no ejecutó pruebas físicas; el usuario informó posteriormente pruebas P1/P2 ya realizadas, sin mediciones ni registros incorporados.

## 7. Hoja de registro por ejecución

| Campo | Valor a completar |
|---|---|
| Fecha/hora y operador | Pendiente |
| Etapa y repetición | Pendiente |
| Commit / SHA ELF / configuración | Pendiente |
| LED / driver / chapa / dirección leída | Pendiente |
| Orientación / separación medida / TIM | Pendiente |
| DIP y nivel DALI / corriente y tensión | Pendiente |
| Instrumentos, sondas, rangos e incertidumbre | Pendiente |
| Ambiente / Ts COB / chapa / tabla / driver | Pendiente; no mezclar esos puntos |
| Parche/emisividad/spot y distancia IR | Pendiente |
| Query, respuesta raw y tiempo; captura asociada | Pendiente |
| Resultado funcional / térmico / motivo de corte | Pendiente, de forma separada |

Las cantidades, tiempos y umbrales internos anteriores se fijan antes del ensayo y no se cambian para hacer pasar una medición fallida. Cualquier cambio de perfil o límite se registra como revisión nueva. Ninguna fila está aprobada por redactar este plan.

## 8. Fuentes de contraste

- [Mean Well LCM-40DA](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF): corrientes, rango de salida, DIP, dimming inicial y límites propios del driver.
- [Microchip AN1465](https://ww1.microchip.com/downloads/en/Appnotes/01465A.pdf): referencia de framing/temporización nominal. Los objetivos internos más estrechos de este plan no se presentan como tolerancias normativas universales.
- [Microchip AN1487](https://ww1.microchip.com/downloads/en/AppNotes/01487A.pdf): commissioning/identificación del equipo; verificar perfil antes de codificar hardware.
- [Fluke: termometría IR](https://www.fluke.com/en-us/learn/blog/temperature/how-to-get-great-results-with-an-infrared-thermometer): emisividad, superficie y tamaño de punto.
- La hoja térmica correspondiente al LED exacto sigue siendo una entrada necesaria para P5.

**Entrega posterior de software P3 (2026-11-11):** [guía de carga/operación](../../docs/firmware/banco-p3.md), Software/firmware/bench/p3 y herramientas build_p3.py/test_p3.py/p3_bench.py. Sustituye el estado anterior de utilidad no implementada; no sustituye ninguna aceptación física. Sin firmware grabado ni direcciones asignadas desde el asistente.

**Integración CubeIDE solicitada (2026-11-11):** el proyecto existente Software/firmware/stm32/smarthouse_bridge incorpora P3_Debug y el perfil smarthouse_bridge P3 OpenOCD. La [guía P3](../../docs/firmware/banco-p3.md) usa importación, build, carga y comandos GDB desde el IDE; no requiere herramientas Python para operar. Importación/build CubeIDE, configuración OpenOCD y macros GDB se comprobaron inicialmente sin hardware; después el usuario completó la tanda con A. Los JSON iniciales conservan alcance histórico. Ver tests/results/p3-cubeide-20261111.json.

**Flujo de depuración vigente (2026-11-11):** herramientas en tools/openocd adaptadas del repo Obligatorio, consultado sin modificarlo. Servidor externo, perfil local GDB Hardware Debugging a 127.0.0.1:3333, reset y comparación de Flash. Las macros paran automáticamente en p3_operation_finished al terminar, para leer Expressions sin interrumpir capturas. Ver tests/results/p3-openocd-local-20261111.json y la guía P3. La preparación inicial solo validó software; posteriormente el usuario inició servidor, cargó P3 y ensayó asignación/retención y recuperación con A. El asistente no operó hardware. Ver el informe final y conservar el alcance histórico del JSON inicial.

## Incremento de preparación LED — 12/11/2026

Usuario confirma A en 0, LED conectado y fijado con TIM, DIP 350 mA. [Guía de pulsos LED](../../docs/firmware/ensayo-led-p3.md): OFF y nivel de unos 2 s con readback implementados en P3_Debug. Es una preparación funcional acotada; no completa P4 (mediciones/oscilogramas/I-V/serie) ni autoriza P5 sostenida. Resultado físico de iluminación pendiente.
