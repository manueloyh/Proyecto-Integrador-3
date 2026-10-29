# Informe de construcción del panel de demostración

Fecha: 29/10/2026. Base: decisiones de montaje conversadas con el equipo y revisión de trabajo del [ADR 0001](../decisions/0001-revision-de-trabajo.md). Este informe documenta el montaje propuesto; no acredita construcción ni ensayos físicos. La [lista de compras](lista-compras-panel.md) distingue los productos seleccionados de las cotizaciones pendientes.

## 1. Objetivo y decisiones

Construir una pared de demostración portátil con dos luminarias DALI iguales. En el frente se ven las lámparas y los controles locales; al dorso quedan la placa SmartHome Bridge, los dos esclavos y la distribución de energía.

| Elemento | Decisión / estado |
|---|---|
| Panel | 100 cm de ancho × 60 cm de alto × 18 mm; MDF melamínico blanco como opción local de compra |
| Frente | Dos lámparas a los lados; dos switches y un potenciómetro al centro |
| Dorso | Placa al centro, un esclavo a cada lado, distribución de 230 V y fuentes en la franja inferior |
| Esclavos | Dos Mean Well **LCM-40DA**, de corriente constante y control DALI; modelo del equipo existente confirmado por el usuario |
| LED | Reutilizar los Edison EPSXHRBF de 24 W; completar hasta dos unidades iguales |
| Óptica | Dos plafones E27 Casa Bonita de Sodimac para aprovechar tulipa y fijación; adaptación mecánica pendiente |
| Refrigeración | Un disipador por LED; propuesta casera de dos placas de aluminio, sujeta a ensayo térmico |
| Alimentación | 230 V a ambos drivers, a la fuente de 24 V del bus y al cargador USB de la lógica, en ramas paralelas |
| Aislamiento | Mantener separados GND MCU, GND_DALI y DALI_B; la tierra de protección PE tiene otra función |

Se eligieron dos luminarias iguales para comparar direccionamiento, regulación individual, grupos y escenas con menos variables de carga. Una tira LED convencional de 12/24 V requiere un driver de tensión constante apropiado: no sustituye directamente este COB en el LCM-40DA.

## 2. Por qué alcanzan 60 cm de alto

Las dimensiones comprobadas permiten reservar tres franjas traseras: disipadores arriba, drivers debajo y alimentación/distribución abajo. El ancho de 100 cm deja un sector central para la placa y sus conexiones.

| Componente | Dimensiones de referencia | Procedencia |
|---|---|---|
| LCM-40DA | 123,5 × 81,5 × 23 mm | Ficha Mean Well |
| PCB carrier | 121 × 95 mm, sin contar cables ni salientes del módulo | Rectángulo Edge.Cuts: de (-421; 163) a (-300; 258), PCB de trabajo |
| Tulipa/plafón Sodimac | Ø 200 × 65 mm de alto | Tabla técnica del producto; el texto comercial contradice el diámetro y debe verificarse al retirar |
| S25-24, 25 W | 58 × 85 × 34 mm | Datos aportados por el usuario; confirmar unidad real |
| Caja DIN de referencia, 8 módulos | 194 × 180 × 98 mm | Ejemplo Tableplast PF08; selección final pendiente |
| Placa de disipación propuesta | 200 × 200 × 6 mm por LED | Propuesta mecánica, sin resistencia térmica validada |

Posiciones propuestas en milímetros desde el borde superior de cada cara:

- Disipadores: `y=40…240`; quedan 40 mm hasta el borde superior.
- Drivers: `y=270…351,5`; hay 30 mm entre cuerpo del driver y placa de aluminio. La holgura final debe respetar el manual y las entradas de cable.
- Placa central: `y=120…215`, dejando libres detrás de los controles sus mecanismos y cableado alrededor de `y=300`.
- Caja DIN inferior: `y=380…560`, con 40 mm libres abajo. Fuentes a sus costados dentro de reservas de montaje de aproximadamente 220 × 160 mm.

