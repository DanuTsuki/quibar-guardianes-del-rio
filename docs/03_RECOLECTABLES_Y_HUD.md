# 03 · Recolectables, conteo y HUD

## Concepto

Los elementos ambientales son **piñas del pino** (desde el 25-10-2026; antes gotas de agua). No hay puntaje competitivo: solo un **contador de elementos**
que se guarda en el Game Instance para mostrarlo al final de la partida.

## `BP_Recolectable`

(`/Game/Quibar/Blueprints/BP_Recolectable`; antes `BP_Coleccionable`.)

Componentes: `DefaultSceneRoot` → `Zona` (SphereComponent, radio 110, perfil `OverlapOnlyPawn`),
`Cuerpo` (SceneComponent, se mueve para flotar) → `Malla` (**25-10: `SM_PinaGLB2`** + `M_PinaGLB` + paleta `T_PinaPaleta2`, en `/Game/Quibar/Meshes`; fuente `pina.glb` con color por vértice, convertido a OBJ con UVs a una paleta PNG por `SourceArt/glb2obj_vcolor.py` porque el editor descarta el color por vértice; 544 tris, sin Nanite; escala 0.45, offset z -32.5), sin colisión y sin sombra. Se retiraron `Punta` y las 18 `Escama_*` (la malla ya trae todo). `Giro` = `RotatingMovement` (yaw 120°/s).

| Función / evento | Qué hace |
|---|---|
| `ReceiveActorBeginOverlap` → `Recoger(OtherActor)` | Se dispara al tocar el jugador. |
| `Recoger` | `GetGameInstance` → cast a `BP_QuibarGameInstance` → `AgregarElemento()` → `DestroyActor`. |
| `Tick` → `Flotar` | `Cuerpo.RelativeLocation.Z = 12 * sin(tiempo*2.6 + y*0.01)`: flotación suave con fase distinta por posición. |

Variable `Tipo` (int, heredada del diseño anterior): ya no afecta al HUD. Se conserva por si luego se diferencian
hojas/gotas/semillas.

### Colocación en el nivel

111 instancias `Pina_000 … Pina_110`, carpeta del Esquematizador `Angostura_Level1/Pinas`, en los carriles
(≈ cada 270 m de a 3, repartidas por todo el recorrido). Para añadir/mover gotas: arrastra `BP_Recolectable` al nivel
o duplica una existente (alt+arrastrar). Altura recomendada: ≈ 110–130 cm sobre el suelo (alcanzable corriendo y saltando).

> **Importante al automatizar:** si cambias el diseño del Blueprint (mallas, componentes), las instancias ya colocadas
> pueden guardar valores viejos. Reemplázalas por instancias nuevas (mismo transform completo). Además,
> `set_actor_transform` con un transform **parcial** resetea la ubicación a 0: siempre pasar location+rotation+scale.

## `BP_QuibarGameInstance`

Variables: `Elementos` (int, **el contador vigente**), `PochaLiberada` (bool, para la fase de rescate) y las antiguas
`Hojas`, `Gotas`, `Semillas` (sin uso).

| Función | Qué hace |
|---|---|
| `AgregarElemento` | `Elementos += 1`. **Es la que usa el juego.** |
| `ReiniciarProgreso` | Pone todos los contadores y `PochaLiberada` a 0/false. Llamarla al terminar la sesión o por inactividad. |
| `RegistrarColeccionable(Tipo)`, `AgregarHoja/Gota/Semilla` | Heredadas, sin uso. Se pueden borrar cuando se confirme que no hacen falta. |

Para leer el total en la pantalla final: `GetGameInstance → Cast → Elementos`.

## HUD: `/Game/Quibar/UI/WBP_HUD`

Árbol: `Raiz` (CanvasPanel) → `Caja` (HorizontalBox, anclada arriba-derecha, margen -44/34) →
`Img_Moneda` (Image con `T_IconoPina`, 64×64) + `Txt_Puntos` (TextBlock, 56 pt, blanco, negrita, sombra tenue).
Los nombres `Img_Moneda`/`Txt_Puntos` vienen del diseño anterior (se conservan para no romper referencias).

Lógica (`ActualizarHUD(Dt)`, llamada desde `Event Tick` del widget): lee `Elementos` del Game Instance,
actualiza `Txt_Puntos` y aplica un rebote leve al recoger (`Pop` sube con cada incremento y decae a 0;
`SetRenderScale(Caja, 1 + Pop*0.14)`). Variables del widget: `Pop` (float), `Ultimo` (int).

El widget lo crea `BP_QuibarPlayerController` en BeginPlay (`CreateWidget` + `AddToViewport`).

### Cómo modificar el HUD

| Quiero… | Hacer |
|---|---|
| Cambiar el icono | Importar un PNG con transparencia a `/Game/Quibar/UI` y asignarlo en `Img_Moneda → Brush → Image`. `T_IconoPina` es un PNG de 256² generado con `SourceArt/gen_pina.py`. |
| Cambiar posición | `Caja` → Slot (CanvasPanelSlot): anclas, offsets, alineación. |
| Cambiar tipografía | `Txt_Puntos → Font`. **Pendiente: Montserrat Bold/ExtraBold** (no está en el proyecto). Importar el `.ttf` como Font y asignarlo. |
| Quitar el rebote | En `ActualizarHUD`, poner a 0 el multiplicador `0.14`. |
| Texto del contador | Hoy muestra "x N": el prefijo es el literal A del nodo `Append` en `ActualizarHUD`. |

Los textos educativos futuros deben salir del JSON, no ir escritos en el widget.

## Basura y tarro (25-10-2026)

- `BP_Basura`: igual que la piña pero llama `AgregarBasura` (GI `Basura`). 25 instancias `Basura_000…024`, una en cada hueco entre grupos de piñas.
- `BP_TarroBasura` en el mirador (carpeta `Angostura_Level1/Meta`). Al entrar el corredor en su `Zona`: `LlegarMeta` (se detiene y el reloj se congela), `GI.Meta=true` y empieza `Cadencia`, que lanza una pieza cada 0.7 s con `BP_BasuraTiro` (una sola instancia oculta, arco con `ProjectileMovement`). Al terminar, a los 3.5 s reinicia el nivel.
- HUD: `Txt_Basura` ("Basura N") junto al contador de piñas; con `Meta`, `Txt_Fin` muestra "¡Limpiaste N piezas!".
- Limitación del editor por MCP: no hay nodos `SpawnActorFromClass` ni `Delay`; por eso timers por nombre + una pieza reutilizada.

## Rediseño de UI (25-10-2026)

Menú con intro animada, cuenta regresiva y HUD con paneles/animaciones: definición en [Content/Quibar/README.md](../Content/Quibar/README.md) (secciones `WBP_Menu` y `WBP_HUD`) y bitácora en `PLAN_DE_ACCION.md`. Las animaciones se hacen en el Tick del widget (el editor no expone animaciones UMG por MCP).

### Importar Montserrat (pendiente, a mano)

Los TTF están en `SourceArt/Montserrat/` (Bold y ExtraBold, licencia OFL en `OFL.txt`; fuente: repositorio JulietaUla/Montserrat).
1. Arrastrar los dos `.ttf` a `Content/Quibar/UI/Fonts` en el Content Browser (crea `Font Face`).
2. Clic derecho → *User Interface → Font* → `F_Montserrat`; en *Default Typeface* añadir entradas `Bold` y `ExtraBold` con los Font Face.
3. Avisar la ruta del asset para asignarlo (`font.fontObject`) en `WBP_Menu`, `WBP_HUD` y los puzzles.
