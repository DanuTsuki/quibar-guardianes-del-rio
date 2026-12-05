# Sala central del nivel 2 · Fondo v9

## Capas y vistas

| Archivo | Contenido |
| --- | --- |
| `capa0_fondo.png` | Muro y halos de las lámparas. Es el PNG RGB original de la v8. |
| `capa1_media_lejana.png` | Columnas, vigas y gabinetes del fondo. Se retiraron las cuatro bajantes antiguas y se completó la estructura que tapaban. |
| `capa2_media.png` | Luminarias, señales, tres generadores v8 y sus circuitos de presión, refrigeración, electricidad, incendios y drenaje. Cada recorrido y las bocas de sus equipos comparten esta capa para que sigan unidos al mover la cámara. |
| `capa3_cercana.png` | Marco estructural cercano y conducto de techo v8, con bocas ancladas a las cartelas laterales. |

Las cuatro capas miden 4096 × 1902 px. Las capas 1 a 3 son RGBA con alfa 0 o 255. El techo queda arriba y el límite del piso queda abajo.

- `vista_capas_v9.png` muestra las capas en su posición de origen.
- `vista_paralaje_v9.png` simula un desplazamiento horizontal. El muro queda fijo y las capas 1, 2 y 3 se desplazan 10, 24 y 40 px hacia la izquierda.
- `esquema_circuitos_v9.png` resalta los cinco sistemas y marca su sentido con flechas. Es una vista de revisión.

## Recorridos

| Sistema | Origen y destino |
| --- | --- |
| Verde petróleo · presión | El agua del embalse entra por el pasamuros superior izquierdo. Baja en diagonal, gira al colector horizontal y alimenta las tres turbinas. Dos tes derivan a los primeros equipos. El colector gira hacia el tercer equipo y reduce su diámetro antes de la brida. |
| Amarillo · electricidad | Los tres generadores entregan energía por las conexiones de sus tapas. Los conductos suben a una bandeja común que corre hacia la izquierda, gira y baja al tablero con el símbolo de rayo. |
| Azul · refrigeración | El agua entra por el pasamuros derecho, pasa por la válvula verde y se reparte hacia los tres generadores. Dos tes alimentan los equipos 2 y 3. El extremo izquierdo gira y entra en el equipo 1. |
| Rojo · incendios | La red entra por el pasamuros izquierdo y continúa por el derecho. Una te deriva hacia la válvula y el gabinete de manguera del lado izquierdo. |
| Gris · drenajes | Una salida lateral embridada por generador baja mediante un codo hasta su bocana de drenaje con rejilla, al pie del muro. |

En los cruces, el conducto que pasa por delante conserva su perfil y ocluye al que pasa por detrás. Las derivaciones llevan un cuerpo de te y los cambios de dirección se resuelven con codos. Las líneas horizontales llevan abrazaderas sobre soportes.

## Los 12 puntos marcados

| Punto | Resolución |
| --- | --- |
| 1 | La bajada roja conserva su posición cerca de x = 310 y nace en una te visible, a la izquierda del cruce con la tubería de presión. |
| 2 | La bajada amarilla de x = 1620 llega al tablero de pared mediante una caja de conexión. |
| 3 | Se retiró la válvula naranja de la antigua bajada amarilla. El tramo se lee como una canalización eléctrica hasta el tablero. |
| 4 | La refrigeración se alimenta por el muro derecho. El extremo izquierdo de la línea azul gira y baja a la boca del generador 1. |
| 5 | Los dos ductos anteriores se sustituyeron por una sola diagonal que gira al colector. El generador 2 recibe su propio ramal con brida atornillada. |
| 6 | El colector continúa hasta el generador 3. Un codo y una reducción lo acoplan a la brida de su tapa. |
| 7 | El generador 3 tiene entrada de presión verde, alimentación de refrigeración azul, salida eléctrica amarilla y descarga lateral gris. Los tres equipos comparten esta lógica. |
| 8 | Se retiró la bajante gris de x ≈ 420 y se recompuso la estructura detrás. |
| 9 | Se retiró la bajante gris de x ≈ 1830. Los drenajes comienzan ahora en los equipos y completan el recorrido hasta las rejillas. |
| 10 | La roja atraviesa el muro derecho por una placa con collar. La amarilla gira hacia la tapa del generador 3. |
| 11 | La roja entra por un pasamuros en el muro izquierdo. El extremo izquierdo de la amarilla queda en el tablero de pared. |
| 12 | La bajada roja entra por arriba en el gabinete de manguera, mediante una brida bajo la válvula del ramal. |

También se retiraron las bajantes grises de x ≈ 2715 y x ≈ 3750. Sus funciones quedan cubiertas por las derivaciones azules hasta los equipos y por los nuevos drenajes laterales.