Así, el elemento inferior termina a 560 mm dentro de los 600 mm disponibles. Es una comprobación de ocupación geométrica, no de temperatura, estabilidad ni separación eléctrica reglamentaria. Si las envolventes reales son mayores, ajustar el replanteo antes de perforar.

![Distribución propuesta en las dos caras del panel](assets/panel-demostracion-100x60.svg)

El dibujo representa el panel de 100 × 60 cm. Al mirarlo desde atrás se invierte la posición izquierda/derecha de las lámparas A y B. No es una plantilla de agujeros. Las ilustraciones conceptuales anteriores de 80 × 60 cm no fijan las medidas finales.

## 3. Tablero y soporte

Comprar una placa de MDF melamínico de 180 × 60 × 1,8 cm y solicitar:

1. Un panel de **100 × 60 cm**.
2. Dos pies de **40 × 10 cm** del sobrante, dejando el margen que consume la sierra. No intentar obtener ambos pies de un único tramo de exactamente 80 cm con un corte intermedio.
3. Sellado o tapacantos donde corresponda. Elegir tornillos que no atraviesen los 18 mm hacia la otra cara.

Los pies se montan perpendiculares al panel, sobresaliendo hacia adelante y atrás, con dos escuadras reforzadas por pie y apoyos de goma. Comprobar estabilidad con el peso real de fuentes y aluminio, y ante el esfuerzo de accionar los controles; no está calculada ni ensayada todavía. La terminación blanca cambia el aspecto de madera natural de los renders previos.

Usar separadores para la PCB, pasacables en los taladros y sujeciones que no dependan del cable. Las fijaciones del frente y del dorso se replantean juntas para evitar tornillos enfrentados.

## 4. Luminarias y disipación

Cada driver alimenta **un LED**, configurado a **700 mA** con la tabla DIP de su ficha, con el equipo desconectado. A esa corriente, la ficha del LCM-40DA admite 2–57 V de salida. La familia Edison HR de 24 W cálida tiene unos 34 V típicos: potencia eléctrica nominal aproximada de 23,8 W. Verificar el código del LED real antes de conectar; la descripción comercial mezcla referencias de potencia. No seleccionar 900/1050 mA para este montaje.

El plafón E27 se compra como conjunto para reutilizar su tulipa opal y fijación. El portalámparas E27 no participa de la alimentación del COB y no se conecta a 230 V. Que la ficha del plafón diga «Dimmer: No» no impide regular nuestro LED por el driver DALI: se está adaptando la parte mecánica/óptica. La adaptación no conserva automáticamente las condiciones originales del producto.

La superficie de apoyo del COB debe ser plana y limpia, con una película fina de pasta térmica y fijación mecánica compatible con sus agujeros. La familia consultada muestra un sustrato de unos 35 × 37 mm; cotejar con el LED disponible antes de taladrar. No apoyar directamente el COB sobre MDF, tulipa ni una chapa decorativa.

### Aluminio local propuesto

**Pedir cotización por un retal de 410 × 200 × 6 mm de aluminio macizo**, para sacar dos placas de 200 × 200 × 6 mm, contemplando corte y terminación. Barcia e Hijo publica chapa de 6 mm y cortes a medida en Montevideo. No se confirmó el pedido mínimo, stock del retal ni precio de ese corte. Esta es la menor pieza propuesta para obtener las dos placas de este diseño; **no se determinó el disipador mínimo térmicamente suficiente**.

Cada placa se instala al dorso, con la cara del LED orientada hacia una abertura detrás de la tulipa. Dejar circulación de aire por ambas caras mediante separadores; la abertura, separación y soporte se dimensionan sobre el plafón real. El MDF no debe interrumpir el contacto LED–aluminio. Evitar que la placa quede encerrada entre madera y plástico; prever una guarda ventilada si queda al alcance durante el uso.

Una placa lisa de 20 × 20 cm **no queda aprobada para 24 W por sus dimensiones**. El espesor distribuye calor, pero el equilibrio depende de superficie, acabado, orientación, separación y ambiente. Un perfil con aletas y resistencia térmica conocida puede ser más compacto. No se encontró una oferta local verificable con curva térmica que permita afirmar un mínimo menor.

