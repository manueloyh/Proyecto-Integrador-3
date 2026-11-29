# Instrucciones del proyecto

- Al retomar, leer primero [CONTINUAR.md](CONTINUAR.md) y el último estado de [BITACORA.md](Software/python/KNXBridge/BITACORA.md). El resumen enlaza arquitectura, resultados, límites y próximo ensayo; las entradas antiguas conservan su alcance histórico.

- Trabajar en español y explicar cambios y validación con claridad.
- Leer `docs/hardware/lectura-esquematicos.md`, ADR 0001 y el estado de verificación antes de modificar hardware o firmware.
- Mantener separados: presente/implementado, propuesto, medido y pendiente. Ningún cálculo nominal se presenta como medición.
- No editar ni reorganizar `SmartHome Bridge/`; es material original excluido de seguimiento.
- No mezclar instantáneas KiCad. La jerarquía activa termina en `04_POWER.kicad_sch`; `04_DALI_PSU` es histórico.
- No modificar BOM/CPL/Gerbers, sustituciones, polaridad D3 o componentes para resolver contradicciones sin orden específica.
- PA8 TX DALI activo bajo, reposo alto; PB10 RX invertido. J5 sólo alimentación. J7 lleva PA3 para el enlace bidireccional de un hilo; PA2 no tiene retorno funcional en la placa.
- Respetar GND, GND_DALI y DALI_B separados, y las condiciones de medición documentadas.
- PC transporta/adapta KNX; STM32 interpreta y mapea a DALI. El software incorporado conserva KVT v1 y TP lógico completo según ADR 0003; El perfil READY/ERROR y KVT sobre PA3 se rige por ADR0007; ver bitácora158 para alcance físico y pendientes. No adoptar NCN5121 ni otro framing por inferencia.
- Para `Software/python/KNXBridge/`, leer sus instrucciones, contexto y bitácora; mantener la separación entre regresión de software y validación experimental.
- No reemplazar firmware existente sin revisarlo. No generar semibits con el tick ni `vTaskDelay`.
- Fuentes de aplicación originales permanecen funcionalmente sin cambios en el commit de organización inicial.
- Documentar pruebas pertinentes; conservar fallos y advertencias. Pruebas en PC no validan hardware.
- No publicar, crear remoto, añadir colaboradores, hacer force-push o fusionar trabajo ajeno sin autorización que lo incluya. Commit local y ajustes reversibles de la etapa autorizada pueden hacerse autónomamente.
- No guardar secretos, rutas personales en configuraciones compartidas ni artefactos de build. Respetar licencias de proveedores sin atribuirles una licencia global propia.
