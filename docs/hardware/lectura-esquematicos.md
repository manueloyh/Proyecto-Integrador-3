# Lectura técnica de los esquemáticos SHBRIDGE1.0

Revisión de trabajo: conjunto local recuperado del 07/09/2026, seleccionado en ADR 0001. Lectura realizada el 22/10/2026 sobre las cuatro hojas activas, netlist exportada de nuevo y PCB. Las relaciones siguientes describen el diseño presente; no son mediciones de placa. La comprobación automática encuentra 55 componentes del esquema, 135 pads conectados y correspondencia de redes/valores con el PCB.

## 1. Jerarquía y circulación de energía/señales

La raíz `SHBRIDGE1.0.kicad_sch` enlaza `01_Inputs`, `02_MCU`, `03_DALI_Interface` y `04_POWER`. `04_DALI_PSU` no pertenece a esta jerarquía y no está en la copia activa.

Hay dos dominios alimentados por separado: MCU a 5 V USB con 3,3 V desde Bluepill y bus DALI a partir de una fuente externa aislada próxima a 24 V. U3 y U4 cruzan señales entre dominios mediante ISOM8110. No hay alimentación cruzada MCU desde 24 V. DALI_B tampoco es masa de la fuente: es el retorno que atraviesa el limitador Q3/R14.

## 2. Hoja Inputs: tres entradas iguales y RX del host

| Canal | Bornera | Pull-up 10 kΩ | Pull-up 1 kΩ | Selector | Serie 1 kΩ | RC opcional | ADC/GPIO |
|---|---|---|---|---|---|---|---|
| 1 | J1 | R1 | R2 | JP1 | R3 | JP2 + C1=1 µF | PA0 |
| 2 | J2 | R4 | R5 | JP3 | R6 | JP4 + C2=1 µF | PA1 |
| 3 | J3 | R7 | R8 | JP5 | R9 | JP6 + C3=1 µF | PA4 |

Cada bornera tiene pin1=GND MCU y pin2=IN_RAW. El centro del selector de tres pines conecta a RAW: hacia una posición obtiene 10 kΩ a 3,3 V y hacia la otra 1 kΩ a 3,3 V. El resistor serie conecta RAW a IN_MCU. El jumper RC conecta el capacitor desde IN_MCU a GND; abrirlo retira el capacitor, no interrumpe la señal principal.

**Contacto seco:** cerrar hacia GND produce nivel bajo. Con pull-up de 10 kΩ, el contacto abierto tiende a alto. El capacitor no sustituye debounce de software; con 1 µF y resistencia efectiva del circuito puede introducir retardo y asimetría entre subida y bajada. Configurar detección de cambio estable, no usar el nivel instantáneo como orden repetida continua.

**Reóstato:** se conecta resistencia variable entre RAW y GND, con pull-up de 1 kΩ. El nodo sigue nominalmente `Vraw = 3,3 × Rreostato / (1000 + Rreostato)`. No es una relación lineal resistencia→tensión. La tensión en el pin ADC depende además de transitorios, RC y adquisición. Calibrar extremos y definir filtrado/histéresis y curva de nivel de iluminación. No se obtiene un potenciómetro convencional de tres hilos desde esta bornera.

**Señal externa:** debe llegar acondicionada al rango 0–3,3 V respecto de GND MCU. La resistencia serie de 1 kΩ no es un divisor, aislamiento ni autorización para aplicar 5/24 V. Elegir posición/ausencia de shunt coherente para no sesgar innecesariamente la fuente externa. No aplicar señal con MCU apagado; registrar configuración real antes de probar.

**Host RX:** J7.1=GND MCU, J7.2→R20=1 kΩ→PA3 (USART2_RX). R21=10 kΩ mantiene alto desde 3,3 V. Es UART lógica de 3,3 V, no RS-232, KNX TP1 ni USB. J7 no expone TX. El regreso por PA2 es una opción pendiente; no existe conexión funcional en la carrier.