Como ejemplo inicial, tomando 24 W como calor y ambiente de 35 °C, mantener el punto térmico del LED a 70 °C exigiría una resistencia total punto–ambiente de aproximadamente `(70−35)/24 = 1,46 °C/W`. Es un objetivo calculado que incluye interfaz y dispersión; no es una propiedad medida de la placa propuesta. La ficha de familia admite una tensión directa de hasta 38 V: a 700 mA serían 26,6 W eléctricos nominales, por lo que se debe recalcular con tensión/corriente reales usando la potencia eléctrica completa como cota de calor si no se conoce la fracción óptica. El datasheet Edison consultado indica punto térmico por debajo de 80 °C; la coincidencia exacta con el LED comercial debe confirmarse.

Ensayar primero una luminaria completa, con tulipa, separadores y posición final: comenzar con regulación baja, aumentar por etapas y registrar temperatura del punto indicado por el fabricante, ambiente y tiempo hasta estabilizar. Cortar el ensayo al acercarse a 70 °C o si la tendencia hace prever que lo superará. Si no cumple, aumentar superficie/usar aletas o limitar la potencia y documentarlo. No fabricar ambos montajes suponiendo validado el primero, ni operar a máxima potencia sin esa comprobación.

## 5. Distribución eléctrica y separación de dominios

```mermaid
flowchart TD
  R[Entrada única 230 V: L / N / PE] --> C[Caja cerrada: corte, protección y distribución]
  C -->|L / N| A[LCM-40DA A]
  C -->|L / N| B[LCM-40DA B]
  C -->|L / N / PE| F[Fuente S25-24]
  C -->|L / N| U[Cargador USB aislado 5 V]
  A -->|LED+ / LED-| LA[COB A]
  B -->|LED+ / LED-| LB[COB B]
  F -->|+24 V / GND_DALI| P[Alimentación del bus en la carrier]
  U -->|5 V / GND MCU por J5| M[STM32]
  M <-->|Aislamiento de señal en la carrier| P
  P <-->|DALI_A / DALI_B| A
  P <-->|DALI_A / DALI_B| B
```

Una sola entrada de red al panel y derivaciones en paralelo desde borneras protegidas evitan llevar tres o cuatro cables de enchufe independientes. Cada derivación alimenta un equipo completo; la salida de un driver no alimenta al otro. Mantener los bornes de red cubiertos, con prensaestopas y alivio de tracción. Los dos controles frontales son contactos de baja tensión hacia la placa, no interruptores del cable de red.

Los LCM-40DA son clase II y no presentan un borne PE para conectar. La S25-24 metálica sí tiene tierra de protección según la unidad descrita: llevar PE a su borne y a otras masas que corresponda proteger según su construcción. No usar PE como retorno funcional de continua. Mantener L/N separados de DALI, LED y controles en recorridos y envolventes; DALI no se trata como SELV por el solo hecho de tener baja tensión nominal.

Los drivers quedan uno a cada lado en envolventes/protecciones de bornes adecuadas y ventiladas. La S25-24 requiere su propia protección frente a contacto con bornes y circulación de aire; el cargador USB puede ir en un tomacorriente interno protegido. La caja DIN inferior es para distribución y protecciones: no se presupone que entren y se refrigeren dentro todos los equipos. Selección de protecciones y sección del cable de red: dimensionar con quien arme la parte de 230 V y las condiciones reales; no se fijan valores de protección por estimación en este informe.

Conexiones de la revisión de trabajo, según la [lectura técnica](lectura-esquematicos.md):

| Interfaz | Conexión / condición |
|---|---|
| J4 | Pin 2 = +24V_DALI; pin 1 = GND_DALI, desde fuente externa aislada |
| J6 | Pin 1 = DALI_A; pin 2 = DALI_B, hacia ambos esclavos en paralelo |
| J5 | Micro-USB de alimentación de la lógica; no transporta datos |
| JP7 | Revisar alimentación con Bluepill/ST-Link; evitar fuentes de 5 V en paralelo |
| J1/J2 | Contactos secos para los dos switches, configuración de entrada correspondiente |
| J3 | Potenciómetro usado como reóstato entre RAW y GND MCU, con configuración apropiada; no es una entrada de tres hilos |

