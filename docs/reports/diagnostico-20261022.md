# SmartHome Bridge: diagnóstico y plan inicial

> Histórico de primera inspección. La segunda incorporación añade evidencia de desarrollo PC y KVT v1; ver incorporacion-materiales-20261022.md y ADR 0002 para el estado actualizado.

Fecha: 22/10/2026, America/Montevideo. Etapa: inspección y propuesta, sin implementación autorizada.

## 1. Resultado y alcance de la revisión

SmartHome Bridge es un controlador de iluminación con dos caminos de mando: entradas locales convencionales y KNX simulado. La STM32 interpreta las entradas y KNX, realiza el mapeo y opera un bus DALI físico mediante la electrónica de la carrier SHBRIDGE1.0. La fuente del bus, su limitador y el PHY TX/RX forman parte del desarrollo. KNX TP1 físico, certificación y cobertura completa de los estándares quedan fuera del alcance.

La carpeta inspeccionada es `C:\Users\Administrator\Desktop\Facultad\Semestre 8\Proyecto Integrador 3\SmartHome Bridge`. No se inicializó Git, no se reorganizaron originales, no se crearon remotos ni se publicó contenido. Las extracciones de consulta y este informe se hicieron en el espacio de trabajo de esta conversación.

**Hallazgo principal: existe más software que el recuperado en septiembre.** `smarthouse_bridge_1.zip` y su carpeta extraída contienen un proyecto STM32CubeIDE con `.ioc`, fuentes HAL, linker, objetos, ELF y mapa. Los 176 archivos regulares del ZIP coinciden byte a byte con sus equivalentes extraídos. Debe preservarse y revisarse antes de desarrollar encima. No es todavía el firmware del gateway: el código de aplicación inspeccionado genera PWM de prueba en PA8; no contiene FreeRTOS, parser KNX/UART, adquisición de entradas ni transacciones DALI.

| Área | Presente o implementado en archivos | Validación que puede afirmarse |
|---|---|---|
| Hardware | Esquemas, PCB, bibliotecas, BOM, posiciones y Gerbers de varias revisiones | Conectividad contrastada por lectura de pads; no se repitieron ERC/DRC ni ensayos físicos |
| Firmware | Proyecto C8 y generador de señal PA8, ELF/mapa históricos | Lectura estática; no se recompiló, programó ni comprobó correspondencia ELF/fuente |
| KNX | Guía y dos indicaciones CommonEmi en captura XML | Evidencia documental del ensayo virtual del 14/09; no acredita integración con STM32 |
| PC/Python/UI | Arquitectura y ejemplos conceptuales | No se encontró puente Python ni UI del proyecto; los Python localizados son de auditoría/dependencias |
| Placa ensamblada/DALI | Documentación de fabricación y auditorías históricas | No se identificó una campaña trazable de mediciones eléctricas ni una demostración completa |
| Planificación | Anteproyecto, PNG y Gantt editable | Plan histórico; no representa avance constatado al 22/10 |

Se inventariaron **5902 archivos regulares**, unos **2,14 GB decimales**, con **2021 contenidos SHA-256 distintos**. Las repeticiones incluyen tres árboles de copias y dependencias de auditoría. No corresponde incorporar indiscriminadamente todo al futuro repositorio.

## 2. Fuentes y revisiones

Las rutas de esta sección son relativas a la carpeta de materiales. Para entradas del expediente, `E!` significa una ruta interna de `SHBRIDGE_Expediente_Recuperado.zip`; el identificador numérico es el del manifiesto original. Las fechas de esas rutas son fechas de incorporación histórica y no garantizan fecha de diseño.

| ID de esta revisión | Procedencia exacta | Hallazgo y destino propuesto |
|---|---|---|
| S01 | `E-275252-0.zip!/Anteproyecto - SmartHome Bridge/Anteproyecto.pdf` y `SmartHome_Bridge_PI3.png` | El nombre disponible no tiene `(1)`. PDF de 30 páginas, arquitectura y criterios de éxito; conservar como entrega histórica |
| S02 | `E!LEEME.md`, `SHBRIDGE_Recopilacion_Maestra.md`, `SHBRIDGE_Manifiesto_Fuentes.json` | Recopilación con corte 15/09. Sus 58 fuentes verificadas coinciden con SHA-256 y tamaño declarados |
| S03 | `E!fuentes/2026-09-06/042/SHBRIDGE1.0_BOM_READY.zip` | 10 entradas: proyecto, raíz, PCB, cuatro hojas activas, BOM, mapa de campos y README; conjunto histórico completo, candidato para referencia coherente |
| S04 | `E!fuentes/2026-09-07/028/SHBRIDGE1.0.kicad_pcb` | PCB posterior: 67 footprints. Coincide con los PCB principales de los tres árboles locales |
| S05 | `SHBRIDGE1.0 - copia-20260907T104340Z-1-001.zip` y carpeta homónima; `Copias del Escritorio/…`; `Copias de Downloads del Escritorio/…` | Esquemas, bibliotecas, auditorías y fabricación. Los PCB principales coinciden, pero hay dos hashes distintos de `.kicad_pro`; preservar diferencias |
| S06 | `E!…/044/SHBRIDGE1.0_JLCPCB_BOM.csv`, `…/045` a `…/049` CPL, `…/050/SHBRIDGE1.0_JLCPCB_FINAL.xlsx`, `…/051/SHBRIDGE1.0_JLCPCB_UPLOAD_PACKAGE.zip` | BOM de compra y revisiones de montaje con procedencia propia. No son aprobación del pedido |
| S07 | ZIP Gerbers raíz y `E!…/017`, `…/037`, `…/043`; `gerbers.7z` en `…/016` | Hay contenedores alternativos. Preservar sus bytes y cotejar miembros antes de deduplicar; el 7z no se descomprimió en esta revisión |
| S08 | `Guia_KNX_Virtual_DALI_SmartHome_Bridge.md`; copia histórica en `E!fuentes/2026-09-14/018/…` | Propuesta cEMI anterior a la preferencia por estudiar interfaz NCN5121; referencia, no contrato vigente |
| S09 | `E!fuentes/2026-09-14/023/prueba.xml` | Dos registros `L_Data.ind`, CommonEmi, conexión UDP a 127.0.0.1:3671 |
| S10 | `smarthouse_bridge_1.zip!/smarthouse_bridge/` y `smarthouse_bridge_1/smarthouse_bridge/` | Proyecto STM32 recuperado adicional. Conservar fuentes y binarios como una instantánea; desarrollo de aplicación aún mínimo |
| S11 | `E!fuentes/2026-09-10/054/SmartHome_Bridge_PI3.gan` y `…/055/SmartHome_Bridge_PI3.png` | Gantt editable: 25 tareas, todas con `complete=0`; recurso «Agustín» frente a Agustina en el anteproyecto/PNG |
| S12 | `E!fuentes/2026-09-03/006/Anteproyecto_PI3_Blueprint_Corregida.zip`, `…/2026-09-10/019/main.pdf`, BOM históricas y PDFs de referencia | Fuentes LaTeX, versión documental alternativa y antecedentes. No reemplazar automáticamente el PDF entregado ni mezclar BOM exploratoria y V1 |