## 3. Hoja MCU: Bluepill y alimentación USB

U1 representa los 40 pads del módulo Bluepill, no un STM32 desnudo soldado a la carrier. La regulación 5→3,3 V pertenece al módulo. El esquema no demuestra fabricante/revisión real de la Bluepill ni su memoria física.

| Señal | Pin STM32 | Pad U1 | Red |
|---|---|---:|---|
| Entrada 1 | PA0 | 25 | IN_MCU1 |
| Entrada 2 | PA1 | 26 | IN_MCU2 |
| Entrada 3 | PA4 | 29 | IN_MCU3 |
| DALI TX | PA8 | 5 | DALI_TX |
| DALI RX | PB10 | 35 | DALI_RX |
| Host RX | PA3 | 28 | KNX_SIM_RX |
| Host TX candidato | PA2 | 27 | Sin conexión |
| Debug candidato | PA9/PA10 | 6/7 | Sin conexión |
| 5 V | — | 18 | Salida de JP7 |
| 3,3 V | — | 20/38 | +3.3V |
| GND | — | 19/39/40 | GND MCU |

J5 es un Micro-USB de alimentación: VBUS→JP7→U1.18. D+, D− e ID están sin conexión. Por tanto, conectar el PC a J5 no crea el enlace de datos. Si se utiliza el USB de Bluepill para alimentar, el expediente indica abrir JP7 para no poner fuentes de 5 V en paralelo. Coordinar alimentación con ST-Link. SWD se toma del módulo; los pines PA13/PA14 deben conservarse para depuración.

Los dos sockets físicos de 20 vías no tienen footprints independientes en este esquema/PCB; los designadores SCK1/SCK2 aparecen añadidos en documentación de montaje. Debe confirmarse su montaje real, al igual que las borneras.

## 4. Hoja Power: regulación y limitación de corriente de retorno

Camino positivo: `J4.2 (24V_DALI) → D2 Schottky → C4/C5/C6 → U2 LM317 → DALI_A`. J4.1 va a GND_DALI. C7/C8/C9 filtran salida respecto de GND_DALI. El bus sale por J6: pin1=DALI_A y pin2=DALI_B.

U2 tiene pin1=ADJ, pin2=OUT/tab y pin3=IN. R11=240 Ω une OUT con ADJ; R10=3,3 kΩ une ADJ con GND_DALI. La relación nominal sitúa la salida interna aproximadamente en 18,5–18,6 V; no equivale a tensión diferencial de bus medida ni a un ajuste garantizado a 16 V. La disipación del LM317 depende de entrada/carga, y su cobre de salida no se puede reasignar a masa.

Camino de retorno: `DALI_B → colector Q3 → emisor Q3 → R14=3,9 Ω → GND_DALI`. R12=3,3 kΩ entrega polarización desde DALI_A al nodo Q2.C/Q3.B. Q2.E va a GND_DALI y Q2.B detecta la tensión del nodo Q3.E mediante R13=560 Ω. Cuando aumenta la caída de R14, Q2 absorbe excitación del nodo de base de Q3 y limita la corriente. El umbral depende de VBE, temperatura y componentes reales.

El cálculo orientativo `0,65/3,9 ≈ 167 mA` no es una medición. El expediente usa unos 166 mA con el valor histórico 3,92 Ω; la netlist de auditoría conserva ese valor antiguo. La netlist nueva y el PCB de trabajo tienen 3,9 Ω. No se modificó R14 durante esta organización.

Q3 debe disipar durante niveles bajos/cargas de baja impedancia, por eso el tráfico sostenido y un corto permanente no pueden autorizarse a partir de cálculos nominales. La BOM/PCB dicen FMMT620TA en Q2/Q3/Q4, mientras una conversación posterior propone NSS1C201LT1G. Identificar el montaje antes de transferir conclusiones térmicas.

## 5. Hoja DALI Interface: puente, transmisión y recepción

