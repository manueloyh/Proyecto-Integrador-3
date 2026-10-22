# Colaboración

Crear ramas cortas por tarea (`docs/...`, `firmware/...`, `hardware/...`, `tests/...`). Describir problema y criterio de aceptación antes de ampliar alcance. Una PR debe explicar cambio, razón, validación y límites; revisión por otro integrante antes de integrar.

Para KiCad, coordinar quién edita el PCB y la raíz; repartir hojas cuando sea posible. No resolver conflictos geométricos con mezcla textual automática. Adjuntar PDF y comprobar conectividad/ERC/DRC según el cambio. Los componentes reales, BOM y posiciones requieren revisión específica de montaje.

Una tarea termina con fuentes coherentes, verificación pertinente reproducible, documentación actualizada y evidencia enlazada. Los ensayos de banco indican revisión de hardware/firmware, instrumentos, responsable y fecha. No asignar roles actuales basándose únicamente en el Gantt histórico.

No versionar `build`, preferencias locales, credenciales ni copias masivas de materiales. No cambiar una liberación de fabricación existente: crear otra revisión identificada.
