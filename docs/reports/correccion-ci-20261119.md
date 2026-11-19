# Corrección de compilación de las pruebas P3 en Linux — 19/11/2026

La ejecución [44560763992](https://github.com/manueloyh/Proyecto-Integrador-3/actions/runs/44560763992)
falló después de publicar el informe LaTeX en `98fab79`. El push se completó;
falló el paso `python tools/test_p3.py --cc cc`. La verificación de hardware
y las 18 pruebas Python habían pasado en ese mismo runner.

## Causa y cambio

En `TIM2_IRQHandler`, la escritura `TIM2->SR = ~TIM_SR_CC3OF` utiliza una
constante CMSIS con sufijo `UL`. En el modelo LP64 de Linux, `unsigned long`
tiene 64 bits y su complemento no cabe en el registro de 32 bits. GCC lo
rechaza por conversión con desbordamiento al compilar con `-Werror`.

Se convierte la máscara a `uint32_t` **antes** de complementarla. La escritura
mantiene la semántica del registro: cero en CC3OF para limpiar esa bandera y
unos en los restantes bits. Se conservan las advertencias como errores y
se agrega un caso al test del ISR con CC3OF y otra bandera pendiente.

## Validación realizada

- Compilación cruzada de la prueba de captura para `x86_64-linux-musl`
  (LP64), con Zig/Clang 18.1.6: la fuente anterior reproduce el error de
  conversión; la corregida compila con `-Wall -Wextra -Werror -Wpedantic`.
- Pruebas nativas en Windows: 4337 comprobaciones de protocolo/commission,
  58000 del ISR real con registros simulados y 61 de control local aprobadas.
- Verificación de archivos de hardware: 55 componentes, 135 pads y cuatro
  hojas; las 18 pruebas Python raíz también pasan.
- Builds ARM GCC 13.3.1 de P3 y de la aplicación local: aprobados con
  advertencias tratadas como errores. Se generan mediante `tools/build_p3.py`
  y su opción `--local`, sin programar la placa.

Los productos y reportes regenerables quedan en `build/`, excluidos de Git.
La compilación cruzada LP64 comprueba compilación, no ejecución de ese objeto
Linux. Las comprobaciones no constituyen un nuevo ensayo físico del bus.
El estado remoto de cada revisión se consulta en GitHub Actions.
