# Configuración del sistema

La tabla requerida está definida en [Arquitectura V1, secciones 14 y 16](../../docs/architecture/SHBRIDGE_V1_ARQUITECTURA_FIRMWARE.md). No hay todavía un archivo ejecutable completo para dos equipos.

- Banco comprobado de un canal: 0/0/2 es comando ON/OFF y 0/0/3 feedback de D4 CH4. 0/0/1 es una referencia anterior.
- V1 requiere por equipo siete objetos: CMD_ONOFF, CMD_BRIGHTNESS, STATE_ONOFF, STATE_BRIGHTNESS, ONOFF_VALID, BRIGHTNESS_VALID y FAULT. Las GAs faltantes quedan UNCONFIGURED; no ocupar las de otros canales demo por inferencia.
- Identificar las dos direcciones cortas DALI reales, distintas, antes de habilitar TX individual. SA0/SA1 no son defaults confirmados.
- Completar calibración ADC/reóstato, IA del túnel, perfil DALI y contrato de control READY antes de habilitar cada integración.

La configuración inicial será central y estática; sin persistencia ni provisión remota en V1. Una configuración incompleta debe fallar explícitamente/inhibir el canal, nunca transmitir a dirección cero por defecto. No incluir rutas personales ni secretos.
