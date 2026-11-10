# Pruebas nativas del núcleo C

Ejecutar desde raíz: `python tools/test_firmware_core.py --cc gcc`.
Requiere Python 3.11+ y un compilador C nativo. Alternativas Windows y ARM en
[firmware/stm32/README](../../firmware/stm32/README.md).

`test_core.c` compila las mismas fuentes App que consumirá STM32. No reimplementa
el firmware en Python. El runner genera un header de vectores a partir de fixtures
históricos y los cinco frames de §19 de arquitectura V1. Comprueba cada frontera
de fragmentación, CRC y bytes de retorno. Un fallo de CHECK termina con código 1,
archivo y línea. `-Wall -Wextra -Werror -Wpedantic` convierte warnings en fallo.

Cobertura actual:

- Fronteras de bandas y DPT; observación fuera de banda y MASK.
- Arranque sin toggle, rebote y ambos sentidos; cuatro muestras ADC, saturación,
  calibración inválida y estabilización de frontera.
- Arbitraje de dos equipos, brillo mientras OFF, takeover POT, acumulación,
  misma banda, revisión uint32, resultados obsoletos/duplicados/contradictorios.
- Planner: alternancia, operación activa no interrumpida, consultas comprometidas,
  expiración y wrap temporal.
- KVT: fragmentación en todos los puntos de ocho fixtures, concatenación, SYNC
  en payload, corrupción/recuperación, timeout y basura determinista de 50000 bytes.
- TP estándar Read/Write/Response, checks, mapping, DPT y GAs incompatibles.
- Sesión lógica: no órdenes antes de READY, correlación anterior rechazada,
  reconexión y TYPE 04/05 que no producen actuaciones.
- Cadena software de dos canales: TP/KVT fragmentado → deseado → forward DALI →
  observación **inyectada** → Response de banda. No conecta UART ni esclavos.

No es cobertura completa A01–A28: quedan ejecutor DALI, PHY backward/tiempos,
RTOS, UART/DMA, TX_CON, publicaciones y HIL. Los checks del bucle de basura no
son 50000 escenarios funcionales independientes. CI incorpora este runner con GCC;
su resultado remoto solo existe después de ejecutar el workflow.
