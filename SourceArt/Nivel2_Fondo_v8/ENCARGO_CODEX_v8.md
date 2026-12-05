# Encargo v8: más profundidad en la sala central del nivel 2 (se reinicia el trabajo)

**Se reinicia el progreso.** No usar ni continuar nada de las versiones anteriores (`Nivel2_Fondo_v4/`, v5, v6, v7): partir de cero
desde cómo se ve **hoy** el nivel 2 en el juego.

## Qué se pide (solo esto)
Tomar como ejemplo **la parte del centro del nivel 2 tal como está ahora**: la sala de máquinas seca dentro de la central
hidroeléctrica (ver `referencia/`). **Darle más profundidad con más capas.** Nada más: no rediseñar la sala, no cambiar su estilo,
sus colores ni su distribución; la sala debe seguir reconociéndose como la misma.

Hoy el fondo de la sala es prácticamente **un solo muro plano** (muro gris con columnas, lámparas cálidas, tuberías roja/amarilla/azul,
una tubería verde grande en diagonal, carteles de peligro, y generadores amarillos abajo). Se ve como un decorado pegado. La idea es que
detrás y entre esos elementos haya **varios planos a distintas distancias** para que, con el paralaje de la cámara lateral, la sala se
sienta honda: por ejemplo el muro del fondo más lejos y más brumoso, planos intermedios de columnas, vigas, tuberías y maquinaria, y un
plano más cercano de estructura (pilares, vigas, tuberías) delante del muro pero detrás de donde juega Quíbar.

Si es necesario, **separar por capas** (lo normal es que sí): cada capa un PNG aparte, de la más lejana a la más cercana.

## Referencias (`referencia/`)
- `sala_central_completa.png`: la sala entera vista de lado (cámara del juego en +Y mirando a −Y; el avance va hacia la derecha).
  Los marcos rojos y verdes son ayudas del editor, no son arte. El tubo verde de la izquierda es la entrada; el rojo de la derecha, la salida.
- `sala_central_cerca.png`: cómo se ve en pantalla, más cerca.
- `sala_central_tubo_entrada.png`: detalle de la entrada (tubo verde) y la primera plataforma.

**Importante:** las plataformas celestes/amarillas con barandas, los ascensores, las pasarelas eléctricas, los tubos de entrada y
salida y el piso son **objetos del juego en 3D**: **no** se dibujan en las capas. Las capas son solo el fondo que va detrás.

## Formato de entrega (`capas/`)
- Proporción de la sala: 8400 cm de ancho × 3900 cm de alto → entregar a **4096 × 1902 px** (misma proporción).
  Borde inferior de la imagen = piso de la sala; borde superior = techo.
- Capas sugeridas (ajustar el número si hace falta, 3 a 5):
  | Archivo | Modo | Contenido |
  |---|---|---|
  | `capa0_fondo.png` | RGB, opaca | El plano más lejano: muro del fondo / sala de máquinas lejana, con bruma azulada y poco contraste. |
  | `capa1_media_lejana.png` | RGBA, alfa 0/255 | Columnas, vigas, tuberías y maquinaria a media distancia. |
  | `capa2_media.png` | RGBA, alfa 0/255 | Elementos del muro actual (lámparas, tuberías de colores, tubería verde diagonal, carteles) en su plano. |
  | `capa3_cercana.png` | RGBA, alfa 0/255 | Estructura más cercana (pilares, vigas, tuberías) que enmarca, sin tapar la zona de juego. |
- La zona donde juega Quíbar (todas las plataformas de la referencia, aprox. del 15 % al 90 % de la altura) debe quedar con **bajo
  contraste** en las capas cercanas: los elementos fuertes van en los bordes, arriba o detrás.
- Además, una vista de comprobación `vista_capas_v8.png` con todas las capas superpuestas, y otra `vista_paralaje_v8.png` con las capas
  desplazadas como al mover la cámara (para ver la profundidad).

## Estilo
El mismo del juego: caras planas facetadas low-poly, sin contornos negros, sin ruido ni textura de pintura, colores como la referencia
(muro gris cálido, lámparas ámbar, tuberías roja/amarilla/azul, verde petróleo, generadores amarillos). Más lejos = más azulado,
más claro y menos contraste. Sin texto, sin personas, sin peces.

## Notas
Escribir en `NOTAS_v8.md` qué capa es cuál, a qué distancia relativa conviene ponerla y cualquier advertencia.
