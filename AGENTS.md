# Instrucciones del proyecto

- Trabajar en español y explicar cambios y validación con claridad.
- Leer `docs/hardware/lectura-esquematicos.md`, ADR 0001 y el estado de verificación antes de modificar hardware o firmware.
- Mantener separados: presente/implementado, propuesto, medido y pendiente. Ningún cálculo nominal se presenta como medición.
- No editar ni reorganizar `SmartHome Bridge/`; es material original excluido de seguimiento.
- No mezclar instantáneas KiCad. La jerarquía activa termina en `04_POWER.kicad_sch`; `04_DALI_PSU` es histórico.
- No modificar BOM/CPL/Gerbers, sustituciones, polaridad D3 o componentes para resolver contradicciones sin orden específica.
- PA8 TX DALI activo bajo, reposo alto; PB10 RX invertido. J5 sólo alimentación. J7 sólo RX; PA2 no tiene retorno funcional existente.
- Respetar GND, GND_DALI y DALI_B separados, y las condiciones de medición documentadas.
- PC transporta/adapta KNX; STM32 interpreta y mapea a DALI. La bitácora documenta KNX TP dentro de KVT v1: conservar diseño y vectores; contrato operacional incompleto. No afirmar emulación NCN5121/TP-UART ni fuentes Python recuperadas.
- No reemplazar firmware existente sin revisarlo. No generar semibits con el tick ni `vTaskDelay`.
- Fuentes de aplicación originales permanecen funcionalmente sin cambios en el commit de organización inicial.
- Documentar pruebas pertinentes; conservar fallos y advertencias. Pruebas en PC no validan hardware.
- No publicar, crear remoto, añadir colaboradores, hacer force-push o fusionar trabajo ajeno sin autorización que lo incluya. Commit local y ajustes reversibles de la etapa autorizada pueden hacerse autónomamente.
- No guardar secretos, rutas personales en configuraciones compartidas ni artefactos de build. Respetar licencias de proveedores sin atribuirles una licencia global propia.