La revisión detallada se concentró en documentos maestros, anteproyecto, guía, XML, Gantt, fuentes de aplicación, `.ioc`, linker/mapa, PCB, tablas de bibliotecas, BOM CSV y CPL. Las planillas se inventariaron; no se auditó celda por celda cada XLSX. Las auditorías históricas se usan como evidencia de lo que reportaron, no como comprobaciones repetidas hoy. No se ejecutaron los scripts de auditoría encontrados.

### Identificación por contenido

| Objeto | SHA-256 |
|---|---|
| Anteproyecto ZIP disponible | `ccc286a784932b26d149cf7638acee95aca67682b30516d9e49984ae815299c2` |
| Expediente ZIP | `dad97aa04a94c5766d3ce62496a32a12323052bab41648326c152ce4fbfba22f` |
| Firmware ZIP | `e723e8158e05bab48798269644c2f0a831285d3f0c5c84078f0f603d6f9cf5c1` |
| PCB 07/09 y tres copias principales locales | `2657b61889ad74e103380c598dde152607f8ed61c9c9eac79d8389ac3cecce36` |
| PCB BOM_READY y fuente 039 del 06/09 | `bf1fc3dca0de16549967c9bb2f1d39b22b96e04c90ccf1f58f0030bc69176c10` |

Los inventarios JSON adjuntos registran ruta, tamaño y SHA-256: `inventario_archivos.json` cubre los 5902 archivos del árbol original; `inventario_expediente.json`, los 61 miembros regulares del expediente. El primero no expande todos los archivos comprimidos: los ZIP son objetos inventariados por su propio contenido. El segundo identifica las 58 fuentes y los tres documentos de control del expediente. `inventario_paquetes.json` añade 334 registros de miembros de los ZIP de anteproyecto, firmware, Gerbers, montaje y expediente, incluyendo sus ZIP anidados hasta dos niveles adicionales; cubre BOM_READY. No incluye todos los ZIP de backups del árbol ni el contenido del 7z. La coincidencia de hash no acredita funcionamiento ni coherencia entre distintos archivos.

### Revisión del firmware existente

En S10, `Core/Src/main.c` inicia HAL, GPIO y TIM1; `stm32f1xx_hal_msp.c` configura PA8 como TIM1_CH1. `DALI_PRUEBA_CONTINUA=1` deja una cuadrada al 50 %. La variante deshabilitada alterna unos 20 ms de cuadrada y 980 ms de reposo mediante `HAL_Delay`. Es una prueba de excitación, no una trama Manchester con dirección/comando.

Existe una contradicción reproducible por inspección: el comentario declara **1200 Hz**, pero `SystemClock_Config` usa HSI de 8 MHz sin PLL, APB2 sin división, PSC=59 y ARR=999. Resulta `8 000 000 / (60 × 1000) = 133,33 Hz` nominales, semiperíodo de 3,75 ms. Esto es cálculo a partir del código, no medición del pin ni del ELF. Cambiar sólo un comentario o suponer 72 MHz ocultaría la causa. Primero debe reconstruirse el build y medirse reloj/salida. La prueba continua tampoco permite asumir que el duty o su carga térmica sean adecuados para la placa real.

La secuencia de inicio configura la función alternativa antes de asignar compare=1000; no demuestra reposo alto continuo durante reset/inicialización. En la futura adaptación se debe establecer un arranque controlado y observarlo en banco.

El linker declara **64 KiB Flash y 20 KiB RAM**. El mapa histórico contiene `.text=0x1e34`, `.data=0x0c` y `.bss=0x68`; esas secciones aisladas no son el presupuesto completo de la futura aplicación. El makefile Debug guarda una ruta personal de linker (`C:\Users\croag\…`) y el mapa identifica un toolchain histórico. Se deben regenerar productos de compilación desde fuentes, preservando los recibidos como evidencia. La presencia de ELF no demuestra que se haya cargado ni probado.

## 3. Hardware contrastado y decisiones abiertas

La lectura del PCB S04 confirma el mapa siguiente. Las polaridades se deducen del circuito y coinciden con el expediente; falta verificarlas físicamente antes de habilitar un driver DALI.

