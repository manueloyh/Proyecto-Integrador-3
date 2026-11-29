# SmartHome Bridge

**Gateway KNX–DALI para dos luminarias con control local autónomo.**

Proyecto Integrador 3 · Ingeniería en Electrónica y Telecomunicaciones · Universidad ORT Uruguay

SmartHome Bridge conecta una instalación simulada en KNX Virtual con un bus DALI físico. Permite encender, apagar y regular cada luminaria desde KNX. Dos selectores y un potenciómetro permiten ajustar las luces desde el panel, incluso con la PC desconectada.

**[Informe técnico](informe/README.md)** · **[Bitácora de desarrollo en PDF](output/pdf/SmartHome-Bridge-Bitacora.pdf)** · **[Puesta en marcha](docs/firmware/knx-virtual-serial.md)**

![Frente del panel de demostración con dos luminarias y mandos locales](informe/figuras/montaje-frente.jpg)

*Vista frontal provisional del panel de demostración, tomada en el laboratorio el 24/11/2026.*

## Cómo funciona

~~~mermaid
flowchart LR
    KV["KNX Virtual · D4"] <-->|"KNXnet/IP"| PC["Adaptador Python"]
    PC <-->|"USB serie · SB / KVT"| ESP["ESP32-WROOM"]
    ESP <-->|"UART de un hilo · J7"| STM["STM32F103 · FreeRTOS"]
    LOCAL["Dos selectores y un potenciómetro"] --> STM
    STM <-->|"Bus DALI · J6"| LIGHTS["Dos drivers LCM-40DA"]
~~~

La PC adapta los telegramas de KNX y los envía por la ESP32. La STM32 interpreta las direcciones de grupo, aplica la prioridad local por luminaria y ejecuta las órdenes DALI. El estado de los drivers vuelve a KNX Virtual como feedback ON/OFF.

| Luz | Driver DALI | KNX Virtual | Encendido y apagado | Regulación | Estado |
| --- | --- | --- | --- | --- | --- |
| A | 0 | D4 CH4 | 0/0/2 | 0/0/14 | 0/0/3 |
| B | 1 | D4 CH5 | 0/0/6 | 0/0/7 | 0/0/8 |

## Qué se comprobó

- Control local autónomo de ambas luces. J2 selecciona A y J1 selecciona B. Al deseleccionar una luz conserva su consigna.
- Encendido, apagado y regulación independiente de A y B desde KNX Virtual. Mantener pulsado cambia el brillo y soltar detiene la consigna.
- Recepción de feedback en ambos grupos KNX y confirmaciones de enlace. La traza correlacionada por operación sigue pendiente.
- Regresiones automatizadas del protocolo, el enlace y el firmware. La recuperación integrada ante fallos y la caracterización eléctrica, óptica y térmica tienen cobertura parcial. El alcance usa KNX Virtual y deja KNX TP1 físico y las escenas como ampliaciones.

[Ensayo integrado y sus límites](tests/results/knx-dimming-mantenido-20261126.json) · [Resultados del informe](informe/capitulos/09_validacion.tex)

## Código y documentación

La carpeta [Software/](Software/README.md) reúne todo el código desarrollado.

| Ubicación | Contenido |
| --- | --- |
| [Software de PC](Software/python/README.md) | Arranque del puente, comunicación serie y adaptador KNX/Python en [KNXBridge](Software/python/KNXBridge/README.md). |
| [Firmware STM32](Software/firmware/stm32/) | Proyecto CubeIDE. Gateway_Debug integra el sistema, Local_Debug aísla los mandos y P3_Debug sirve para pruebas y direccionamiento DALI. |
| [Firmware ESP32](Software/firmware/esp32_bridge/README.md) | Puente USB–UART en MicroPython. |
| [Hardware KiCad](hardware/README.md) | Esquemas, PCB y librerías de SHBRIDGE1.0. [Esquemáticos en PDF](hardware/exports/recovered-20260907/SHBRIDGE1.0.pdf). |
| [Documentación técnica y de desarrollo](docs/README.md) | Guías, decisiones de ingeniería, bitácoras originales, comparación con el Gantt y evidencias. |
| [Pruebas](tests/README.md) | Regresiones, vectores y procedimientos de banco. |

El [export de ETS6](informe/evidencias/ets/KV%20v2.5%20-%20demo.knxproj) conserva la configuración de D4. Para repetir el ensayo, seguí la [guía de puesta en marcha](docs/firmware/knx-virtual-serial.md) desde el montaje hasta la verificación de ambas luces.
