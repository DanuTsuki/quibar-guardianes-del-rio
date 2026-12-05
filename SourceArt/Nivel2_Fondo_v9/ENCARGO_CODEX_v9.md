# Encargo v9: que las tuberías y sus conexiones tengan sentido (sala central del nivel 2)

## Mensaje del usuario (textual)
> "Dile a Codex que los tubos tengan un sentido, que las conexiones tengan sentido. Veo tubos rectos que no llegan a ningún lado.
> Analiza bien y dale mi mensaje detallado."

## Punto de partida
Se parte del resultado **v8** (copiado en `referencia/v8_capas/` y `referencia/v8_vista_capas.png`). La v8 está bien en estilo, colores,
muro, lámparas, columnas, generadores y separación en capas: **eso se mantiene**. Lo que falla es la **lógica de las tuberías**:
hay tubos que empiezan o terminan en el aire, bajadas que no llegan a nada, el ducto verde que se corta flotando y generadores que
no reciben ni entregan nada. Una central hidroeléctrica real es un sistema: cada tubo **viene de algo y va a algo**.

Los mismos fallos de la sala 3D de referencia (`referencia/sala_central_completa.png`) no se deben copiar: el fondo tiene que corregirlos.

## Problemas detectados en la v8 (ver `referencia/v8_problemas_marcados.png`, círculos numerados)
Coordenadas en píxeles de la imagen de 4096 × 1902 (aprox.).

1. **Bajada roja izquierda (x≈310):** nace debajo del ducto verde sin codo ni te visible que la una a la cañería roja horizontal. No se entiende de dónde sale.
2. **Bajada amarilla (x≈1620, termina en y≈1370):** baja desde la línea amarilla y **se corta en el aire** a media pared. No llega a ningún equipo.
3. **Válvula naranja (x≈1620, y≈970):** queda medio tapada por el ducto verde, flotando, sin cañería clara.
4. **Cañería azul (empieza en x≈2240, y≈960):** **nace de la nada** en mitad del muro (extremo abierto) y corre hasta el borde derecho.
5. **Ducto verde inferior (termina en x≈2770, y≈1750):** se mete detrás del generador 1 y **termina cortado** detrás del generador 2, sin brida ni conexión.
6. **Ducto verde superior (termina en x≈3290, y≈1510):** **termina en un corte abierto flotando** a media altura, al lado del generador 2, sin unirse a nada.
7. **Generador 3 (x≈3750):** no recibe ningún ducto ni entrega nada; los tres generadores están "sueltos", sin cables, ni ductos, ni bridas.
8. **Bajante gris (x≈420, nace en y≈950):** aparece en mitad del muro sin origen.
9. **Bajante gris (x≈1830, nace en y≈1050):** igual, nace de la nada detrás del ducto verde.
10. **Cañerías roja y amarilla en el borde derecho (x≈4030):** se cortan contra el borde de la imagen sin pasamuros ni codo.
11. **Cañerías roja y amarilla en el borde izquierdo (x≈80):** igual, salen del borde sin brida ni pasamuros.
12. **Bajada roja al piso (x≈310, y≈1880):** llega al piso sin brida, válvula de pie ni equipo; simplemente se corta.

Las bajantes grises de x≈2715 (desde la válvula verde) y x≈3750 (desde la azul) sí tienen origen. Para que tengan sentido completo,
deben llegar abajo a un equipo (generador, bomba o gabinete), no solo al piso.

## Qué se pide: un circuito que se entienda
Rediseñar **solo el recorrido de las tuberías** (capas 1, 2 y 3; el muro de la capa 0 puede quedar igual) para que cada una tenga
**origen → recorrido → destino**, con uniones visibles. Que un niño mirando el fondo pueda "seguir con el dedo" el agua y la energía.
Propuesta de sistemas (respetar los colores que ya tiene la sala):