| Función | Pin / pad U1 | Estado |
|---|---|---|
| Entradas 1, 2 y 3 | PA0/25, PA1/26, PA4/29 | Redes IN_MCU1/2/3 |
| TX DALI | PA8/5 | U3 activo con PA8 bajo; reposo alto |
| RX DALI | PB10/35 | U4 con pull-up: bus alto → PB10 bajo; bus bajo o ausente → PB10 alto |
| UART recepción | PA3/28 | RX hacia J7 mediante R20; J7 también expone GND MCU |
| Retorno candidato | PA2/27 | Red `unconnected`; no hay salida funcional en carrier |
| USART1 debug | PA9/6 y PA10/7 | Sin conexión funcional |
| USB J5 | VBUS y GND | D+/D−/ID sin conexión funcional; sólo alimentación |

Las entradas tienen señal y GND. Contacto seco con pull-up de 10 kΩ, reóstato a masa con pull-up de 1 kΩ y entrada externa acondicionada de 0–3,3 V son configuraciones documentadas; no son borneras de tres hilos para un potenciómetro. El firmware necesitará configuración de modo por canal y concordancia con jumpers/filtro RC.

El diseño incluye LM317, ISOM8110 y PSSI2021; la BOM CSV conserva FMMT620TA para Q2/Q3/Q4 y R14=3,9 Ω. D3 tiene pads 1=positivo rectificado, 2=negativo, 3=DALI_B, 4=DALI_A en S04. Eso no resuelve qué MPN ni orientación se montaron.

| Tema | Evidencia / contradicción | Decisión o evidencia necesaria | Bloquea |
|---|---|---|---|
| Revisión de hardware | BOM_READY y PCB 07/09 tienen hashes diferentes | Comparación semántica esquema/PCB y correspondencia con placa/pedido | Liberar una revisión de trabajo/fabricación |
| Estado del software | Expediente no recuperó firmware; S10 sí lo contiene | Incorporar como antecedente y reproducir compilación | Afirmar que se empieza desde cero |
| Frecuencia PA8 | Comentario 1200 Hz frente a configuración nominal 133,33 Hz | Build trazable, revisar reloj y medir | Usar esa prueba como referencia temporal |
| Retorno MCU→PC | J7 sólo RX; PA2 sin conexión | Acordar cableado temporal o futura revisión y adaptador de 3,3 V | Demostración bidireccional |
| Contrato host | cEMI histórico frente a preferencia posterior KNX/NCN5121 | ADR y vectores binarios acordados | Implementar ambos extremos definitivos |
| Q2/Q3/Q4 | FMMT620TA en PCB/BOM; propuesta posterior NSS1C201LT1G | BOM/pedido efectivos o identificación del montaje; revisar efectos eléctricos/térmicos | Transferir conclusiones térmicas entre componentes |
| D3 | MPN y pinout específicos; consulta de producción sin cierre recuperado | Imagen y respuesta final del ensamblador, orientación real | Dar por validado el ensamblaje |
| CPL Q4 | REV2=180°, REV3=0°; D3 cambia 0°→270° | Cotejar convención de posiciones y aprobación visual final | Elegir «REV3» por nombre |
| Borneras/sockets | CSV de montaje omite seis borneras; SCK1/2 no son footprints independientes | Qué llegó montado y cómo se resolvió la preferencia de evitar soldadura manual | Plan de puesta en marcha |
| Límite/térmica | Valores de corriente/disipación son nominales históricos | Medición escalonada de la revisión real | Fijar carga/tráfico admisibles |
| Arbitraje | Posición física puede divergir de orden remota | Política por tipo de entrada y recuperación analógica | Integración coherente local/remota |
| Mapeo/estados | GA 0/0/1 aparece en captura; destino SA0 sólo propuesto | Tabla acordada y equipo DALI disponible | Demo funcional trazable |
| Equipo y fechas | Anteproyecto identifica Agustina; `.gan` contiene «Agustín» y 0 % en todas las tareas | Roles actuales, avance real y fecha de entrega confirmados | Asignar responsables y fechas |

### Alimentación y medición que deben conservarse

5 V USB alimentan el dominio MCU; una fuente externa aislada cercana a 24 V alimenta el dominio DALI. Si se alimenta desde USB de Bluepill, el expediente indica abrir JP7 para no poner dos fuentes de 5 V en paralelo. Coordinar también la alimentación de ST-Link.

`GND`, `GND_DALI` y `DALI_B` son redes distintas. DALI_B retorna por el limitador: unirlo a GND_DALI lo anularía. Las masas de instrumentos pueden puentear dominios aunque el PCB los separe. Alimentar el MCU antes de aplicar UART/analógicas externas y retirar esas señales antes de apagarlo, según el procedimiento histórico. No conectar una segunda fuente de bus sin resolver expresamente esa topología.

Los aproximadamente 18,5–18,6 V internos, 166 mA de limitación y disipaciones históricas son cálculos del expediente. No son tensiones/corrientes medidas, ratings garantizados ni autorización para corto permanente o tráfico continuo. El hito eléctrico fijará límites de ensayo según los componentes reales y sus hojas de datos antes de energizar.

## 4. Organización propuesta del repositorio

Destino todavía pendiente. Propongo una carpeta hermana independiente, por ejemplo `Proyecto Integrador 3\smarthome-bridge-repo`, únicamente después de acordarla. El directorio de materiales seguirá siendo archivo de referencia. No se creó esa carpeta.

