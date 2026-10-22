# Incorporación del ZIP de Descargas del 22 de octubre

Fuente: `proyecto 3-20261022T222744Z-1-001.zip`, 500348948 bytes, SHA-256 `50df91585ebab717fb165e92c14be6bee9d8e346a111c193a36585c9e3245272`. Se excluyeron 103 archivos de Embebidos: no se abrieron, extrajeron ni incorporaron sus miembros. El hash del contenedor identifica el ZIP completo sin inspeccionar el contenido excluido.

## Cobertura

2022 archivos regulares, 1919 dentro del alcance. Se calcularon sus hashes: 1912 coinciden con contenido del árbol anterior; otros dos PDF coinciden con miembros del expediente. Quedan cinco contenidos nuevos: cuatro documentos propios y AN1465 como referencia externa. También se inspeccionaron catálogos de los 37 ZIP internos permitidos: 19 contenidos ZIP distintos, 18 de modelos y uno de firmware. No se ejecutaron programas/scripts recibidos ni dependencias de auditoría.

El manifiesto de miembros permitidos y destino está en `resources/archive/import-20261022/manifest.json`; catálogo anidado en `nested-packages.json`. No se agregó al Git el ZIP de 500 MB, caches, dependencias ni Git internos.

| Material | Hallazgo y destino |
|---|---|
| Bitácora KNX/Python, 33995 bytes | Original `bitacora-knx-python.md`; síntesis KVT y ADR 0002 actualizada |
| Conversación 13_10, 7793 bytes | Original archivado; propuestas PWM y estudio histórico de gear/LED |
| Word, 30908 bytes | Fragmento main con modo ráfagas=0, sin clock/init completos; archivado y transcrito, no aplicado |
| XLSX, 10637 bytes | 20 registros de BOM exploratoria AN1465 idénticos por referencia/valor a BOM Uruguay histórica, distinto contenedor/presentación/orden. Variante archivada, no BOM actual |
| AN1465, 794971 bytes | Microchip, 2012, 14 páginas. Antecedente del PHY/Manchester y BOM exploratoria; catálogo/hash/enlace, sin reemplazar diseño TI ni redistribuir el PDF íntegro en esta revisión |
| Guía KNX de Bitácora | Idéntica por hash a la guía disponible; el nombre de carpeta no la hace posterior a KVT |
| Quick Start y DALI Click | Idénticos a fuentes 014/015 del expediente; no duplicados |
| STM32, LM2596 y PDFs de auditoría | Ya presentes; reaparecer LM2596 no lo reincorpora a la alimentación vigente |
| KiCad y montaje | Contenido ya recibido; sin cambios ni mezcla de instantáneas eléctricas |
| ZIP CubeIDE | Hash idéntico `e723e8158e05bab48798269644c2f0a831285d3f0c5c84078f0f603d6f9cf5c1`; no es firmware posterior |

## Cambio de comprensión

Ahora hay una bitácora que **reporta desarrollo y pruebas del lado PC**, usando XKNX y KVT v1 definido. Se conserva la decisión TP dentro de KVT; deja de tratarse cEMI por UART como opción predeterminada.

La bitácora menciona cinco archivos Python; ninguno está en el ZIP permitido ni el firmware anidado. **Hay implementación descrita, pero no fuentes recuperadas** para ejecutarla o migrarla. Los ensayos KNX Virtual→Python son evidencia documental, sin nuevos logs/capturas independientes. No prueban UART, STM32 ni DALI real.

Se recalcularon checks KNX, tres CRC16 KVT y corrupción: coinciden. Se añaden fixtures/tests offline de documentación, no puente o parser de producción inventados.

## PWM y banco

La conversación propone cuadrada continua suponiendo TIM1=72 MHz; la fuente sigue con HSI=8 MHz, PSC=59, ARR=999. **La discrepancia 1200/133,33 Hz no queda resuelta**. Word usa ráfagas y main recibido continuo; no demuestran versión cargada, medición o frecuencia real. No se reemplazó main ni se ejecutaron instrucciones del chat.

LCM-40DA aparece como candidato histórico de gear DALI y se discuten LED de corriente constante. No hay comprobante de compra, etiqueta, LED seleccionado ni ensayo de ese banco. Precios/stock y afirmaciones comerciales no se revalidaron; no son disponibilidad actual ni autorización de compra. Se registra candidato con identificación real pendiente.

## Recursos 3D

ZIP de bibliotecas contienen seis WRL Bluepill con los nombres exactos referenciados por el PCB portable. Restaurados localmente en `hardware/kicad/libs/models/STM32_Blue_Pill/`, total 54371935 bytes. No valida mecánica/orientación ni cambia la selección de variante del PCB.

Los modelos grandes son recursos restaurables ignorados por Git. `bluepill-models.json` conserva miembro/hash/destino; `tools/restore_bluepill_models.py` repite extracción desde el ZIP verificando integridad, sin abrir Embebidos. STEP y otras variantes quedan catalogados sin duplicarlos en historial.

## Verificación y límites

La verificación de fuentes/PCB vuelve a pasar: 55 componentes, 135 pads y cuatro hojas coherentes; 90 fuentes importadas preservadas. Los seis tests offline KVT pasan, incluida la referencia CRC 123456789→29B1 y la corrupción documentada. La receta de modelos confirma los seis archivos por hash y no sobrescribe modelos locales distintos. Firmware/hardware activos no cambian; no se recompilaron sin una modificación que lo requiera. Advertencias KiCad anteriores siguen documentadas; no se declara nueva liberación ni ensayo eléctrico.

Próximo paso: recuperar scripts KNX originales, completar contrato operacional KVT, definir topología/identidad KNX y retorno físico. Así se retoma el desarrollo sin borrar lo aprendido por el equipo.