| Color | Qué es | Origen | Destino |
|---|---|---|---|
| **Verde petróleo (ducto grande)** | Tubería de presión: agua del embalse hacia las turbinas | Entra por el muro arriba a la izquierda con un **pasamuros/brida grande** (anillo ancho contra el muro) | Baja en diagonal y se reparte con un **colector** (tubo que corre horizontal sobre los generadores o detrás de ellos) en **tres ramales**, uno por generador. Cada ramal termina en una **brida atornillada** en el costado o la parte de arriba de su generador (la "caja de la turbina"). Si se quiere mantener dos ductos diagonales, que se unan en el colector, no que terminen sueltos. |
| **Amarillo** | Línea eléctrica / bandeja de cables que sale de los generadores | Sale de cada generador por arriba (una bajante por generador con brida o caja de conexión) | Sube y se une a la línea amarilla horizontal, que termina en un **tablero eléctrico / transformador** visible (gabinete con la señal de peligro de rayo) o entra al muro con un pasamuros. La bajada amarilla de x≈1620 debe **llegar a ese tablero** o a un generador, no cortarse en el aire. |
| **Azul** | Agua de refrigeración de los generadores | Nace en un **intercambiador o bomba** visible (o en un pasamuros del muro), con su válvula verde | Corre horizontal y baja con una bajante a **cada generador** (o al menos a los tres, con brida en el generador). |
| **Rojo** | Red contra incendios | Entra por un pasamuros en el muro izquierdo | Corre arriba; la bajada roja con la válvula termina en un **gabinete o hidrante rojo** al pie (o en una brida al piso con su válvula). |
| **Gris** | Drenajes / servicio | Cada bajante gris nace de una te en alguna cañería (o de un equipo) | Llega a una **rejilla de drenaje** o a un gabinete abajo. Si una bajante no tiene función clara, **quitarla**. |

## Reglas para todas las tuberías
- **Ningún extremo abierto en el aire.** Todo extremo termina en: un equipo (con brida), un codo hacia otra cañería, una te, un
  pasamuros contra el muro (anillo o placa), o el techo/piso con su soporte.
- **Uniones visibles:** codos de 90° (o curvas suaves) en cada cambio de dirección; tes donde una cañería se ramifica; bridas
  (anillos un poco más anchos) donde se une a un equipo. Nada de dos tubos que solo se cruzan o se tocan.
- **Bordes izquierdo y derecho de la imagen = paredes laterales de la sala:** las cañerías que llegan ahí entran a la pared con un
  pasamuros (placa o anillo), o doblan con un codo. No cortarlas contra el borde.
- **Soportes:** las cañerías horizontales llevan abrazaderas o ménsulas al muro o a las vigas cada cierto tramo (ya hay algunas: mantenerlas coherentes).
- **Coherencia entre capas:** si una cañería pasa de una capa a otra (por ejemplo, un ramal del ducto verde que va de la capa 2 al
  generador), la unión debe verse continua en la vista armada. Mejor que cada sistema completo quede **en una sola capa**.
- **Menos es más:** es preferible tener menos tuberías, todas con sentido, a muchas que no llegan a ninguna parte.
- Lo demás del encargo v8 sigue igual: estilo low-poly facetado, sin contornos, sin texto, sin personas ni peces. La zona de juego
  (aprox. del 15 % al 90 % de la altura) con bajo contraste en las capas cercanas. Las plataformas, ascensores, pasarelas, tubos de
  entrada y salida y el piso son 3D: **no se dibujan**.

## Formato de entrega (`capas/`, igual que v8)
- 4096 × 1902 px; borde inferior = piso; borde superior = techo.
- `capa0_fondo.png` (RGB opaco), `capa1_media_lejana.png`, `capa2_media.png`, `capa3_cercana.png` (RGBA, alfa 0/255).
- `vista_capas_v9.png` (todas superpuestas) y `vista_paralaje_v9.png` (desplazadas como al mover la cámara).
- **Además** `esquema_circuitos_v9.png`: la vista armada con cada sistema resaltado en su color y flechas del sentido del flujo
  (agua del embalse → turbinas; generadores → tablero; refrigeración; incendio; drenajes). Es solo para revisarlo, no va al juego.

## Notas
En `NOTAS_v9.md`: qué capa es cuál, qué sistema de tuberías hay en cada capa, de dónde viene y adónde va cada uno, y cómo se
resolvió cada uno de los 12 puntos de la lista de problemas.
