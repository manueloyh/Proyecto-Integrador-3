# Bibliotecas recuperadas

Símbolo personalizado PSSI2021 y símbolos Bluepill recuperados del árbol local. Se conservan autoría/avisos disponibles, sin licencia global nueva.

Los footprints `YAAJ_BluePill_1` y `DFG0004A-MFG` se recuperaron de los elementos U1 y U3 del PCB para evitar dependencias de carpetas personales; se eliminan asociaciones de red y ubicación de placa al convertirlos en biblioteca. Revisar advertencias de concordancia antes de actualizar footprints desde biblioteca: esa actualización no se hizo automáticamente.

Tablas usan `${KIPRJMOD}`. El PCB conservó sólo cambios en URI 3D, no geometría eléctrica. Los modelos 3D Bluepill referenciados no se recuperaron como modelos utilizables en esta etapa; sus rutas relativas esperadas quedan bajo `models/STM32_Blue_Pill/`. Un modelo faltante no cambia las redes, pero limita la validación visual del montaje.