```text
README.md
AGENTS.md
CONTRIBUTING.md
.gitignore
.gitattributes
.vscode/                         # extensiones, tareas y launch cuando sean reproducibles
hardware/
  kicad/                        # una revisión de trabajo completa y seleccionada
    libs/                       # símbolos, footprints y modelos portables
  exports/<revision>/           # PDF, SVG, vistas y netlist de consulta
  manufacturing/<release>/     # conjunto congelado Gerber/drill/BOM/CPL + manifiesto
  bom/                          # BOM de trabajo y documentación de selección
Software/firmware/stm32/                 # fuentes, .ioc, linker y configuración reproducible
software/
  pc_bridge/
  status_ui/
config/examples/                # esquema de mapeo y ejemplo sin datos privados
docs/
  architecture/
  hardware/
  firmware/
  protocols/
  decisions/                   # ADR: revisión HW, contrato host, niveles y arbitraje
  planning/
  meetings/
  reports/
tests/
  unit/
  integration/
  hil/
  procedures/
  results/<campaign>/
resources/
  references/                  # índice y enlaces; terceros sujetos a redistribución
  diagrams/
  archive/                     # catálogo de instantáneas, procedencia y hashes
tools/
.github/
  ISSUE_TEMPLATE/
  PULL_REQUEST_TEMPLATE.md
  workflows/
```

**Originales históricos:** conservar una copia canónica de cada contenido en almacenamiento de archivo, con ubicación acordada y manifiesto versionado. El catálogo del repositorio debe permitir recuperar cada fuente; la ruta local por sí sola no basta para colaborar. El expediente ZIP puede permanecer íntegro en ese archivo sin duplicar dentro del repositorio todos sus miembros y los ZIP anidados. Si hace falta almacenamiento compartido/LFS, acordar acceso, tamaño y redistribución antes de subirlo.

**Revisión de trabajo:** comenzar desde un conjunto completo justificado; BOM_READY es candidato documental, no elección final de placa. S04 queda como instantánea separada hasta cerrar comparación. No sustituir únicamente su PCB dentro de BOM_READY y declarar el resultado coherente.

**Exportaciones:** cada PDF/SVG/netlist debe registrar hash o commit de fuentes, herramienta y fecha. Facilitan revisión por compañeros sin KiCad. **Fabricación:** cada liberación inmutable tiene revisión, manifiesto, BOM/CPL/Gerbers consistentes y estado de aprobación; nunca carpetas mutables llamadas sólo «FINAL».

**Portabilidad encontrada:** `SmartHomeBridge_Custom.kicad_sym`, biblioteca `KICADSTM32:YAAJ_BluePill_1` y `footprints:DFG0004A-MFG`. `fp-lib-table` usa para ISOM8110 una ruta personal `C:/Users/manuo/Downloads/ul_XISOM8110DFGR/KiCADv6/footprints.pretty`. Los modelos Bluepill apuntan a `D:/Users/admin/Documents/KiCad/Libraries/packages3d/Modules/STM32_Blue_Pill/…`. Algunas bibliotecas ya usan `${KIPRJMOD}`. En una copia de trabajo futura, reunir los recursos necesarios y usar `${KIPRJMOD}/libs/…`, comprobando licencias/disponibilidad de cada modelo; los modelos que no se recuperen deben figurar como faltantes. No se corrigieron rutas originales.

Excluir del repositorio activo `audit/deps`, caches, `.pyc`, locks KiCad, preferencias personales, `.metadata`, `Debug/Release` generados y paquetes repetidos. Preservarlos en el archivo histórico si aportan trazabilidad. Hay `.history/.git` existentes en las copias; no se creó ninguno durante esta inspección ni se deben importar repositorios embebidos inadvertidamente. KiCad fuente sí se versiona; no se elige licencia del proyecto todavía.

## 5. Arquitectura propuesta de firmware, periféricos y comunicaciones

### Fronteras funcionales

```text
KNX Virtual ↔ KNXnet/IP ↔ PC/Python ↔ UART ↔ STM32 ↔ PHY DALI ↔ equipo DALI
                                                ↑
                                         entradas locales
PC/Python → registros y UI de visualización
```

PC: transporte KNXnet/IP, adaptación de representación, framing serial, reconexión, registros y presentación. STM32: validación/interpretación KNX, mapeo, arbitraje, entradas, transacciones DALI y estados de retorno. La UI observa; los comandos de demostración nacen en KNX Virtual o mandos locales.

Módulos propuestos: `board`, `inputs`, `host_transport`, `host_parser`, `knx`, `mapping`, `control`, `dali_service`, `dali_phy`, `state` y `diagnostics`. Manchester y temporización son responsabilidad de PHY/FSM; no una tarea por semibit ni una UART DALI convencional.

### Recursos de MCU

El presupuesto de C8 será 64 KiB Flash y 20 KiB SRAM, coherente con el linker recibido. La identidad del módulo físico se comprobará mediante marcado, identificación de depuración y registro de memoria; no se presupone Flash extra de otras Bluepill. PA8 permite TIM1_CH1. [ST: datasheet STM32F103x8/xB](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf).

| Recurso | Propuesta a evaluar | Condiciones |
|---|---|---|
| PA0/PA1/PA4 | GPIO de contacto o ADC1 canales 0/1/4 según configuración | Muestreo periódico; ADC scan y DMA si aportan ventaja; calibración e impedancia/RC a verificar |
| PA8 TX | TIM1 CH1 mediante compare/secuencia de duraciones; evaluar DMA | Reposo alto, polaridad PHY, cierre de trama sin pulsos espurios; no usar PWM continuo como protocolo |
| PB10 RX | EXTI10 con marcas de tiempo de timer; alternativa TIM2_CH3 | Capturar flancos y nivel, tratar inversión, wrap y sobrecaptura |
| PA3 RX / PA2 candidato TX | USART2 | RX existe; conexión TX requiere decisión física. Configuración UART aún abierta |
| PA13/PA14 | SWD | Conservar depuración |
| Timer adicional | Trigger ADC, timestamps o base de HAL según reparto final | Resolver conflictos, clocks APB y canales DMA antes del .ioc definitivo |