**GND MCU ≠ GND_DALI ≠ DALI_B.** No unir los negativos de ambas fuentes. Tampoco puentear DALI_B con GND_DALI: se anula la limitación de corriente del retorno. Confirmar aislamiento real de la fuente de 24 V; que una carcasa tenga PE no demuestra cómo se relaciona con la salida. Las conexiones del PC, USB-UART, ST-Link y osciloscopio también pueden unir dominios: seguir las condiciones de medición del repositorio, sin desconectar protecciones PE para resolverlo.

El bus lo alimenta la etapa de la carrier desde 24 V; no añadir otra fuente DALI en paralelo. Su salida calculada ronda 18,5 V y el límite nominal 167 mA, pendientes de medida. No presentar esos números como 16 V regulados ni como certificación. Para los recorridos cortos del panel se propone un par de cobre de **0,75 mm²**, con aislamiento apropiado al entorno, identificado y sin usar verde/amarillo; confirmar admisión en todas las borneras. La selección no sustituye el dimensionado por longitud y caída de tensión si se extiende el bus.

## 6. Pendientes de aceptación

- Confirmar existencias del equipo y comprar solamente el faltante hasta completar dos drivers y dos LED.
- Verificar al retirar el plafón su diámetro, material, fijación y posibilidad de adaptar la tulipa sin dañarla. Comprar inicialmente uno si no se puede inspeccionar antes.
- Cotizar retal de aluminio, corte, acabado y pedido mínimo. Ensayar térmicamente una luminaria antes de replicarla.
- Replantear con piezas reales, mecanismos de controles, radios de cable y envolventes; comprobar estabilidad del soporte.
- Completar cajas, protecciones, cableado y puesta a tierra; verificar continuidad PE, aislamiento y polaridades antes de energizar.
- Registrar revisión de placa/firmware, instrumentos, responsable, fecha y resultados de bus y regulación. Este documento no cambia la electrónica ni declara pruebas DALI completadas.

## Fuentes

- [Mean Well: LCM-40DA/DA2, ficha oficial](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF), revisión 09/02/2026, dimensiones, corriente, clase II y conexiones.
- [Edison Opto: EdiPower II HR, versión 2 de 2013, copia de ficha del fabricante](https://triatron.ru/image/catalog/elements/pdf/049738.pdf), datos eléctricos, térmicos y mecánicos de familia; cotejar MPN real.
- [Sodimac: plafón Casa Bonita 169359X](https://www.sodimac.com.uy/sodimac-uy/product/169359X/plafon-redondo-1-luz-e27/169359X/), tabla técnica; texto comercial contradictorio.
- [Barcia e Hijo: chapa de aluminio y cortes a medida](https://barcia.com.uy/producto/chapas-de-aluminio-medidas-2000mm-x-1000mm/).
- [Mangusi: caja Tableplast de 8 módulos PF08](https://mangusi.com.uy/catalogo/caja-tableplast-8-modulos_PF_08), referencia de ocupación.

Las fichas de proveedores se enlazan; no se incorporan sus PDF ni se les atribuye una licencia del repositorio.

## Verificación documental de esta entrega

Se verificaron 17 enlaces relativos entre README, informe y lista; el SVG es XML válido y se renderizó para revisión visual. Las ocho reservas de equipos del dorso caben dentro de 1000 × 600 mm sin solaparse en planta; se cotejó el contorno de 121 × 95 mm con el PCB y se recalcularon los subtotales. Se revisó coherencia de conectores y masas contra la lectura técnica de la revisión activa. No se modificaron KiCad, firmware, BOM ni archivos de fabricación, y no se ejecutaron ensayos eléctricos, térmicos ni de estabilidad.
