# Fondo v8 de la sala central

El lienzo frontal corresponde a **8400 × 3900 cm** y se exportó a **4096 × 1902 px**. El borde inferior se alinea con el piso y el superior con el techo. Las cuatro imágenes comparten encuadre, orientación y origen. El eje X avanza hacia la derecha y la cámara mira de +Y hacia −Y. La escena se reconstruyó con geometría facetada a partir de las tres capturas de `referencia/`.

## Capas de atrás hacia delante

| PNG en `capas/` | Modo | Contenido | Y relativo al muro | Desplazamiento en la vista |
| --- | --- | --- | ---: | ---: |
| `capa0_fondo.png` | RGB opaco | Muro de hormigón, juntas, registros y luz ámbar difusa, con bruma azul grisácea. | 0 cm | 0 px |
| `capa1_media_lejana.png` | RGBA binario | Columnas, travesaños, conducciones verticales y gabinetes de servicio en tonos atenuados. | +150 cm | −26 px |
| `capa2_media.png` | RGBA binario | Luminarias, cañerías roja, amarilla y azul, válvulas, ducto diagonal verde petróleo, señales de peligro y tres generadores amarillos. | +375 cm | −65 px |
| `capa3_cercana.png` | RGBA binario | Dintel, tubo superior, escuadras y pilares laterales. El centro queda abierto para que se lean las plataformas. | +810 cm | −141 px |

Las distancias son un punto de partida y se miden hacia la cámara desde el muro. Mantén las cuatro capas detrás de la geometría jugable. El piso, las plataformas, las barandas, los ascensores, las pasarelas eléctricas y los tubos de entrada y salida corresponden a la escena 3D.

## Comprobación y montaje

- `vista_capas_v8.png` muestra las cuatro capas alineadas.
- `vista_paralaje_v8.png` usa el mismo lienzo y simula un avance de cámara hacia +X. Los valores de la última columna indican cuánto se corrió cada plano hacia la izquierda respecto del muro.
- Con cámara ortográfica, la separación en Y por sí sola conserva la proyección lateral. Aplica un desplazamiento en X por capa según el movimiento de cámara, con una amplitud creciente hacia la capa cercana. Con perspectiva, comprueba la escala y el registro desde la cámara del nivel.
- En la prueba, el desplazamiento deja visible una franja del muro en el borde derecho. En el juego, limita el recorrido visible de los planos o deja margen lateral suficiente para el desplazamiento máximo. Mantén el anclaje vertical común para conservar la alineación con piso y techo.
- Los halos difusos están integrados en el muro opaco y las luminarias están en el plano medio. Un desplazamiento extremo hará visible la separación entre ambos. Si eso ocurre en juego, reduce el desplazamiento del plano medio o sustituye el halo por iluminación que acompañe a las luminarias.
- Las capas transparentes contienen alfa 0 o 255. Usa alfa enmascarado para mantener los recortes y comprueba sus bordes con los mipmaps a la distancia real de cámara. Las vistas son comprobaciones 2D.
