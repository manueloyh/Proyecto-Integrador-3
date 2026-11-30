# Evidencias y alcance de la entrega

Revisión documental **PI3-2026-11-30**, sobre `eb8dd3f`. Las rutas son
relativas a la raíz del repositorio. La base técnica consultada fue
`fedcac0`; el registro E07 conserva el SHA-256 del ELF cargado el 26/11.

## Evidencia incorporada

| Estado | Punto | Registro y alcance |
| --- | --- | --- |
| [x] | Configuración física de la defensa (§8.1) | [Confirmación del equipo](evidencias/configuracion-defensa.md). Cargador USB de la caja, JP7 cerrado y seis DIP en OFF en cada LCM-40DA, correspondientes a 350 mA nominales. La bitácora identifica los LED por familia Edison EPSX-HRBF. |
| [x] | Panel (§8.1) | [Frente](figuras/montaje-frente.jpg) y [dorso](figuras/montaje-dorso.jpg) en el laboratorio, 24/11. La tabla de conexiones documenta el enlace ESP32–J7 usado en la defensa. |
| [x] | Configuración de KNX Virtual y ETS6 (§7 y anexo A) | La [entrada 143 de la bitácora](../Software/python/KNXBridge/BITACORA.md) registra la instalación de KNX Virtual 2.6.1 el 25/11. El [export ETS](evidencias/ets/KV%20v2.5%20-%20demo.knxproj) acredita ETS6 build 8718 y el mapping de D4. |
| [x] | Orden KNX hacia DALI (§9) | [Extracto de E07](evidencias/knx-a-dali.tex) y [registro del ensayo integrado](../tests/results/knx-dimming-mantenido-20261126.json). Encendido, apagado, regulación mantenida y STOP observados en A y B. Los 4 s refieren al recorrido de la consigna. |
| [x] | Estado DALI hacia KNX (§9) | [Extracto de E07](evidencias/dali-a-knx.tex). Tráfico en ambos grupos de estado y confirmaciones de enlace. El registro es agregado por canal. |
| [x] | Evidencia instrumental disponible (§9.5) | [Extracto](evidencias/mediciones-dali.tex) de 18 V con multímetro entre los bornes de J6 en el P3 del 12/11, con condiciones parciales. La captura TP7 del mismo día documenta actividad del TX lógico. La lectura informada en la defensa y la observación térmica se presentan con su alcance. |
| [x] | Portada y anexo A | Integrantes y tutores cotejados con el anteproyecto. La fecha del 30/11 corresponde a esta revisión documental. El anexo distingue el estado de las evidencias y las revisiones del informe y del firmware. |

## Límites consignados en el informe

- **R07.** La traza E07 acredita tráfico de estado y confirmaciones de
  enlace. Queda sin correlacionar una operación completa de orden,
  consulta DALI, respuesta y publicación KNX.
- **R09 y R10.** La recuperación física integrada y la caracterización
  eléctrica, térmica y óptica conservan cobertura parcial. La captura de
  osciloscopio en TP7 y la lectura de multímetro en J6 corresponden al
  banco previo.
- **Configuración y gestión.** Se conserva la versión de instalación de
  KNX Virtual. No se aportó captura de «Acerca de» de la defensa, nueva
  evidencia instrumental ni devolución documentada de la contraparte.

## Mejora documental opcional

En otra revisión se puede sustituir la fotografía del panel por una
toma en que se identifiquen A, B y sus mandos, y otra en que se vea la
ESP32 con el USB hacia la PC y el enlace a J7. Acompañar un cambio de
fotos con la actualización de la leyenda del capítulo 8 y del README.
Los registros originales se conservan en `tests/results/` y en la
bitácora fuente.
