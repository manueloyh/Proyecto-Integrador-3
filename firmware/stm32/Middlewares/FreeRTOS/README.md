# FreeRTOS Kernel V11.1.0 (subconjunto sin modificaciones)

Origen oficial, tag fijado: https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V11.1.0.
Se incluyen tasks.c, queue.c, list.c, include/, portable/GCC/ARM_CM3/ y LICENSE.md.
Se omite el wrapper deprecado `include/StackMacros.h` para evitar colisión de
mayúsculas/minúsculas con `stack_macros.h` en Windows. El kernel utiliza el segundo.
Los 28 archivos upstream se conservan byte por byte. `UPSTREAM.json` registra URL
del ZIP, hash SHA-256 del archivo completo y hash de cada archivo seleccionado.
`tools/build_firmware_v1.py` comprueba todos esos hashes antes de compilar.

Licencia MIT y avisos de autores en [LICENSE.md](LICENSE.md). Esta licencia aplica
al kernel; no establece una licencia global para materiales del proyecto.

Solo asignación estática. No se incorpora heap_*.c, timers.c, event groups ni
stream buffers. Configuración y adaptadores propios están en Platform/ y App/Tasks/.
Para actualizar versión: revisar cambios/port/licencia, regenerar manifiesto y
repetir pruebas y mapa de memoria; no editar el kernel para ocultar un fallo local.