**D3:** puente rectificador del PHY. En el PCB seleccionado: 1=positivo rectificado, 2=negativo rectificado, 3=DALI_B y 4=DALI_A. La compra histórica especifica pinout onsemi DF10S; el nombre de familia no garantiza pinout de otro fabricante. El puente adapta la polaridad para el transceptor, pero la fuente propia sigue físicamente asociada a A/B. No deducir de ello que se puede añadir cualquier fuente DALI externa.

**TX:** `3,3 V → U3.1 → U3.2 → R17=560 Ω → PA8`. PA8 bajo activa U3; su salida desde el dominio rectificado excita Q4 por R15=560 Ω. R16=1,2 kΩ devuelve la excitación hacia el negativo rectificado. Q4 une el positivo rectificado a su retorno al conducir, llevando el bus a bajo a través del puente.

| PA8 | Transmisor | Interpretación |
|---|---|---|
| Alto | Liberado | Reposo |
| Bajo | U3/Q4 activos | Bus forzado a bajo |

El bajo de bus incluye caídas de D3 y Q4; no es necesariamente 0 V. El firmware debe evitar pulsos espurios durante arranque/cambio a función alternativa. La prueba PWM existente no representa una trama DALI válida ni valida el arranque.

**RX:** `D3 positivo → D4 zener 3 V → U5 VS/PSSI2021 → IOUT → U4 → D3 negativo`. U5.5 es VS; R19=560 Ω une VS con U5.4/REXT. U5.2 es IOUT y U5.3 el negativo rectificado. D4 está en serie como parte del umbral; no es un regulador de 3,3 V a GND MCU. La corriente nominal calculada del receptor es del orden de 1,12 mA; no es el límite de corriente del bus.

Del lado MCU, U4.3 va a GND y U4.4 a PB10 con R18=3,3 kΩ a 3,3 V. Con bus alto se activa U4 y PB10 baja; bus bajo o sin tensión produce PB10 alto. El firmware debe invertir la interpretación y distinguir ausencia de bus mediante contexto/diagnóstico, ya que no dispone de un sensor analógico dedicado de bus.

El PHY adapta niveles y cruza dominios; no decodifica Manchester ni responde KNX. Esas funciones viven en firmware. Verificar VOL, tiempos y distorsión del receptor con la placa real; los valores típicos del componente no acreditan margen garantizado.

## 6. Testpoints y condiciones de ensayo

TP1=24V_DALI, TP2=GND_DALI, TP3=DALI_A/salida LM317, TP4=5 V de Bluepill después de JP7, TP5=3,3 V, TP6=GND MCU, TP7=TX y TP8=RX. Son pads del PCB, no componentes a comprar.

No unir GND con GND_DALI; no puentear DALI_B con GND_DALI porque se anula el limitador. Las pinzas de masa de instrumentos pueden unir dominios aunque el diseño los separe. Usar la configuración de medición apropiada definida antes de alimentar. MCU encendido antes de aplicar señales externas y retirarlas antes de apagarlo. No interpretar aislamiento funcional como certificación de seguridad.

## 7. Implicaciones concretas para desarrollo

- ADC1 canales 0/1/4 o GPIO según modo configurado y jumpers reales.
- PA8/TIM1_CH1 para temporización DALI, conservando reposo alto; no tick para semibits.
- PB10/EXTI o captura TIM2_CH3 remapeada, con medición de jitter y tratamiento de inversión.
- USART2 RX está disponible eléctricamente; bidireccionalidad requiere resolver salida física.
- Bus con único propietario de transacciones; evitar excitación continua antes de validar térmica y límites.
- Estados deseado/enviado/confirmado/desconocido separados; transmitir no demuestra ejecución.

Para reproducir la comparación de redes y valores: `python tools/verify_hardware.py`. Para confirmar preservación de las fuentes de la importación inicial: agregar `--check-import`. Después de cambios intencionales de firmware, esa comprobación histórica puede fallar correctamente y no es la CI permanente. Las exportaciones deben regenerarse cuando cambien esquemas.
