# Lista de compras — panel SmartHome Bridge

Consulta: **29/10/2026**, Uruguay. Vinculada al [informe de construcción](panel-demostracion.md). Precios publicados de referencia, sin sumar monedas distintas; confirmar precio, stock, retiro, cortes y flete al comprar. No se realizaron compras ni se contactó a vendedores.

## Lista principal solicitada

| Pieza | Cantidad total del montaje | Producto / proveedor local | Precio unitario consultado | Qué comprar / confirmar |
|---|---:|---|---:|---|
| Esclavo DALI de corriente constante | 2 | [Mean Well LCM-40DA — Tecnobox en Mercado Libre](https://www.mercadolibre.com.uy/fuente-alimentacion-multiple-acdc-2100v-105a--tecnobox/up/MLUU2685757944) | USD 33,18, ficha indexada | Completar hasta 2 descontando el existente. Exigir etiqueta **LCM-40DA** y terminales DALI; no aceptar LCM-40 común. Confirmar stock y precio. La publicación informa 24 W, discrepancia con los 42 W máximos de la ficha oficial; manda el modelo exacto y su ficha. |
| LED COB | 2 | [Edison EPSXHRBF, 24 W — Tienda Montevideo](https://tienda.montevideo.com.uy/shop/product/epsxhrbf-chip-de-led-edison-24w-24659) | USD 11,00 | Completar hasta 2 descontando el disponible. Pedir mismo código y color; comprobar 700 mA, tensión y dimensiones. La descripción comercial mezcla potencias. |
| Difusor y soporte | **2** | [Plafón redondo E27 Casa Bonita, Sodimac, código 169359X](https://www.sodimac.com.uy/sodimac-uy/product/169359X/plafon-redondo-1-luz-e27/169359X/) | **UYU 189**; dos = **UYU 378** | Se compra el plafón completo para adaptar tulipa/fijación al COB. Tabla: Ø20 cm, alto 6,5 cm; verificar producto real porque el texto dice Ø30 cm. No conectar el E27 a red. Precio visto en la página del navegador; entrega depende de ubicación. |
| MDF melamínico blanco | **1 placa** | [Plakards, 180 × 60 cm × 18 mm, Mercado Libre](https://www.mercadolibre.com.uy/corte-placa-melaminico-blanco-18-mm-de-180-x-60-plakards/up/MLUU2444463610) | **UYU 990** | Pedir panel de **100 × 60 cm** y dos pies de **40 × 10 cm** del sobrante; cotizar cortes y cantos. La publicación permite compra pero pide consultar stock. Retiro en Unión, Montevideo; su descripción anuncia flete de UYU 980, a reconfirmar. |
| Aluminio para dos disipadores caseros | **1 retal → 2 placas** | [Barcia e Hijo, chapa de aluminio con corte a medida](https://barcia.com.uy/producto/chapas-de-aluminio-medidas-2000mm-x-1000mm/) | **A cotizar** | Pedir **410 × 200 × 6 mm**, para obtener dos placas de 200 × 200 × 6 mm. Publica espesor de 6 mm y corte a medida, no precio/pedido mínimo para este retal. Es candidato de prototipo: capacidad para 24 W pendiente de ensayo. |

Los precios de Sodimac y MDF se comprobaron en sus páginas mediante navegador; el del driver procede de la ficha indexada y necesita reconfirmación. No confundir una publicación visible con una reserva de unidades.

Si ya hay **un driver y un LED**, el faltante principal es **1 driver + 1 LED + 2 plafones + 1 placa MDF + 1 retal de aluminio**. El inventario exacto está pendiente de recuento.

Subtotal conocido del faltante en ese escenario:

- **UYU 1.368**: MDF 990 + dos plafones 378.
- **USD 44,18**: un LCM-40DA 33,18 + un LED 11,00.
- Faltan aluminio, cortes, cantos, envíos y accesorios. No es un presupuesto completo.

## Pedido concreto del aluminio

Proveedor: **Antonio Barcia e Hijo, Cuareim 1670, Montevideo**, teléfonos comerciales publicados **2908 3738 / 2908 1170**. Su catálogo ofrece chapa maciza de 4 y 6 mm, entre otros espesores, y cortes a medida.

Texto para cotizar, sin enviar aún:

> Necesitamos un retal de aluminio macizo de 410 × 200 × 6 mm para obtener dos placas terminadas de 200 × 200 × 6 mm. ¿Pueden vender esa cantidad y entregar los dos cortes planos y desbarbados? Indicar aleación, precio final, costo de corte, plazo y pedido mínimo. Es para apoyar un LED COB por placa, así que necesitamos una cara plana sin pintura.

La medida incluye margen para sierra/terminación. No comprar chapa compuesta con núcleo plástico, acero aluminizado ni un perfil angosto para tira LED como sustituto. Tampoco se recomienda comprar una barra completa de varios metros si el proveedor acepta el retal.

**Límite de la selección:** se encontró un proveedor local que anuncia el material y el servicio, no una oferta cerrada de ese retal ni el mínimo térmico demostrado. La propuesta reserva 20 × 20 cm por LED y requiere la prueba descrita en el informe. Si el pedido mínimo excede el retal o la prueba falla, revisar la compra antes de fabricar el segundo montaje.

## Accesorios necesarios para terminar el montaje

Estos renglones no integran los subtotales anteriores. Reutilizar existencias y elegir medidas con los componentes reales.

| Cantidad orientativa | Elemento | Criterio |
|---:|---|---|
| 1 | Fuente S25-24, 24 V / 25 W | Ya descrita por el usuario; descontar si está disponible. Borne PE conectado, bornes cubiertos, aislamiento de salida verificado |
| 1 | Cargador USB aislado 5 V y cable Micro-USB | Para lógica por J5; descontar si existe; coordinar JP7/Bluepill/ST-Link |
| 1 | Caja de distribución DIN | [Referencia local PF08, 8 módulos](https://mangusi.com.uy/catalogo/caja-tableplast-8-modulos_PF_08); dimensionar protecciones y entradas antes de elegir |
| Según montaje | Envolventes o tapas de bornes y guardas ventiladas | Drivers, S25-24, toma del cargador y superficies calientes protegidos; no encerrar todos los equipos en la caja DIN |
| 1 juego | Corte general, protección, borneras L/N/PE, cable de entrada y prensaestopas | Selección por quien arme la red de 230 V; conexión en paralelo a los cuatro equipos |
| 2 + 1 | Switches de contacto seco y potenciómetro con perilla | Confirmar existencias. Potenciómetro como reóstato compatible con entradas de la carrier |
| 1 envase pequeño | Pasta térmica | No usar adhesivo común entre COB y aluminio |
| 2 juegos | Fijación del COB y separadores del aluminio | Agujeros y tornillos según LED real, arandelas que no cortocircuiten contactos; dejar aire a ambos lados |
| 4 | Escuadras reforzadas para los pies | Dos por pie; tornillería compatible con 18 mm de tablero |
| 4 | Apoyos de goma | Base del soporte |
| 1 juego | Separadores de PCB, tornillería, pasacables, canaletas y bridas | Replantear ambas caras antes de perforar |
| Según recorrido | Cable bus y cable de salida LED | Propuesta bus corto: par 0,75 mm² con aislamiento adecuado y compatible con borneras; comprar metros después de trazar recorridos. Identificar y separar de red |

## Antes de cerrar las compras

1. Contar las unidades existentes: no volver a comprar los LED que se quiere aprovechar.
2. Comprobar el plafón físicamente, en particular tulipa desmontable y espacio de adaptación; si no se puede inspeccionar, probar uno antes de comprar el segundo.
3. Confirmar con Plakards stock, cortes y costo de retirar o enviar.
4. Obtener cotización del retal; validar una luminaria con medición térmica antes de aceptar el tamaño como definitivo.
5. Completar el presupuesto eléctrico y mecánico con las envolventes reales.
