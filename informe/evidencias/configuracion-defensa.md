# Configuración física de la defensa

Confirmación de Manuel Oyharzabal del 30/11/2026, durante el cierre
documental del informe.

- La STM32 se alimentó desde el módulo cargador dentro de la caja de
  alimentación unificada, con JP7 puenteado. En SHBRIDGE1.0, J5 y JP7
  llevan los 5 V del cargador a la entrada de alimentación del módulo.
- Los dos Mean Well LCM-40DA se usaron con sus seis selectores DIP en
  posición baja. La tabla DIP de la ficha del fabricante asigna
  **350 mA nominales** a la configuración con los seis selectores en
  OFF. [Ficha del LCM-40DA](https://www.meanwell.com/Upload/PDF/LCM-40DA/LCM-40DA-SPEC.PDF)
- La entrada 028 de la bitácora identifica dos LED Edison EPSX-HRBF
  entre los materiales del banco. Se conserva ese nivel de identificación.

El [ensayo integrado del 26/11](../../tests/results/knx-dimming-mantenido-20261126.json)
documenta la actuación de A y B. La confirmación del montaje es posterior
al ensayo y registra la configuración informada por el equipo.
