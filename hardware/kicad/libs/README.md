# Bibliotecas recuperadas

Símbolo personalizado PSSI2021 y símbolos Bluepill recuperados del árbol local. Se conservan autoría/avisos disponibles, sin licencia global nueva.

Los footprints `YAAJ_BluePill_1` y `DFG0004A-MFG` se recuperaron de los elementos U1 y U3 del PCB para evitar dependencias de carpetas personales; se eliminan asociaciones de red y ubicación de placa al convertirlos en biblioteca. Revisar advertencias de concordancia antes de actualizar footprints desde biblioteca: esa actualización no se hizo automáticamente.

Tablas usan `${KIPRJMOD}`. El PCB conservó sólo cambios en URI 3D, no geometría eléctrica. En la primera importación no se habían extraído los modelos Bluepill; la segunda los restauró desde los ZIP catalogados bajo `models/STM32_Blue_Pill/`. En otra máquina se deben restaurar mediante la receta indicada abajo. Su presencia no valida la mecánica ni el montaje.

Actualización: seis WRL referenciados se localizaron en ZIP de Packages3d y restauraron localmente. Ignorados por Git; receta tools/restore_bluepill_models.py y manifiesto import-20261022/bluepill-models.json. No valida montaje mecánico.