TIM2_CH3 puede llegar a PB10 mediante remapeo; `TIM2_REMAP=10` mueve CH3/CH4 a PB10/PB11. No habilitar CH1/CH2 en PA0/PA1, ocupados por entradas. La alternativa EXTI con timer libre reduce dependencias de remapeo, pero su error depende de latencia de ISR. Para capturar ambas polaridades con timer debe definirse la configuración concreta del F1 y comprobar pérdidas al cambiar polaridad o usar captura indirecta. [ST: RM0008, AFIO y temporizadores](https://www.st.com/resource/de/reference_manual/cd00171190.pdf).

Los semibits DALI se producirán con periféricos/ISR; `vTaskDelay` y el tick sólo se usarán para actividades no críticas. El diseño deberá derivar clocks y duraciones del reloj real, incluir las ventanas de respuesta y medir su error bajo carga. Antes de fijar tolerancias se seleccionará la referencia DALI aplicable al MVP y al equipo real.

### Tareas FreeRTOS

Propuesta inicial de cuatro tareas de aplicación más Idle. Prioridades relativas: 4 mayor que 3; no son prioridades NVIC. Stacks expresados en **bytes**, a convertir a unidades `StackType_t` al configurar.

| Tarea | Responsabilidad | Entrada → salida | Prioridad | Stack inicial | Sincronización |
|---|---|---|---:|---:|---|
| DaliService | Único propietario de transacciones; FSM TX/RX, consultas, ventanas y reintentos acotados | Peticiones + eventos PHY → resultados con ID | 4 | 1536 B | Cola de peticiones, ring de flancos y notificación ISR |
| HostLink | RX/TX serial, framing, validación y despacho KNX; sin mapeo a DALI | Bytes/timeout → evento KNX; estados → mensajes host | 3 | 1536 B | Buffers UART, cola de estados, notificación de IRQ/DMA |
| Control | Procesar entradas; interpretar función KNX, arbitrar y mantener estados/mapeo | KNX + entradas + resultado DALI → petición y estado | 2 | 1536 B | Cola de eventos; propietario único del estado funcional |
| Inputs | Debounce, ADC, filtrado e histéresis | Tick de muestreo/DMA → cambios significativos | 2 | 768 B | Buffer ADC y cola de eventos; espera periódica |
| Idle | Servicios del kernel | Sin trabajo listo | 0 | 512 B | Kernel |

Diagnóstico de baja frecuencia se atiende en HostLink/Control con presupuesto de tiempo; no se agrega una tarea de logs inicialmente. Sin tarea de timers de software si no se necesitan. Empezar con objetos estáticos para hacer visible el coste y evitar fragmentación; usar API FreeRTOS directa o una capa CMSIS acordada, sin mezclar propiedad/semánticas inadvertidamente.

### Buffers, saturación y propiedad

Propuesta numérica inicial para presupuestar, sujeta al contrato UART:

- UART RX ring 512 B; máximo frame 128 B; doble slot de frame 2×128 B; TX con 4 slots de 128 B. HostLink es dueño del parser y de los slots hasta entrega al transporte/completado.
- Ring PHY: 128 eventos de 8 B (timestamp, nivel y flags), 1024 B. ISR produce, DaliService consume. Desbordamiento invalida la recepción actual, incrementa contador y espera condición de sincronismo; nunca entregar una respuesta parcial como válida.
- Cola DALI: 16 elementos de 24 B; eventos Control: 16×24 B; estados host: 8×24 B. Copia de mensajes pequeños por valor, con ID y origen. No punteros a stack ni buffers que DMA aún esté usando.
- Saturación de comandos: devolución explícita de `busy/rejected`, contadores y log; no bloquear ISR. Reservar dos lugares lógicos para consultas/recuperación evitando que una ráfaga de niveles impida diagnóstico.
- Coalescer niveles pendientes para el mismo destino: conservar el más reciente, sin sobrescribir una transacción iniciada ni órdenes con semántica de secuencia. ON/OFF conserva orden de admisión; si no hay capacidad se informa rechazo.
- Registros prescindibles pueden descartarse con contador. Estados se pueden consolidar por destino, conservando versión y validez; perder transporte invalida su vigencia en UI. Los tamaños definitivos saldrán de carga medida y del máximo frame acordado.

**Arbitraje propuesto:** FIFO global con número de secuencia asignado por Control y último valor absoluto aceptado por destino. Las entradas digitales generan eventos por cambio estable, sin reafirmar continuamente su posición. Para reóstato, proponer toma de control al cruzar el nivel vigente o superar una banda de captura tras cambio remoto; ensayar y acordar UX. Sólo DaliService inicia operaciones de bus; ningún otro módulo usa un mutex para transmitir directamente.

### ISR, prioridades y memoria

ISR: registrar marcas/flags, mover bytes o señalar final DMA; sin parsear KNX, asignar memoria, formatear logs ni esperar. Tareas: decodificar/procesar fuera de la ruta crítica. Si la ISR usa FreeRTOS, sólo API `FromISR` y `portYIELD_FROM_ISR` cuando corresponda.

Ejemplo a revisar para Cortex-M3 con cuatro bits NVIC: grouping de preempción completo, umbral lógico de API=5, IRQ que notifica a 6 o 7 y PendSV/SysTick a 15. El número menor tiene mayor urgencia. Una IRQ temporal más urgente que 5 no debe llamar al kernel; deberá usar ring propio y una interrupción diferida permitida. Distinguir constantes CMSIS sin desplazar de los valores desplazados del puerto y activar `configASSERT`. [FreeRTOS: prioridades Cortex-M](https://websitewww.freertos.org/Documentation/02-Kernel/03-Supported-devices/04-Demos/ARM-Cortex/RTOS-Cortex-M3-M4).

Presupuesto orientativo de RAM, todavía sin medición:

| Partida | Reserva |
|---|---:|
| Stacks de cuatro tareas + Idle | 5888 B |
| MSP/ISR | 1024 B |
| Rings, slots y payloads de colas anteriores | 3264 B |
| TCB, controles de colas/kernel y alineación | 2048 B |
| HAL, ADC, tablas, FSM y estados | 2048 B |
| Total planificado | 14272 B |
| Margen hasta 20 KiB | 6208 B |

El margen no es RAM libre medida ni autorización para crecer sin control. Con asignación estática, heap FreeRTOS inicialmente 0 y sin `malloc` de aplicación; revisar usos de biblioteca y la reserva de heap C histórica de 0x200. Para Flash, meta inicial ≤48 KiB de secciones cargables y ≥16 KiB de margen sobre 64 KiB, sin bootloader ni persistencia en MVP. Un diseño con heap dinámico deberá presupuestarlo nuevamente sin contar dos veces stacks/colas.

Medir con `.map`, `arm-none-eabi-size`, high-water marks de stacks, detección de overflow y fallos de asignación; si hay heap, mínimo histórico libre. Registrar máximos de ocupación de colas, pérdida de flancos y tiempo de ISR. Osciloscopio/analizador sobre TX/RX y pin de instrumentación, junto a ciclos DWT si procede, medirán jitter bajo tráfico UART, ADC y ráfagas concurrentes. Las prioridades y el margen final se justifican con esa evidencia.

### Decisión pendiente del contrato KNX/host/UART

Son tres decisiones separadas: representación del mensaje KNX, servicios ofrecidos al host y framing de transporte. Ninguna queda cerrada por esta propuesta.

| Alternativa | Ventaja | Coste/riesgo | Uso propuesto |
|---|---|---|---|
| cEMI como representación | Capturas disponibles y servicio explícito | Parser y servicios cEMI; contradice la preferencia posterior si se adopta sin revisión | Comparación y vectores de referencia |
| Telegrama KNX con representación documentada y servicios mínimos propios | STM32 conserva interpretación KNX; frontera explícita y acotada | Hay que definir campos, servicios, direcciones y adaptación reversible | Candidata para MVP tras revisar NCN5121 |
| Subconjunto fiel de interfaz host NCN5121 | Estudio cercano a una interfaz comercial | Estados, servicios, errores y temporización de host aumentan alcance; pruebas de equivalencia necesarias | Estudio/ADR antes de elegir; sin promesa de emulación compatible |

NCN5121 dispone de interfaz host UART/SPI y opciones propias; reproducir un telegrama no reproduce automáticamente esa interfaz ni KNX TP1. [onsemi: NCN5121, revisión 5](https://www.onsemi.com/pdf/datasheet/ncn5121-d.pdf).

La ADR debe cerrar: representación y endianness, operaciones receive/send/confirm/error/status, longitudes máxima/mínima, versión, delimitación/escape, integridad con algoritmo completo y vectores, ID de transacción, semántica de ACK, duplicados, orden, tiempos, baud/paridad, desconexión/reset y límites de carga. COBS o SLIP más cabecera/CRC son candidatos de framing; `SOF | LENGTH | cEMI | CHECK` no se adopta como contrato. No se fijan bytes mientras esa decisión esté pendiente.

Vectores históricos conservados: ON `2900BCE010010001010081`; OFF `2900BCE010010001010080`. Son **indicaciones** `L_Data.ind`, no solicitudes de transmisión. Cualquier publicación de retorno KNX requiere adaptar el servicio y datos de origen/destino; reenviar literalmente la indicación no constituye ese retorno.

### Mapeo y estados

Tabla candidata, no configuración aprobada:

| GA comando | Función / DPT | Destino | Conversión | Política ON | GA estado |
|---|---|---|---|---|---|
| 0/0/1 | Conmutación / 1.001 documentado | SA0, propuesta histórica | OFF y ON con comandos DALI explícitos | Elegir nivel fijo o último nivel válido; aún abierto | 0/0/2, propuesta |
| A acordar | Nivel absoluto / candidato 5.001 | SA0 | Curva KNX→nivel DALI mediante tabla/función acordada; no asumir linealidad perceptual | Definir efecto de cero y de mínimos | A acordar |

La configuración debe incluir GA, función, DPT, destino/tipo de dirección, conversión, límites, política de encendido y GA/DPT de estado. SA0 sólo puede usarse cuando el equipo esté direccionado y registrado; disponer de un driver sin dirección exige resolver direccionamiento fuera del MVP o ampliar alcance deliberadamente.

Por destino mantener `desired`, `sent`, `confirmed` y `unknown`, con timestamp, ID y validez. Enviar ON no confirma ejecución ni emisión luminosa. Una consulta soportada puede confirmar estado comunicado por el gear; la luz real requiere su propia evidencia. Tras timeout/reset/desconexión: conservar diagnóstico y pasar confirmación a desconocida, sin publicar éxito inventado. Evitar eco entre GA de mando y estado y documentar cuándo responder lecturas KNX.

MVP: un equipo DALI, ON/OFF, nivel absoluto, tres tipos de entrada probados, transporte en ambos sentidos, consulta/estado disponible y tratamiento de fallos. Ampliaciones: regulación relativa, varios destinos, grupos, escenas, commissioning propio y persistencia. No incluirlas como condición tácita para completar el MVP.

## 6. Herramientas y colaboración

| Herramienta | Verificación local |
|---|---|
| Git | Disponible, versión 2.56.0.windows.2 |
| VS Code | Disponible, versión 1.141.1 x64 |
| STM32CubeIDE | Directorio instalado `C:\ST\STM32CubeIDE_1.19.0`; no se abrió ni compiló |
| ARM GCC | Ejecutable instalado en plugins del IDE; versión 13.3.1 comprobada; fuera de PATH |
| STM32CubeProgrammer | CLI en plugins del IDE, versión 2.20.0 comprobada; sin conexión a hardware |
| KiCad | Instalado, CLI reporta 10.0.6; hubo errores de acceso a preferencias/registro bajo el sandbox. No se ejecutó ERC/DRC |
| Python | Runtime de trabajo disponible y usado para inspección; `python` no encontrado en PATH del usuario |
| GitHub | `gh` no encontrado en PATH; cuenta, autenticación y permisos remotos no verificados |
| ETS/KNX Virtual | Evidencia histórica disponible; instalación/sesión funcional actual no comprobada |

El diagnóstico de PATH no equivale a ausencia de instalación: STM32 y KiCad aparecieron al revisar sus directorios habituales. No se cambiaron PATH, preferencias ni autenticación. El entorno Python compartible del proyecto debe fijarse y recrearse, sin depender del runtime privado de esta conversación.

En la etapa de preparación: documentar importación del proyecto CubeIDE, versiones CubeMX 6.15.0/FW_F1 V1.8.7 declaradas en `.ioc`, toolchain, build Debug/Release y descarga SWD. Confirmar primero compatibilidad antes de regenerar código. VS Code podrá recomendar extensiones C/C++, Cortex-Debug y Python, con tareas que resuelvan herramientas desde PATH/variables documentadas, sin rutas personales. `launch` deberá declarar MCU, interfaz ST-Link/SWD y ELF generado; la prueba de depuración requiere hardware disponible. Estas configuraciones se crearán cuando puedan verificarse.

Flujo propuesto: ramas breves por tarea, PR revisada por otro integrante, un objetivo verificable por cambio y evidencia de prueba. No asigno áreas por nombres hasta confirmar roles actuales. Para KiCad: una persona edita PCB por turno; reservar hojas o coordinar cambios, evitar ediciones simultáneas de raíz/PCB, revisar diff y exportaciones visuales. No resolver conflictos de PCB mediante mezcla textual automática sin revisión.

Plantillas: issue con problema/criterio de aceptación/revisión afectada/dependencias; PR con cambio, razón, validación y limitaciones. Terminado significa fuentes coherentes, build/check pertinente reproducible, documentación actualizada, evidencia enlazada y revisión aprobada. Secretos y credenciales fuera de archivos y logs.

CI inicial: validar sintaxis/esquemas/configuración y ejecutar pruebas puras KNX/mapeo/framing cuando existan; añadir build ARM después de fijar dependencias y receta portable. KiCad CLI sólo cuando bibliotecas y entorno sean reproducibles, distinguiendo advertencias justificadas de errores. ETS, osciloscopio, ST-Link y gear real son pruebas de banco y no se acreditan con un runner común.

## 7. Hoja de ruta por hitos

Son hitos con puertas de aceptación, no fechas prometidas. El Gantt histórico termina el 30/11/2026; el PNG prevé recepción de PCB el 26/10. A fecha de esta revisión esas fechas no acreditan pedido, entrega ni avance.

| Hito | Trabajo | Dependencias | Criterio de aceptación |
|---|---|---|---|
| H0: base local trazable | Seleccionar destino, preservar fuentes, comparar revisiones y documentar estado | Orden de implementación local y roles/destino | Catálogo recuperable, diferencias identificadas, ninguna instantánea mezclada sin justificación |
| H1: reproducir firmware recibido | Importar copia, compilar sin cambios funcionales, revisar reloj y reposo | H0 y toolchain utilizable | Build desde fuentes con comandos/versiones/hash ELF; limitaciones y prueba PA8 documentadas |
| H2: cerrar interfaces | ADR KNX/host/UART, retorno físico, mapeo y arbitraje | Estudio NCN5121 y configuración de demostración | Contrato revisado con vectores positivos/negativos y cableado aprobado; sin semánticas ambiguas |
| H3: puesta en marcha eléctrica | Identificar lote/MPN, montaje, masas, tensiones y limitador | Placa/instrumentos disponibles y procedimiento con límites | Mediciones trazables y condiciones de operación aceptadas para esa revisión |
| H4: núcleo FreeRTOS/entradas | Objetos estáticos, scheduler, ADC/debounce, diagnóstico | H1; modos de entradas definidos | Entradas estables, memoria medida y recuperación sin bloquear; pruebas puras donde proceda |
| H5: DALI TX/RX | TIM/ISR, Manchester/FSM, consultas/timeouts | H3 y recursos MCU cerrados | Niveles, polaridad y temporización medidos; órdenes y respuesta de gear real |
| H6: host y KNX | Parser STM32 y puente PC, reconexión, estados/UI | H2 y H4 | Vectores pasan en PC y UART, captura KNX y serial correlacionadas; pérdidas explícitas |
| H7: integración y cierre | Local+KNX, retorno de estado, carga/fallos y demo repetible | H5 y H6 | Matriz completada con evidencia, instrucciones reproducibles y limitaciones declaradas |

H2 y pruebas puras pueden avanzar mientras se espera hardware; no sustituyen H3/H5. La fecha y responsables de cada hito se fijarán con disponibilidad real y el equipo, sin reutilizar porcentajes del Gantt como avance observado.

## 8. Matriz de requisitos, pruebas y evidencia

Todos los ensayos siguientes están **pendientes de ejecución en esta etapa**. El XML previo es evidencia histórica separada.

| Requisito | Prueba propuesta | Evidencia exigida | Resultado actual |
|---|---|---|---|
| R-HW-01: alimentación y masas | T-HW-01: inspección, continuidad, alimentación escalonada, configuración JP7 | Fotos, revisión/MPN, esquema de conexión y tabla de tensiones/corrientes | Pendiente |
| R-HW-02: fuente/limitador | T-HW-02: carga y pulsos controlados dentro de límites definidos previamente | Oscilogramas, corriente, temperatura y duración | Pendiente |
| R-IN-01: contacto | T-IN-01: rebote, cambios estables y modos de entrada | Señal y eventos timestamp; repetibilidad sin duplicados | Pendiente |
| R-IN-02: reóstato/analógica | T-IN-02: barrido, extremos, ruido, histéresis y toma de control | Valores ADC, referencia aplicada y nivel solicitado | Pendiente |
| R-UART-01: robustez | T-UART-01: fragmentación, concatenación, longitud inválida, integridad, basura, timeout y reconexión | Vectores automatizados y log; recuperación acotada sin aceptar frames inválidos | Pendiente |
| R-KNX-01: parser/mapeo | T-KNX-01: ON/OFF XML, GA desconocida, operación/DPT/configuración inválidos | Pruebas en PC con salidas esperadas explícitas | Pendiente; XML histórico disponible |
| R-DALI-01: TX | T-DALI-01: arranque/reposo, patrón de bits y trama completa bajo carga | PA8 y bus correlacionados, tiempos/niveles frente a límites acordados | Pendiente |
| R-DALI-02: RX | T-DALI-02: polaridad, respuesta válida/inválida, eco, ruido y timeout | Bus/PB10, eventos y resultado FSM | Pendiente |
| R-GW-01: KNX→DALI | T-E2E-01: pulsador virtual ON/OFF/nivel hacia gear real | Captura KNX, UART, DALI y respuesta funcional correlacionadas | Pendiente |
| R-GW-02: DALI→KNX | T-E2E-02: consulta/estado confirmado y publicación de retorno | Respuesta gear, mensaje host, GA de estado y UI | Pendiente; retorno físico abierto |
| R-LOCAL-01: autonomía | T-LOCAL-01: cada tipo de entrada comanda sin PC | Capturas de entrada y DALI, evidencia del gear | Pendiente |
| R-CONC-01: concurrencia | T-CONC-01: ráfagas locales/remotas, ADC, UART, logging y saturación | Orden de admisión, ocupación, pérdidas informadas y jitter | Pendiente |
| R-REC-01: recuperación | T-REC-01: reset MCU/PC, cable desconectado, ausencia de respuesta | Estados desconocidos, resincronización y ausencia de éxitos inventados | Pendiente |
| R-REPRO-01: reproducibilidad | T-REPRO-01: build y repetición por otro integrante | Versiones, comandos, hashes y acta de ejecución | Pendiente |

Cada procedimiento Markdown contendrá: **ID, objetivo, revisión de hardware y firmware, configuración, instrumentos, pasos, resultado esperado, criterio de aceptación, resultado observado, evidencia y responsable/fecha**. Mientras no se ejecute, observado será «no ejecutado», con responsable por asignar. Antes de cada ensayo se fijarán valores numéricos de aceptación y límites de interrupción pertinentes; no se completará una casilla «pasa» sin ellos.

Cada campaña guardará firmware/hash, hardware/lote/MPN, configuración de mapeo, instrumentos y ajustes, captura original, exportación consultable y logs KNX/UART/DALI con IDs correlacionables. Una prueba unitaria valida lógica; una simulación no acredita niveles eléctricos ni una luminaria funcionando.

## 9. Datos que realmente faltan

Para la primera etapa local sólo hace falta confirmar **destino del repositorio de trabajo** y si este conjunto es la fuente actual o hay cambios posteriores de código/placa en otra ubicación. El nombre puede permanecer provisional y GitHub puede esperar.

Antes de banco e integración se necesitan:

1. Estado real de la placa: recibida/ensamblada, lote, componentes efectivos y cierre del pedido/D3/borneras/sockets; mediciones o cambios posteriores si existen.
2. Equipo DALI de demostración, dirección ya configurada o método de asignación, fuentes, adaptador UART de 3,3 V, ST-Link e instrumentos disponibles.
3. Roles actuales, disponibilidad y fecha académica final. El proyecto anterior de Sistemas Embebidos es opcional y no se le atribuyeron convenciones.
4. Preferencia al revisar la ADR: qué aspectos del NCN5121 interesa reproducir y aprobación de una solución concreta para MCU→PC.

Cuenta/organización GitHub, nombre definitivo, visibilidad, colaboradores y licencia son pendientes para una etapa posterior; no bloquean el diagnóstico ni el trabajo local autorizado.

## 10. Primera etapa local propuesta para autorizar

**Alcance propuesto: preparación documental y reproducción del proyecto recibido, sin cambios eléctricos ni implementación del gateway.**

1. Crear el directorio local acordado y documentación base: README, AGENTS, contribución, catálogo de fuentes, pendientes y decisiones.
2. Copiar una sola instantánea del firmware recibido; conservar ZIP/ELF/mapa originales en archivo trazable. Reproducir compilación en copia y registrar la discrepancia de reloj como issue técnico, antes de cambiar comportamiento.
3. Comparar semánticamente BOM_READY, PCB 07/09 y copias locales; proponer revisión de trabajo con informe de diferencias, sin editar BOM/CPL/Gerbers ni declarar aprobado el pedido.
4. Preparar el borrador ADR de representación KNX, servicios host y framing UART, con los vectores XML y preguntas de decisión; no implementar todavía ambos extremos.
5. Crear matriz/procedimientos iniciales y una receta de entorno/build que otro integrante pueda seguir. Configurar VS Code sólo para acciones verificables y portables.

Entrega de esa etapa: carpeta local revisable, build reproducido o bloqueo concreto registrado, comparación de revisiones y ADR listos para revisión. Git local se inicializaría únicamente si la orden de esa etapa lo incluye. No incluye remoto, publicación, colaboradores, licencia, compra, cambios de fabricación, programación de placa ni modificaciones del protocolo aún abierto.

Este informe y los inventarios son la primera entrega de diagnóstico; la etapa anterior se mantiene como propuesta a la espera de tu orden.
