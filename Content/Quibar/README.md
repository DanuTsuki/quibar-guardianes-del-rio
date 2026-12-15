# Content/Quibar — Código modular (README)

Índice **completo** de la lógica del juego. El `CLAUDE.md` solo trae la tabla corta "qué hay y dónde"; aquí está la definición de
cada pieza. **Regla:** si añades, mueves o cambias la responsabilidad de un asset, actualiza este archivo en el mismo cambio.

> El proyecto es solo Blueprint, así que "modular" significa: Actor Components, Blueprint Interfaces, Function Libraries,
> structs/enums/SaveGame y un Blueprint por cosa. Los `.md` dentro de `Content` los ignora el motor (no son assets ni se empaquetan).

## Por qué modular (y por qué ahorra tokens)

Editar un Blueprint por MCP obliga a leer su grafo entero. Un `BP_QuibarRunner` de 5 sistemas cuesta leer y modificar los 5 aunque
se toque uno. Con un componente por sistema solo se lee el componente afectado, y el README indica cuál es sin abrir nada más.

## Reglas de modularidad

1. **Una responsabilidad por asset.** Si un Blueprint hace dos cosas distintas, la segunda se extrae a un componente.
2. **Actores finos, lógica en componentes.** `BP_QuibarRunner` solo agrega componentes y delega; no contiene cálculos propios.
3. **Funciones cortas:** objetivo ≤ 15–20 nodos. Si crece, se divide en funciones con nombre en español (`AvanzarSpline`, `AplicarTropiezo`).
4. **Comunicación sin casts encadenados:** Blueprint Interfaces (`BPI_`) para "recoger" / "dañar" / "activar"; Event Dispatchers para avisar
   a la UI. La UI se suscribe; la lógica nunca referencia widgets.
5. **Valores ajustables en un solo lugar:** variables `Editable` del componente o `DT_Dificultad`; nada de números mágicos dentro del grafo.
6. **Clases base + hijos:** `BP_ObstaculoBase`, `BP_RecolectableBase`; los tipos concretos solo cambian malla/valores.
7. **Estado global solo en `BP_QuibarGameInstance`** (vidas, tiempo, piñas, basura, dificultad), accedido por funciones (`QuitarVida`, `AgregarPina`), nunca por variables sueltas.
8. **Nombres con prefijo:** `BP_` actor, `AC_` componente, `BPI_` interfaz, `BFL_` librería de funciones, `WBP_` widget, `ST_` struct,
   `E_` enum, `DT_` DataTable, `SG_` SaveGame, `IA_/IMC_` entrada.
9. **Tras mover assets:** *Fix Up Redirectors* y `save_assets`. No mover `/Game/ThirdPerson` ni `/Game/Characters`.

## Estructura (objetivo)

Marcada ✅ si ya existe, 🟡 si existe pero hay que dividirlo, ⬜ si falta crearlo.

```
Content/Quibar/
├─ Core/            GameMode, GameInstance, PlayerController, estado de partida
├─ Player/          BP_QuibarRunner (fino) + componentes AC_*
├─ Track/           Ruta (splines), vallas, plataformas móviles, meta
├─ Collectibles/    Piña, basura, corazón, reloj, tarro
├─ Hazards/         Obstáculos y trampas
├─ Puzzles/         Compuertas-puzzle y sus widgets
├─ Systems/         Temporizador, ranking, audio, dificultad
├─ Interfaces/      BPI_*
├─ Data/            ST_*, E_*, DT_*, SG_*
├─ Input/           IMC_Quibar, IA_*
├─ UI/              WBP_*
└─ README.md        este archivo
```

> Hoy (21/24-10-2026) todos los Blueprints están sueltos en `Blueprints/`. La migración a las carpetas de arriba se hace por etapas
> (ver "Plan de migración"). Hasta que se mueva cada asset, la columna **Ruta actual** manda.

## Módulos y definición de cada asset

### Core — arranque y estado

| Asset | Estado | Ruta actual | Qué hace / funciones |
|---|---|---|---|
| `BP_QuibarGameMode` | ✅ | `Blueprints/` | Define `BP_QuibarRunner` como pawn y `BP_QuibarPlayerController`. Sin lógica propia. |
| `BP_QuibarPlayerController` | 🟡 | `Blueprints/` | `ConfigurarEntrada` (mapping context + rotación cámara), crea `WBP_HUD` y `WBP_Menu`. Debe perder la parte de UI hacia un gestor de pantallas y la de estados hacia `AC_EstadoPartida`. |
| `BP_QuibarGameInstance` | 🟡 | `Blueprints/` | Contador `Elementos` + `AgregarElemento`. **Estado de partida (24-10):** vars `Vidas`(3) `VidasMax`(3) `TiempoLimite`(90) `TiempoRestante` `Agotado`; funciones `QuitarVida` (Vidas=max(Vidas-1,0); Agotado si llega a 0), `GanarVida` (tope VidasMax), `ActualizarTiempo(Dt)` (resta, tope 0; `Agotado = min(tiempo,vidas)<=0`), `ReiniciarPartida`. **Basura/meta (25-10):** vars `Basura`, `Meta`; `AgregarBasura`; `ReiniciarPartida` también resetea `Elementos`, `Basura`, `Meta`. Pendiente: `Piñas` (hoy `Elementos`), `Dificultad`; limpiar `Hojas/Gotas/Semillas`. |
| `AC_EstadoPartida` | ⬜ | — | Máquina de estados: Inicio → Carrera → Puzzle → Final/Cansado → Resultados → Reinicio. Dispatcher `OnCambioEstado`. |

### Player — personaje

| Asset | Estado | Ruta actual | Qué hace / funciones |
|---|---|---|---|
| `BP_QuibarRunner` | 🟡 | `Blueprints/` | Hijo de `BP_ThirdPersonCharacter`. Hoy contiene (26-10: **movimiento libre estilo Crash**: `LeerEjes` lee teclado/mando → `EjeAdelante`/`EjeLateral`; `AvanzarSpline` usa `Velocidad*EjeAdelante`, `ActualizarCarril` lleva `OffsetLateral` a `EjeLateral*200`; `Carril`/`CambiarCarril` obsoletos): `IniciarRuta`, `ActualizarCarril(Dt)`, `AvanzarSpline(Dt)` (usa `Velocidad`; base en `VelocidadBase` = 800), `ConfigurarCamara` (brazo 850). Tick: `ActualizarCarril` → `AvanzarSpline`. También ya contiene (sin documentar antes): `CambiarCarril`, `AutoCorrer` (obsoleta), `Tropezar` (anim. HitReact + `DisableInput` + timers `FinRebote` 0.5 s, `FinTropiezo` 1.0 s, `FinGracia` 1.05 s, `Parpadear` cada 0.25 s hasta `FinParpadeo` 1.6 s; **ya sin retroceso: `Velocidad`=0**), `Caer`/`RevisarCaida`/`AnimarCaida`/`Reaparecer` (caída), `PrepararObstaculos`; variables `Choques`, `Tropezando`, `PantallaTropiezo`, `UltimoMotivo`, `VelCaida`. Nuevas (24-10): `RegistrarChoque` (cast GI → `QuitarVida`, llamada desde `Tropezar` tras `Choques+1`), `ActualizarPartida(Dt)` (al final del Tick: `ActualizarTiempo` y, si `Agotado`, `Agotarse`), `Agotarse` (común: cancela los timers de `Tropezar` —`FinRebote/FinTropiezo/FinGracia/Parpadear/FinParpadeo`, que reactivaban input al perder—, mesh visible, `DisableInput`, colisión off, detiene movimiento. **Rama por `Vidas<=0`:** *choque* → secuencia en 3 fases: (0–0.28 s) tropiezo con `MM_HitReact_Front_Hvy_01` a velocidad normal; (0.28 s, `FaseVuelo`) `MM_Fall_Loop` en bucle (brazos y piernas agitándose) mientras `AnimarCaidaFinal` (timer 0.02 s) gira la malla `Roll` 0→88° con curva cuadrática en 0.62 s y la desliza 60 uds hacia adelante; (0.9 s, `FaseSuelo`) congela la animación (`PlayRate`=0) desparramado boca abajo. Cámara frontal brazo 540, pitch -38°, yaw 90°; *tiempo* → pose cansado (HitReact pesado congelado en 0.4 s), brazo 450, pitch -12°. Luego desactiva Tick y timer 7 s → `ReiniciarNivel`), `ReiniciarNivel` (`ReiniciarPartida` + `OpenLevel lvl1`), `PausarPuzzle`/`ReanudarPuzzle` (25-10: `Velocidad`=0 / `VelocidadBase`), `LlegarMeta` (25-10: llegada al tarro; DisableInput, DisableMovement, apaga Tick), variable `VelocidadBase`; 25-10: `ZMinSaltoZanja` (70) = altura mínima sobre el disparador `Abismo` para saltar la zanja (3 caídas: 2 zanjas + hueco de la pasarela) (el overlap `Abismo` ya no usa `IsFalling`). **Objetivo:** solo componentes y delegación; `Tropezar`+timers → `AC_Tropiezo`, `Caer`… → `AC_Camara`/`AC_Caida`. |
| `AC_MovimientoRuta` | ⬜ | — | Extraído de Runner: `IniciarRuta`, `AvanzarSpline`, velocidad base y aceleración, `Distancia` (nunca decrece), pausa/reanudar. |
| `AC_Carriles` | ⬜ | — | Extraído de Runner: `ActualizarCarril`, ancho 200, rapidez 14, `CambiarCarril(±1)`. |
| `AC_Camara` | ⬜ | — | Extraído de Runner: `ConfigurarCamara`; cámara de caída (ocultar personaje, tiempo extra). |
| `AC_Salto` | ⬜ | — | Salto sobre el spline y estado en el aire. |
| `AC_Vidas` | ⬜ | — | 3 corazones, invulnerabilidad ~1.5 s, `QuitarVida`, `GanarVida`, dispatcher `OnVidasCambiaron`. Llama al GameInstance. |
| `AC_Tropiezo` | ⬜ | — | Animación de tropiezo (montage) + parada breve (~1 s). **Sin empuje hacia atrás.** Disparado vía `BPI_Dañable`. |

### Track — recorrido

| Asset | Estado | Ruta actual | Qué hace |
|---|---|---|---|
| `BP_RutaQuibar` | ✅ | `Blueprints/` | Actor con splines `Ruta`, `RutaIzq`, `RutaDer`. Es el recorrido; se edita en el nivel. |
| `BP_Valla` | ⬜ | — | Valla modular a ambos lados del camino (sin Nanite). |
| `BP_PlataformaMovil` | ⬜ | — | (Prototipo 25-10 retirado: no gustó.) |
| `BP_Meta` | ⬜ | — | Trigger del mirador/Pocha; dispara fin de recorrido y la animación del tarro. |

### Collectibles — recogibles

| Asset | Estado | Ruta actual | Qué hace |
|---|---|---|---|
| `BP_Recolectable` | 🟡 | `Blueprints/` | Hoy: **piña del pino** (25-10: `Malla` = `SM_PinaGLB2` (`Content/Quibar/Meshes`, de `pina.glb`; paleta `T_PinaPaleta2`, script `SourceArt/glb2obj_vcolor.py`) bajo `Cuerpo`, sin `Punta` ni `Escama_*`; flotación, rotación, overlap → `AgregarElemento`; 111 instancias `Pina_000…110`). Se convertirá en `BP_RecolectableBase` + hijos. |
| `BP_Coleccionable` | 🟡 | `Blueprints/` | Redirector antiguo; borrar cuando nada lo use. |
| `BP_Pina` | ⬜ | — | Hijo de la base: la piña del pino (reemplaza la gota). `AgregarPina`. |
| `BP_Basura` | ✅ | `Blueprints/` | Duplicado de `BP_Recolectable` (25-10: `Malla` = `SM_LataBebida` con textura `T_LataBebida` y material `M_LataBebida`, en `Content/Quibar/Meshes`; fuente `lata_bebida_lowpoly.glb` convertido a OBJ+PNG en `SourceArt/lata/` con `SourceArt/glb2obj.py`; sin `Punta`; `BP_BasuraTiro` usa la misma malla; flota y gira); `Recoger` → `GI.AgregarBasura`. 25 instancias `Basura_000…024` (`Angostura_Level1/Basura`). Pasará a hijo de `BP_RecolectableBase`. |
| `BP_Corazon` | ⬜ | — | Hijo: `GanarVida`. |
| `BP_RelojBonus` | ⬜ | — | Hijo: suma segundos al temporizador. |
| `BP_TarroBasura` | ✅ | `Blueprints/` | Mirador, junto a la meta (25-10: `Cuerpo` usa `SM_Basurero` de `basurero.glb`, escala 1.28, yaw 180; sin `Tapa`). Vars `Activado`, `Restantes`, `Corredor`. Overlap de `Zona` → `Runner.LlegarMeta`, `GI.Meta=true`, `Restantes=Basura`, timer `Cadencia`. `Cadencia`: lanza una pieza con `BP_BasuraTiro.Lanzar` por tick (0.7 s); al llegar a 0 corta el timer y llama `Fin` (3.5 s) → `Runner.ReiniciarNivel`. |
| `BP_BasuraTiro` | ✅ | `Blueprints/` | Una sola instancia oculta en el nivel. `Lanzar(Inicio, Destino)`: teletransporta, muestra, calcula velocidad con `SuggestProjectileVelocityCustomArc` y la aplica al `ProjectileMovement`; `Ocultar` a los 0.8 s. |

### Hazards — peligros

| Asset | Estado | Qué hace |
|---|---|---|
| `BP_ObstaculoBase` | ⬜ | Overlap → `BPI_Dañable.RecibirImpacto`. Sin física de empuje. Hijos: `BP_Tronco`, `BP_Roca`, `BP_Trampa`. |

### Reciclaje en carrera — ELIMINADO (27-10-2026)

Se quitó la mecánica de bolsas y puertas de reciclaje (código C++ `QuibarResiduoSubsystem`, `QuibarBolsaResiduo`, `QuibarPuertaReciclaje`, `QuibarAvisoResiduoWidget`, enum `ETipoResiduo`, y sus 8 actores de `lvl1`). Motivo: decisión del equipo, no quedaba bien. El puzzle de timing (`WBP_Puzzle_Timing`) sigue obsoleto.
Retirado: `WBP_Puzzle_Timing` y `BP_CompuertaPuzzle` quedan sin uso; sus 2 instancias ya se quitaron de `lvl1`.

### Puzzles (obsoleto)

| Asset | Estado | Qué hace |
|---|---|---|
| `BP_CompuertaPuzzle` | ✅ | `Blueprints/`. `Contenedores` (25-10: 3 tachos de reciclaje con textura `SM_TachoPlastico/Papel/Vidrio` de los GLB `tacho_reciclaje_*`, escala 0.9, yaw 180; sin tapas) + `Zona`. Overlap del corredor → `PausarPuzzle`, crea `WBP_Puzzle_Timing` (var `Panel`), `EnableInput` sobre sí mismo; evento `IA_Jump` (Started) → `Panel.Intentar`. Sin ratón/UI-only. `Resolver()`: `ReanudarPuzzle`, GameOnly, oculta la barra, `DisableInput`. 2 instancias en `Angostura_Level1/Puzzles`. |
| `WBP_Puzzle_Timing` | ✅ | `UI/`. **Clasificar residuos:** 3 tarros (`Seg0-2`: Plástico/Orgánico/Vidrio) + marcador oscilante (`T`,`X`=sin·380) + `Txt_Residuo`. `NuevaRonda` elige residuo (`Residuos`/`Centros`) y fija `Zc`. Evento `Intentar` (lo llama la compuerta con el salto): acierto si |X−Zc|≤133 → `Acierto` (Aciertos+1, `Rapidez`+0.15, `NuevaRonda`); con 3 → `Compuerta.Resolver`; fallo → `Fallo`. `Rapidez` inicial 1.3. Sin botón. `Zona` oculta (sin uso). |
| `WBP_Puzzle_Tarro` / `_Secuencia` | ⬜ | Retos alternativos pendientes. |

### Systems — servicios transversales

| Asset | Estado | Qué hace |
|---|---|---|
| `AC_Temporizador` | ⬜ | Cuenta regresiva por dificultad, bonus/penalización, dispatcher `OnTiempoAgotado` y `OnTick`. |
| `AC_Ranking` + `SG_Ranking` | ⬜ | Tabla global persistente: guardar, ordenar por tiempo, top N por dificultad, reset oculto. |
| `UQuibarAudioSubsystem` (C++) | ✅ | Reemplaza a `BFL_Audio`. `ReproducirSFX(EQuibarSonido)` (variación de tono, combo de tono, concurrencia), `CambiarMusica`/`CambiarAmbiente` con fundido cruzado de dos canales, `AcentoMusical` (jingle con la música atenuada). Consola `Quibar.Audio.*`. |
| `UQuibarAjustesSonidoWidget` (C++) + `UQuibarAjustesAudioSave` | ✅ | Pantalla AJUSTES DE SONIDO del selector (TAB / Y / triángulo, o `Quibar.Ajustes`): 5 volúmenes (general, música, ambiente, efectos, interfaz) que aplica `UQuibarAudioSubsystem::FijarVolumen` y guarda en el PC (`Quibar_AjustesAudio`); se cargan al iniciar el juego. Arte: texturas `/Game/Quibar/UI/Ajustes/T_Aj_*` (`SourceArt/AjustesSonido`); ayuda con teclas de madera (`UQuibarGlifoWidget` `bTeclasMadera`). |
| `UQuibarAudioEventos` (C++) | ✅ | Música y ambiente por mapa (`ConfigDeNivel`) y, en los tres niveles, efectos leídos del Game Instance y del jugador (recolectables, vidas, urgencia/tic-tac, salto, pasos, brazadas, tropiezo del corredor). Los eventos propios de cada nivel los disparan sus clases C++ (nadador, trampas, tubo, red, tronco, nido, meta). No toca Blueprints. |
| `DA_BancoSonidos` (`UQuibarBancoSonidos`) | ✅ | `/Game/Quibar/Audio`: qué archivo suena en cada evento/pista, volúmenes y tiempos. Cambiar un sonido = editar solo este asset. |
| `SC_Musica`/`SC_SFX`/`SC_UI`, `SM_QuibarBase`, `SCon_Rapidos` | ✅ | Clases de sonido, mezcla base del kiosco y concurrencia (máx. 3) de efectos rápidos. Se crean/actualizan con `Quibar.Audio.CrearAssets`. |
| `DT_Dificultad` | ⬜ | Velocidad, densidad de obstáculos, tiempo límite por dificultad. |

### Interfaces

| Asset | Estado | Qué hace |
|---|---|---|
| `BPI_Recogible` | ⬜ | `Recoger(Instigador)` — lo implementan piña, basura, corazón, reloj. |
| `BPI_Dañable` | ⬜ | `RecibirImpacto(Tipo)` — lo implementa el jugador (vía `AC_Vidas`/`AC_Tropiezo`). |

### Input

| Asset | Estado | Ruta | Qué hace |
|---|---|---|---|
| `IMC_Quibar`, `IA_Izquierda`, `IA_Derecha` | ✅ | `Input/` | Carriles. Salto reutiliza `IA_Jump` de la plantilla. Falta mapeo explícito de **mando** y de menús/puzzles. |

### UI

| Asset | Estado | Ruta | Qué hace |
|---|---|---|---|
| `WBP_HUD` | ✅ | `UI/` | Paneles redondeados: `PanelVidas` (`CajaVidas`, `Img_Vida1-3`), `PanelTiempo` (`Txt_Tiempo`), `PanelCuentas` (`Caja`: `Img_Moneda`+`Txt_Puntos` piñas, `Img_Lata`+`Txt_Basura`), `Barra`+`Marcador`+`IcoMeta` (progreso del recorrido), `Txt_Objetivo`, `Txt_Mas1/2` (+1), `Txt_Fin`. `ActualizarHUD(Dt)` = datos/texto (sin cambios). **Animación (25-10):** `AnimarHUD(Dt, GI)` (latido de corazones, fundido de entrada, banner de objetivo, urgencia del tiempo ≤10 s, +1 flotantes, pop de `Txt_Fin`) y `AnimarProgreso(Runner)` (barra y estrella). Se llaman desde el Tick tras `ActualizarHUD`; los casts a GI/Runner están en el EventGraph. Vars: `T`, `Fade`, `TObj`, `TPina`, `TBasura`, `UltPina`, `UltBasura`, `TF2`, `Pop`, `Ultimo`, `TFin`. Con `GI.Meta` muestra "¡Limpiaste N piezas!". |
| `WBP_Menu` | ✅ | `UI/` | **Intro + cuenta regresiva (25-10).** Título `Titulo`/`Subtitulo`, tarjetas de misión `Tarjeta1-3` (+`Flecha1-2`), `Destello1-4`, `Txt_Frase`, botón `Btn_Jugar`. `AnimarMenu(Dt)` (Tick) anima todo con `Entrada(W, Retardo, DX, DY, Bob, Pulso, Fase)` (aparición con rebote + flotación + pulso). Al pulsar JUGAR: `IniciarCuenta` (oculta el menú, muestra `Txt_Cuenta` 3-2-1-¡YA!, timer 3.2 s) → evento `Comenzar` (RemoveFromParent, GameOnly, activa el Tick del peón). Vars: `T`, `TC`, `FaseMenu`. |
| `WBP_Tropiezo` | ❓ | `UI/` | Sin documentar: verificar qué hace antes de tocarlo. |
| `T_IconoPina` | ✅ | `UI/` | Icono de la piña en `Img_Moneda` (fuente `SourceArt/T_IconoPina.png`, generado por `SourceArt/gen_pina.py`). |
| `T_IconoGota` | 🟡 | `UI/` | Icono antiguo, sin uso; borrar cuando se confirme. |
| `T_IconoLata`, `T_IconoTarro`, `T_Destello`, `T_Flecha` | ✅ | `UI/` | Iconos de la UI nueva (fuente en `SourceArt/`, script `SourceArt/gen_iconos_ui.py`). |
| `T_Corazon` | ✅ | `UI/` | Icono del corazón (fuente en `SourceArt/T_Corazon.png`, generado por script). |
| `WBP_Resultados`, `WBP_Ranking`, `WBP_Fin` | ⬜ | — | Pantallas finales: resultados, tabla, "cansado". |

## Plan de migración (por etapas, cada una verificable en PIE)

1. **Extraer del Runner** `AC_MovimientoRuta`, `AC_Carriles`, `AC_Camara`. Comportamiento idéntico; verificar en PIE que corre igual.
2. **Crear** `BPI_Recogible`/`BPI_Dañable`, `BP_ObstaculoBase`, `AC_Tropiezo` (sin empuje) y `AC_Vidas`.
3. **Mover** assets a sus carpetas, *Fix Up Redirectors*, guardar, y actualizar este README y el índice del `CLAUDE.md`.
4. Sobre la nueva base: piña/basura/tarro, timer, puzzles, ranking, audio.

Antes de cada etapa: leer solo el asset afectado según esta tabla. Después: anotar en `PLAN_DE_ACCION.md` y actualizar este archivo.

## Nivel 2 · Río Biobío (27-10-2026)

Nivel separado `/Game/lvl2`; assets en `Content/Nivel2_Biobio`. Ver bitácora en `PLAN_DE_ACCION.md`.

| Pieza | Tipo | Función |
|---|---|---|
| `AQuibarAguaRio` (`Source/.../QuibarAguaRio.*`) | C++ (actor) | Superficie + 2 cortinas del agua; `Largo/Ancho/ZSuperficie/AltoCortina`, `ColorProfundo/Claro`, `Opacidad`, `Velocidad`, `LargoEspuma`, `bActivada`, `SetActivada`. Actor en lvl2: `QuibarAguaRio_0`. |
| `AQuibarBurbujas` (`Source/.../QuibarBurbujas.*`) | C++ (actor) | `UInstancedStaticMeshComponent`, movimiento en Tick solo si se renderiza; `Cantidad` (700), `TamanoMin/Max`, `VelocidadMin/Max`, `Balanceo`, `ZFondo/ZSuperficie`, `bActivadas`, `SetActivadas`. Actor en lvl2: `QuibarBurbujas_0`. |
| `M_AguaRio` + `MI_AguaSuperficie`, `MI_AguaCortina` | Material | Translúcido unlit, oleaje HLSL (un nodo Custom). |
| `M_Burbuja` + `MI_Burbuja` | Material | Unlit translúcido con fresnel; desvanecimiento por instancia (custom data 0). |
| `M_MapaRioBiobio`, `SM_MapaRioBiobio`, `T_MapaRioBiobio` | Terreno | Importado de `mapa_rio_biobio_sin_techo_25d_estasi.glb` (fuente en `SourceArt/mapa_rio_biobio`). |
| `SM_N2_Seccion01/02/03_*`, `Angostura_3Zonas_Atlas_Mat` | Terreno (31-10-2026) | Mapa de lvl2 en 3 piezas (agua inicio, sala de tuberías, agua final); fuente `Nivel 2 mapa/*.fbx`. Actores `Mapa_N2_Seccion0X_*`. |
| `AQuibarTuboPortal`, `UQuibarFundidoWidget`, `AQuibarPlataformaMovil` | C++ (31-10-2026) | Tubo del bloque central → zona seca 2D y de vuelta; ver bitácora. Zona seca: carpeta `Angostura_Level2/ZonaSeca` de lvl2. |
| `AQuibarZonaTierra` | C++ (01-11-2026) | Volumen que pone a Quíbar en modo tierra (camina y salta) mientras lo toca; `N2_Zona_Pie` cubre la sala central de lvl2. Única salida: `N2_Salida_Der` (`AQuibarTuboPortal`, tubo rojo); la sala es lineal: `QuibarBloqueo_1` (muro invisible en x=-4925, `CerrarCuandoXMayorA`=-4700: abierto al entrar, se cierra solo cuando el jugador pasa de x=-4700) impide volver por el tubo de entrada y ya no existe la salida izquierda (02-11-2026). |
| `AQuibarLimitesCamara` | C++ (01-11-2026) | Tramos de límites de la cámara lateral en X (la cámara no muestra el vacío ni el interior de la sala). Instancia en lvl2: `N2_LimitesCamara`. |
| `AQuibarBloqueo` | C++ (01-11-2026) | Muro invisible abrible (`SetActivo`). `N2_Bloqueo_TuboDer` tapa el tubo derecho de la sala. |
| `MI_Fondo_Biobio` | Material | Instancia de `M_Kiosco_Sky` con azul #062033 para `SkyDome_Biobio`. |
| `SM_PlanoAgua` | Malla | Plano 100×100 cm subdividido 400×16 para el oleaje por WPO de `M_AguaRio` (`Amplitud` en las MI). |

## Final del nivel 1 (27-10-2026)

| Pieza | Tipo | Función |
|---|---|---|
| `AQuibarMetaFinal` (`Source/.../QuibarMetaFinal.*`) | C++ (actor) | Meta: zona, lanzamiento de latas en arco, puntos y resumen. `PuntosPorLata` (10), `PuntosPorPina` (5), `PuntosPorSegundoSobrante` (1), `OffsetBoca`, `AlturaArco`, `DuracionVuelo`, `DuracionMaxLanzamiento`, `EscalaLata`, `TarroVisual`, `NivelSiguiente` (`lvl2`), `NivelInicio` (`lvl1`). Instancia en lvl1: `Meta_Final`. |
| `UQuibarFinNivelWidget` (`QuibarFinNivelWidget.*`) | C++ (UMG por código) | Marcador, "+N" flotantes, resumen y botones Nivel 2 / Jugar de nuevo. |
| `QuibarGI::*` (`QuibarGIAcceso.h`) | C++ (helpers) | Acceso por nombre al GI y al corredor (Blueprint). |
| `BP_TarroBasura` | Blueprint | Ahora solo malla: su `Zona` está en `NoCollision`; la lógica vieja (`Cadencia`, `Fin`) quedó sin uso. |

## HUD y UI con el pack de arte (27-10-2026)

| Pieza | Tipo | Función |
|---|---|---|
| `UQuibarUiPack` (`QuibarUiPack.*`) | C++ | Referencias a `Content/Quibar/UI/Pack/T_Pack_*`; `UQuibarUiPack::Get()->Pina`, etc. |
| `QuibarUiHelpers.h` | C++ (helpers) | `Texto`, `Imagen`, `ImagenTam`, `Marco9`, `Panel`, `EnOverlay`. |
| `UQuibarHudWidget` (`QuibarHudWidget.*`) | C++ (UMG por código) | HUD de partida: vidas, reloj, progreso y contadores **distintos por nivel** (`bModoRio`: nivel 1 piñas + latas; nivel 2 solo el tarro contaminante, icono `T_Pack_Barril`). Creado por `AQuibarPlayerController` (`HudClass`). Reemplaza visualmente a `WBP_HUD` (que queda oculto, sin borrar). |
| `AQuibarNadoGameMode` (`QuibarNadoGameMode.*`) | C++ | Partida del nivel 2: reinicia y cuenta vidas/tiempo en el Game Instance (mismo estado que el nivel 1, así el HUD sirve en ambos), `QuitarVida` (descarga eléctrica), reinicio al agotarse. Usa `AQuibarPlayerController`. |
| `AQuibarZonaLiberacion` (`QuibarZonaLiberacion.*`) | C++ | Final del nivel 2: punto del río donde Quíbar suelta al pez rescatado. Con la red cortada y el nadador dentro: `TerminarNivel`, `SoltarPez`, `Celebrar` y pantalla `UQuibarFinalWidget`. Etiqueta `MetaNivel` (la barra del HUD mide hasta él). |


| `AQuibarCriatura` (`QuibarCriatura.h/.cpp`, `QuibarFaunaDatos.inl`) | Fauna del nivel 2 | Monta `Cuerpo` + piezas animadas de `/Game/Nivel2_Biobio/Fauna/<Especie>/` y reproduce la animación del GLB (`Content/Quibar/Fauna/nado.bin`, 24 fps). Propiedades: `Especie`, `bAnimar`, `VelocidadAnimacion`, `bFaseAleatoria`, `VelocidadNado`, `Recorrido`, `VelocidadGiro`. Datos regenerables con `SourceArt/glb2fauna.py`. |
| `AQuibarPezEsqueletico` (`QuibarPezEsqueletico.h/.cpp`) | Peces nuevos nivel 2 (01-12-2026) | Malla esquelética de `/Game/Nivel2_Biobio/Peces/<especie>/` con su clip en bucle (`Animacion`) y patrulla opcional (`VelocidadNado`, `Recorrido`, `VelocidadGiro`). `YawMalla` -90 (las mallas importadas miden en Y). Material `M_Pez_ColorVertice` (color por vértice). Convertidor: `SourceArt/glb2fbx_skel_color.py`. Sin colisión. |

## Nivel 2 — pesca y caída (28-10-2026)

| Pieza | Qué hace |
|---|---|
| `AQuibarPeligroPesca` (C++) | Zona alrededor de un aparejo (`ObjetoPesca`): al entrar el nadador, lo engancha, sube con él y muestra `ClasePanelPerdido` (`WBP_QuibarAtrapado`). |
| `AQuibarNadador::Atrapar()` | Quita control y colisión, reproduce `Hit` y deja a Quíbar colgando (cuerpo erguido). |
| `UQuibarCaidaWidget` (C++) | Base de `WBP_QuibarCaida` / `WBP_QuibarAtrapado`: entrada animada (`Panel`) y reinicio con Espacio, Enter, mando o botón `BotonReintentar`. |
| `/Game/Nivel2_Biobio/Props/Pack30_*` | 30 mallas (12 piedras, 8 algas, 10 flotadores) colocadas en `Angostura_Level2/Decoracion`. |

## Quíbar con pecera en la sala a pie (01-11-2026)

| Pieza | Qué hace |
|---|---|
| `/Game/Quibar/Personaje/Pecera/SKM_QuibarPecera` (+ `_Skeleton`, 9 `SKM_QuibarPecera_Anim_Bowl_*`, materiales) | Quíbar con la pecera de la Pocha en la cabeza (un solo cuerpo). Fuente (02-11-2026): `quibar_con_pecera_pocha_en_estomago_animado.fbx` (pecera a la altura del estómago, brazos menos visibles), procesado con `SourceArt/fbx_arreglar_huesos.py` + `SourceArt/fbx_pecera_vidrio.py` en `SourceArt/quibar_pecera_v2/`. Versión anterior (pecera en la cabeza) en `SourceArt/quibar_pecera/`. |
| `AQuibarNadador::MallaPecera`, `bUsarPeceraEnTierra`, `AnimPecera*` | Al entrar en modo tierra (`AQuibarZonaTierra`) la malla se cambia por la de la pecera y los clips de tierra por sus `Bowl_*` (Idle, Run, Jump_Start/Loop/Land, Celebrate); al volver al agua se restituye `SKM_Quibar`. La Pocha libre ya se oculta en tierra (`AQuibarRedRescate`), así que solo se ve en la sala. `ClipParaMalla`/`PonerMalla` hacen el cambio; `Bowl_Walk`, `Bowl_Turn` y `Bowl_Wobble_Save` quedan sin usar. |

## Plataformas de la sala a pie (03-11-2026, rehechas según el croquis del cliente)

Recorrido en 3 pisos dentro de la sala de lvl2 (carpeta `Angostura_Level2/Sala`, actores `N2_P01..P22`). Quíbar sale por la boca del tubo verde sobre la plataforma `N2_P00` (`TargetPoint_3` = (-4350, 0, -1580)). La sala vieja (`StaticMeshActor_38`) está bajada 100000 en Z, sin uso; el piso de la sala es el bloqueo invisible `N2_Sala_PisoInvisible` (`QuibarBloqueo_8`, cara superior en z -1939): pisarlo es caída (10-12-2026).

- **Piso 1 (hacia la derecha, z≈-1100):** ascensor 1 (x -3500, sube de -1850 a -1190) → escalonada fija → **plataforma eléctrica 1** → pasarela fija → **plataforma eléctrica 2** → isla → ascensor 2 (x 1200, sube de -1000 a -100).
- **Piso 2 (hacia la izquierda, z≈0):** cinta, pasarela, isla, escalonada, pasarela, isla (todas fijas, huecos de ~150 cm) → ascensor 3 (x -4300, sube de 80 a 780).
- **Piso 3 (hacia la derecha, z≈760):** barrido 1, pasarela, barrido 2, escalonada, barrido 3, pasarela, isla y escalonada final junto a la boca del tubo rojo (portal `N2_Salida_Der`).

Clases C++ nuevas (`QuibarElectricidad.h/.cpp`):

| Clase | Qué hace |
|---|---|
| `AQuibarPlataformaElectrica` | `SM_Plat13_PasarelaElectrica` (2 secciones: estructura + cables, `IndiceMaterialEnergia`=1). Ciclo `TiempoActivo` 2 s encendida + `TiempoApagado` 3 s apagada, `Fase` (s) para intercalar: la 1 usa Fase 0 y la 2 Fase 2 (encienden con 3 s de diferencia y 2 s cada una). Parpadea `TiempoAviso` antes de encender (`MI_Energia_Aviso`). Si está activa y Quíbar pisa la zona de descarga (deja 90 cm seguros en cada punta) reaparece en el extremo del que venía. |
| `AQuibarBarridoElectrico` | `SM_Plat15_BarridoBase` (plataforma segura, con colisión) + `SM_Plat15_BarridoArco` (barra, sin colisión) que va y viene por toda la plataforma (`Periodo`, `Fase`). Solo la barra electrocuta, siempre; quien la toca reaparece en el extremo contrario a la barra. |

Efecto visual (03-11-2026): mientras está activa, la eléctrica crepita (los cables alternan brillo pleno/medio a ~13 Hz), lanza `NumChispas` (≤16) barritas luminosas que saltan y caen, y enciende una luz cian sin sombras; el barrido lleva chispas y luz permanentes pegadas a la barra. Las chispas son `UStaticMeshComponent` con el cubo básico y `MI_Energia_Activa` (no `UInstancedStaticMeshComponent`: `M_Kiosco_Base` no tiene activado el uso con instancias y se veían grises). Electrocución (03-11-2026): `Descargar` llama a `AQuibarNadador::Electrocutar(Destino)`: Quíbar se queda quieto sin control con `Bowl_Electrocuted` (1,17 s; clip nuevo de `quibar_con_pecera_pocha_en_estomago_animado (1).fbx`, importado en `/Game/Quibar/Personaje/Pecera`) y al terminar reaparece en `Destino` y recupera el control. Efecto rayos X (como el estudio HTML, rehecho 03-11-2026): estroboscopio a 15 cuadros/s entre (1) silueta oscura azul del cuerpo con el esqueleto blanco por dentro y (2) destello celeste del cuerpo; el cuerpo nunca se oculta. Se cambian los materiales del cuerpo (no el vidrio) por MIDs de `M_RayosX_Cuerpo` (unlit, parámetro `Color`) y se restituyen al terminar. El esqueleto usa `M_RayosX_Huesos` (translúcido, sin prueba de profundidad: se ve a través del cuerpo): huesos con nudos en las puntas (un cilindro por hueso y una esfera por articulación, 34 huesos, siguen la pose con `GetBoneLocation`), cráneo con cuencas oscuras, 3 costillas y pelvis; más 10 rayos que parpadean desfasados. Se arma por código (`CrearRayosX/ActualizarRayosX`); no hace falta el FBX `quibar_esqueleto_rayos_x_electrocutado.fbx` del estudio (es una malla estática en T-pose). Dura al menos 1,8 s. Se fuerza `AlwaysTickPoseAndRefreshBones` mientras dura. `Bowl_Electrocuted_Loop` (0,8 s) quedó importado sin usar. Fuente procesada en `SourceArt/quibar_pecera_v3/`. La descarga usa `QuibarElectricidad::Descargar` = `FijarPuntoReaparicion` + `Reaparecer` (anim de golpe). Materiales nuevos: `MI_Energia_Activa/Aviso/Apagada` (padre `M_Kiosco_Base`). Fuentes: `SourceArt/plataformas/set_electrico/` (FBX originales), `set_electrico_split_ok/` (reparados; `separar_fbx_mallas.py` parte el FBX del barrido en base y barra), atlas en `SourceArt/Nivel2_Biobio_Texturas/represa_electricidad_atlas_1024.png` (sin usar: los materiales son colores). Las plataformas de 01-11/02-11 (set de 12 y 16 anteriores) se quitaron del nivel; sus mallas `SM_Plat01..12` se reutilizan.

`AQuibarNadador::SueloMortalZ/SueloMortalDesdeX` (-1810 / -3150)

**05-12-2026 — Solo las plataformas son apoyo (sala seca).** Las 23 plataformas de la sala (`N2_P00`…`N2_P22` y `N2_Plataforma_Balancin`) llevan la etiqueta `PlataformaSala` (`AQuibarNadador::TagPlataforma`). Si el nivel tiene actores con esa etiqueta, solo ellos cuentan como apoyo (`PisaPlataforma`); pisar el piso, un generador o cualquier otra cosa tras haber pisado una plataforma = `IniciarCaida` (quita 1 vida, queda tirado `DuracionCaida` y vuelve a la última plataforma). Sin actores marcados se mantiene la regla por altura (`AlturaSueloCaida`). Al añadir una plataforma nueva a la sala: **ponerle la etiqueta** o contará como suelo. `N2_P00_PlataformaTubo` bajó (parte superior a −1660) y se alargó hasta x −5150, de modo que sale de la boca del tubo verde de entrada (`N2_Destino_Sala` a z −1580); `N2_P22_Escalonada` se alargó hasta x 3349 y entra en la boca del tubo rojo de salida.
: si cae al piso de la sala a la derecha del primer pedestal reaparece (el piso queda dividido por pedestales y sin salida). La cápsula a pie mide 160 cm (`AlturaMediaCapsulaTierra`).

### Luz de la sala (02-11-2026)
`N2_PP_Sala` (PostProcessVolume local sobre la sala x −4950…3450, z −2200…1700, `BlendRadius` 200, prioridad 10): saturación 0,55-0,6, `ColorGain` (1,6; 1,2; 0,75) y `AutoExposureBias` +0,4 para que dentro no parezca bajo el agua. Más 6 `PointLight` `N2_Luz_Sala_0..5` (carpeta `Sala`, Movable, sin sombras, color cálido) puestas lejos delante del fondo (y = 1100, a z −300 y 700) con **caída lineal** (`bUseInverseSquaredFalloff` apagado, exponente 1), radio 42 m, `SourceRadius` 400 e intensidad 3: así la luz se reparte pareja y no hace círculos brillantes en las paredes (con caída cuadrática y luces a 3,5 m del fondo sí los hacía). Si en el PC del kiosco baja el FPS, borrar luces antes que el PP.


## Balancín de la sala (03-12-2026)
`AQuibarPlataformaBalancin` (C++, `QuibarPlataformaBalancin.h/.cpp`): gira sobre su centro según dónde se pare el personaje (usa su base de movimiento) y vuelve a nivelarse al bajarse; `AnguloMaximo` (20°), `Rapidez`. **Vuelco:** si el personaje se queda en una esquina (`ZonaEsquina` 0,6 del semilargo) sigue bajando a `VelocidadVuelco` (10°/s) hasta `AnguloVuelco` (34°), deja de frenarlo `TiempoVolcada` (1 s) para que caiga y luego se nivela. No subir `AnguloVuelco` de ~34°: hacia 36° el personaje pierde el suelo solo y el vuelco no se completa. En `lvl2`: `N2_Plataforma_Balancin` (malla `SM_Plat05_Cinta`).

## Puntaje y dificultad (05-11-2026)
Ver `Source/AI_Unreal_Test/QuibarPuntaje.h`: bono = segundos ganados sobre el tiempo de referencia (límite de Normal), total = (objetos + bono) × (Fácil 1 / Normal 1,25 / Difícil 1,5); tabla top 5 por nivel ordenada por puntos (`UQuibarSaveGame`, slot `Quibar_Records_v2`).

## Nombre del jugador (06-11-2026)
`UQuibarNombreWidget` (C++, UMG por código) pide el nombre al inicio de cada sesión desde el selector (`AQuibarSelectorController`, fase `Nombre`); queda en `AQuibarSelectorController::NombreJugador` y se guarda en los récords. `AQuibarPlayerController::VolverAlSelector(true)` termina la sesión (vuelve a pedir nombre).
- **02-12-2026:** apodo de **3 letras como máximo** (`UQuibarNombreWidget::MaxLetras`), sin tecla ESPACIO; con la 3.ª letra la selección salta a ¡LISTO!. Filtro de groserías en `QuibarFiltroNombres.h` (normaliza Ñ→N, números→letras, K/Q→C, Z→S, V→B y bloquea si cualquier trozo de 2–3 letras está en `Prohibidos()`; al rechazar borra el apodo y pide otro). Para agregar palabras, escribirlas ya normalizadas en esa lista.

`UQuibarTablaWidget` (C++, UMG por código): tabla "MEJORES PUNTAJES" (top 5 del nivel marcado, `MapasNiveles[IndiceNivel]`) visible en las fases Niveles/Dificultad del selector; la crea `AQuibarSelectorController::BeginPlay`. Fondo por nivel `T_Sel_Tabla_N1..3` (compuesto con `SourceArt/Puntajes/componer_tabla.py`); los textos van encima.

`UQuibarControlesWidget` (C++): panel "CONTROLES" arriba a la derecha del selector (reemplaza `Img_Barra`). `UQuibarSelectorHudBase::DesplazamientoTarjeta` baja la tarjeta del nivel.

## Nivel 3 — mapa v5 "Bosque Estrellado" (25-11-2026, reemplaza al v4)
- Fuente: `Quibar_Nivel3_BosqueEstrellado_Completo.glb` (Descargas). Conversor `SourceArt/glb2nivel3_v5.py` (OBJ en `SourceArt/Nivel3_v5/obj/`). El GLB trae los vértices ya en mundo, sin índices ni texturas: el color (por material y `COLOR_0` del terreno) se hornea en una **paleta** `T_N5_Paleta` (382 colores, 80×80, Nearest, sRGB) y cada vértice apunta a su texel → un solo material.
- Assets en `/Game/Nivel3_v5`: `SM_N5_solidos` (terreno, tablones, rocas de orilla, peldaños/puentes/barandas/pilares `Node_*` de mat 8/12/13/15 y placas planas verdes; colisión compleja), `SM_N5_decor` (árboles, sotobosque, cordillera; sin colisión), `SM_N5_emisivo` (luciérnagas, faroles; `M_N5_Emisivo`), `SM_N5_agua` (`M_N5_Agua`), `M_N5_Paleta`. Actores `N5_*` (carpeta `Nivel3_v5`). Los anillos de fondo `SM_N4_Anillo_*`, cielo-esfera, sol/luna y `QuibarCicloAmanecer` se conservan.
- Recorrido: pasarela de 194 tablones de y=+600 (z 2610) a y≈-24800 (z 450) en 4 tramos; entre ellos hay **3 huecos con pasos para saltar** (y -4736…-7680, -11912…-15040, -22124…-23964). Explanada final (represa) en y -24760…-27240, z 440. Ancho de la pasarela ≈ 5,8 m.
- Mecánicas recolocadas: `PlayerStart` (300, 250, 2730); 47 `QuibarRamita` a lo largo de los tramos; `QuibarParedesCorredor` (72 puntos por lado, ±312 cm del centro; en la explanada se abre a ±1250); 9 `QuibarZonaCaida_N5_*` (carpeta `Nivel3_v5/Caida`) bajo los 3 huecos, `Destino` en la tabla anterior al hueco; `QuibarTroncoRodante` en (784, -20400, 785) con zona en +900; `QuibarFinalNido` en (120, -24000, 872) (el nido queda en y≈-26300 sobre la explanada).
- Quitado del nivel: sólidos/decor/agua v4, 13 plataformas `N4_Plat_*`, 7 `QuibarPlataformaQuebradiza` (el v5 no tiene fosos con plataformas que se rompan) y el decor v3 residual (`SM_N3_Decor_v3` en el origen). Los assets v4 siguen en `/Game/Nivel3_v4` por si hay que volver.
- Colisión: para apagarla en decor/emisivo/agua hay que poner **ambos** campos (`collisionEnabled` y `collisionProfileName`) y `remove_collisions` en la malla; con solo el perfil el hull convexo seguía bloqueando el `PlayerStart` (el personaje aparecía en el origen, FindPlayerStart sin inicio válido).
- Ajustes (25-11-2026, tras probar el usuario): el conversor excluye los nodos 3690–3758 (ramitas de ejemplo: palo+piedra+anillo) y 3763–3767 (Quibar de muestra), y baja al terreno las plantas de espigas (mat 16/18, 36 vértices) que el GLB dejaba flotando 0,5–1,7 m. 10 rocas-obstáculo `N5_RocaObstaculo_*` (`SM_N5_roca`, ~75 cm, con colisión; carpeta `Nivel3_v5/Obstaculos`) alternadas a ±190 cm del centro en los tramos de tablas. `PlayerStart` movido a (0, −550, 2730): con el inicio en y=250 la cámara de la cuenta atrás nacía entre los dos primeros postes de la baranda (se veían como pilares negros enormes). Ramitas 0–2 recolocadas tras el nuevo inicio.
- Iluminación v5 (25-11-2026, referencia: HTML "Sendero nocturno estrellado"): el ciclo de `QuibarCicloAmanecer` ya existía pero no se notaba. Causas y arreglos: (1) el `PostProcessVolume_0` tenía exposición automática (histograma 0,1–0,5) que compensaba el cambio de luz → fijada en 0,2 (min = max); (2) la noche era más intensa que el día (`IntensidadLuna` 4 / `CieloNoche` 2,6) → 1,3 y 0,9; (3) `ProgresoMinimo` 0,14 → 0,03 para empezar en noche cerrada; (4) los anillos pintados del v4 daban de día un cielo gris con franja amarilla → `N4_Anillo_cielo`/`nubes` ocultos (componente `bVisible` falso; los otros 4 ya lo estaban) y el cielo es la esfera `SM_N3_CieloEsfera` con el nuevo `M_N5_Cielo` (unlit, degradado horizonte→cénit por `CameraVector`, colores `ColorHorizonte/ColorZenit` del `MPC_N3_Ciclo`). Recorrido del ciclo: noche (inicio) → alba (~26 %) → día (~52 %) → atardecer (final), por la posición Y del jugador. Verificado con capturas del editor a progreso 0, 0,6 y 0,88 (azul marino oscuro → azul claro → naranja con sol). **Falta:** estrellas de noche (el HTML las tiene; el cielo nuevo es solo degradado + luna) y que los faroles/luciérnagas se apaguen de día; no probado en PIE.
- Cámara al empezar (25-11-2026): con la misión/cuenta atrás el juego está en pausa y el `SpringArm` (`Brazo`) no se actualizaba; con `bEnableCameraLag` el brazo arrancaba además desde el origen del mundo → la cámara quedaba pegada al personaje a la altura de los ojos (los «pilares negros» eran sus piernas). `AQuibarPersonajeLibre`: `bEnableCameraLag=false` (ya suaviza `ActualizarCamara`) y `Brazo->PrimaryComponentTick.bTickEvenWhenPaused=true`. Recompilado; en PIE la cámara queda a ~275 cm sobre el pivote. `AQuibarCamaraCorredor` (nivel 1) tiene el mismo patrón y no se tocó.
- Ramitas como ruta (25-11-2026): 47 en 9 hileras de 2–5 (separación 230 cm, oscilación lateral ±120 cm, centradas en la pasarela, a +85 cm del suelo) solo sobre los tramos de tablas, esquivando las rocas; ya no hay ramitas fuera de la pasarela ni sobre los huecos.
- Persecución del tronco + cinemática (25-11-2026): nuevo `AQuibarPersecucionTronco` (C++, `QuibarPersecucionTronco.h/.cpp`; instancia `N5_PersecucionTronco` en (409, −17432, 1139), carpeta `Nivel3_v5/Tronco`) reemplaza a `QuibarTroncoRodante_0` (borrado) y al tronco decorativo del GLB (nodos 3759–3762, excluidos en el conversor). Secuencia: al entrar en `ZonaInicio` la cámara gira por delante de Quíbar y mira hacia atrás (`AQuibarPersonajeLibre::PonerCamaraAtras`; los controles siguen siendo del camino: arriba = acercarse a la cámara, izquierda/derecha invertidas), el tronco (`SM_N4_tronco`, escala Y 0,84 ≈ ancho del camino) cae del aire 22 m detrás y rueda por la línea central del corredor con el eje SIEMPRE de lado a lado (yaw del avance + giro sobre el eje Y de la malla); si alcanza a Quíbar lo aplasta (`Caer`: −1 vida, reaparece 8 m antes). A 15 m del borde del hueco 3 empieza la cinemática: controles bloqueados, Quíbar corre solo, `SaltarHacia(DestinoSalto)` (salto parabólico a la primera piedra, (990, −22540, 600)), cámara lateral (`CamaraCine`) y el tronco llega al borde y cae al agua; después la cámara vuelve a la normal (mezcla 0,9 s) y se devuelve el control. Si Quíbar cae al vacío a mitad de persecución se cancela. Parámetros editables en el actor (`Quibar|Tronco`, `Quibar|Cine`).
- Final (25-11-2026): `QuibarFinalNido_0` movido a (0, −25400, 700) —zona dentro de la plaza, ya no corta el recorrido antes de llegar— y `PuntoNidoRelativo` (0, −720, −96) para que el nido salga en el centro del pedestal (0, −26120, 604).
- Probado en PIE (nivel 3): la persecución arranca al entrar en la zona, la cámara se da vuelta y el tronco aparece cayendo; la cinemática lateral arranca y Quíbar corre al borde. **No verificado de punta a punta:** el salto automático a la piedra, la caída del tronco al agua y el regreso de la cámara (los teletransportes de la prueba activan la detección de caídas y cancelan la escena); tampoco el nido en el pedestal.
- Pendiente / no verificado: recorrido completo a pie (la ventana del editor en segundo plano no avanza el PIE), salto real entre los pasos de los 3 huecos, comportamiento del tronco rodante con el ancho de 5,8 m, `QuibarPlataformaQuebradiza` (queda sin uso en este nivel), y 3 ramitas menos que el máximo (47 de 50).

- Nivel negro en el exportado (02-12-2026): al **llegar desde el selector** (no al abrir `lvl3` directo) la captura única del `SkyLight` salía mal y suelo/árboles se veían negros. `AQuibarCicloAmanecer` ahora llama a `RecaptureSky` a los 0,3 s y 1,5 s de `BeginPlay` (con ticker: corre aunque el juego esté en pausa).

- Rocas con daño (02-12-2026): las 10 `N5_RocaObstaculo_*` ahora son `AQuibarRocaObstaculo` (C++, `QuibarRocaObstaculo.h/.cpp`) con las rocas del nivel 1 (`SM_Obs_01/03/07/09/12/14/16/17/21/23`) a escala 0,7 (≈125×107×93 cm), en las mismas posiciones. No bloquean: al solaparlas llaman a `AQuibarPersonajeLibre::Tropezar` (para 1 s, −1 vida, parpadeo 1,6 s, `Tropezando` → animación Stumble). Ignora el golpe con el control bloqueado (cinemática) o cayendo. `SM_N5_roca` queda sin uso.

- Luciérnagas en movimiento (02-12-2026): las 85 luciérnagas van en su propia malla `SM_N5_luciernagas` (actor `N5_Luciernagas`, sin sombra ni colisión) con `M_N5_Luciernaga` (unlit): World Position Offset en un nodo Custom (ruta errante: puntos al azar dentro de ±260 cm en X/Y y ±100 cm en Z, un punto nuevo cada 1,1–2 s, unidos con curva Catmull-Rom, más un temblor corto de ±6 cm; los senos anteriores hacían círculos) y pulso suave de brillo. El conversor pone en la UV de cada luciérnaga 2 números al azar, así cada una lleva su propio ritmo y recorrido; no usa CPU. El actor `N5_Emisivo` usa ahora `SM_N5_faroles` (lo demás que brilla, quieto); `SM_N5_emisivo` queda sin uso.

- Persecución del tronco, ajustes (02-12-2026, tras jugarlo el usuario): cámara hacia atrás más lejos (`DistanciaCamaraAtras` 1300, `PitchCamaraAtras` −27, `DesfaseCamaraAtras` 100); tronco más rápido y más cerca (`DistanciaOrigen` 1200, `VelocidadInicial` 600, `VelocidadMaxima` 880, `Aceleracion` 400; antes casi no podía alcanzar a Quíbar); la cinemática empieza a 6 m del hueco (`DistanciaCine` 600, antes 1500); 3 rocas nuevas `N5_RocaObstaculo_10..12` en el tramo (y = −18800, −19400 y −20700) que con las existentes obligan a zigzaguear. **Sin probar jugando.**

- Mejoras del nivel 3 (02-12-2026, pedido del usuario):
  - **Faroles y luciérnagas iluminan:** nuevo `AQuibarLucesEmisivas` (C++, `QuibarLucesEmisivas.h/.cpp`). Agrupa en el editor los vértices de la malla del actor `Fuente` (grupos de `TamanoGrupo` cm, tope `MaxLuces`) y guarda los centros en `Puntos`; al jugar pone una luz puntual sin sombras en cada uno, multiplicada por `LuzNoche` de `MPC_N3_Ciclo` (se apagan al amanecer). `Parpadeo` > 0 = cada luz respira a su ritmo. Instancias en `lvl3` (carpeta `Nivel3_v5/Luces`): `N5_LucesFaroles` (fuente `SM_N5_faroles`, 40 luces, `Intensidad` 5, radio 1200, ámbar) y `N5_LucesLuciernagas` (fuente `SM_N5_luciernagas`, 24 luces, `Intensidad` 2,5, radio 900, verde amarillo, parpadeo 0,7). **Caída suave** (`bCaidaSuave`, sin cuadrado inverso, `ExponenteCaida` 2, `Especular` 0,25): charco parejo de luz sin punto quemado junto al farol; `Intensidad` está en la escala de la luna (~1,3), no en candelas. Si cambia la malla: vaciar `Puntos`/botón **Calcular puntos**.
  - **Cámara de frente en la persecución:** `AQuibarPersonajeLibre` `DistanciaCamaraAtras` 1150, `PitchCamaraAtras` −21, `DesfaseCamaraAtras` −200 (negativo = pivote por delante de Quíbar): toma baja "Indiana Jones" con ~9 m de camino visible (la 1.ª versión 1700/−38/−350 parecía vista de satélite).
  - **Nido en el suelo y baile a la vista:** `AQuibarFinalNido` con `bApoyarEnSuelo` (traza hacia abajo al empezar) y nuevo componente `PuntoBaile` (`PuntoBaileRelativo`): en el nido 3 la Loica hace el breakdance ahí (`bBaileFueraDelNido`), no dentro del nido; llanto y pulgar siguen dentro del nido. En `lvl3`: `PuntoNidoRelativo` (−650, −720, −255) = nido en el suelo de la plaza a un lado del pedestal; `PuntoBaileRelativo` (0, −783, −96) = la Loica baila sobre el pedestal. La cámara mira entre nido y pedestal y se aleja `AlejarCamaraBaile` (1,45).
  - **Resumen de puntaje tras un ciclo del ave:** `AQuibarLoica::DuracionCiclo()` (vuelo 1,35 s + llanto 2,8 / pulgar 2,6 / baile 4,8) y `TiempoEscena()`; cuando se cumple (+`PausaTrasCiclo` 0,3 s) `AQuibarFinalNido::MostrarPanelFinal` crea `UQuibarFinNivel3Widget` (nuevo, `QuibarFinNivel3Widget.h/.cpp`: "¡NIVEL 3 COMPLETADO!", fila "Ramitas recogidas", sin piñas), con el diseño editable `/Game/Quibar/UI/WBP_FinNivel3` (copia de `WBP_FinNivel2`, 10-12-2026; asignado en `QuibarFinalNido_0.ClasePanelFinal`) con el resumen calculado al llegar (récord y puesto). Ya no vuelve solo al selector a los 12 s (`SegundosAntesDeVolver` queda de respaldo si no hay panel). `UQuibarFinNivelWidget::TextoSiguiente()` (virtual) para el texto del botón.
  - **Ronda 2 (02-12-2026):** noche → día al avanzar: `AQuibarCicloAmanecer` `ProgresoFinal` 0,6 y `CurvaAvance` 1,4 (antes llegaba a 1,0 = atardecer naranja al final; ahora la noche dura más al inicio y se termina de día). **Cinemática final:** tras el ciclo del ave `AQuibarFinalNido::EmpezarPanorama` oculta el HUD y lleva la cámara en `DuracionPanorama` (4 s) a una toma alta: `AlejamientoPanorama` (3200) atrás y `SubidaPanorama` (2500) arriba del foco (punto medio entre Quíbar y la Loica), mirando entre el foco y `PuntoRepresa` (`MezclaMiradaRepresa` 0,14) y abriendo el lente a `FOVPanorama` 82° (Quíbar, la Loica bailando, el nido y la represa entera); espera `PausaPanorama` (1,2 s) y muestra el resumen. La inactividad del controlador se apaga en `MostrarNido` (no manda al selector durante el baile y la cinemática).
  - **Optimización (02-12-2026):** sol con sombra dinámica hasta 70 m y 2 cascadas (exponente 2,5); SkyLight sin sombras; anillos de fondo, faroles, luciérnagas y agua sin proyectar sombra; `AQuibarLucesEmisivas` tickea a 20 Hz y no toca las luces si nada cambió; `AQuibarCicloAmanecer` no reaplica el ciclo si el progreso cambió < 0,0005; `AQuibarRamita` no anima si no se dibujó en los últimos 0,25 s.

## Nivel 3 — mapa v4 "Descenso Represa Nido" (18-11-2026, reemplazado por v5)
- Reemplaza el mapa del 11-11. Fuente: `Quibar_Nivel3_Descenso_Represa_Nido_Completo.glb` (generado con el HTML del estudio 3D; el exportador original tenía un bug: los `Float32Array` se copiaban truncados a enteros. Copia corregida: `SourceArt/Nivel3_v4/generador_nivel3_fix.html`; GLB bueno en `SourceArt/Nivel3_v4/salida/`; el GLB de la raíz del proyecto sigue corrupto).
- Conversor `SourceArt/glb2nivel3_v4.py` (OBJ con Y reflejada; manifest con coordenadas UE). Assets en `/Game/Nivel3_v4`: `SM_N4_solidos` (colisión compleja, doble cara), `SM_N4_decor`/`SM_N4_agua`/`SM_N4_Anillo_*` (sin colisión), `SM_N4_Plat_*` (13), `SM_N4_tronco` (eje largo en Y local), paleta `T_N4_Paleta` + `M_N4_Paleta`, `M_N4_Agua`, `M_N4_Anillo` + `MI_N4_Anillo_*`.
- Recorrido de y=0 (z 4600) a y≈-31300 (nido, z 550); 3 fosos (y≈-5500, -11200, -16700), tronco perseguidor en (683,-19600), agujero trampa en y≈-27800. Actores: `N4_Solidos`, `N4_Decor`, `N4_Agua`, `N4_Anillo_*`, plataformas `N4_Plat_*` (Listones = `AQuibarPlataformaQuebradiza`, Troncos = fijas), 50 `QuibarRamita` recolocadas, 4 `QuibarZonaCaida`, `QuibarParedesCorredor` (puntos = barandas), `QuibarFinalNido` (zona en y=-29000), `PlayerStart` (0,-250).
- **Trampa de colisión (18-11):** el OBJ de este GLB debe llevar las caras en el orden original (a,b,c); con (a,c,b) (usado en el mapa del 11-11) la normal de colisión queda invertida: el personaje salta y nunca aterriza (`MOVE_Falling` eterno, sin poder volver a saltar). Aplicado a `SM_N4_solidos`, `SM_N4_tronco` y `SM_N4_Plat_*` (los `*_flip.obj` de `SourceArt/Nivel3_v4/obj`). Si se regenera el mapa, importar los OBJ con ese orden.
- Fondo360 viejo, set de faroles y plataformas antiguas eliminados de `lvl3`. Se mantienen `QuibarCicloAmanecer`, cielo-esfera y sol/luna.

## Nivel 3 — mapa y set de plataformas (11-11-2026, reemplazado por v4)
- Mapa `/Game/lvl3` (mallas `SM_N3_*` en `/Game/Nivel3_Angostura`, materiales `M_N3_*`) y set `/Game/Nivel3_Props` (`SM_P_*`, materiales `M_N3P_*`). Conversores: `SourceArt/glb2nivel3.py` (mapa) y `SourceArt/glb2piezas_n3.py` (set); ver PLAN_DE_ACCION 11-11-2026.
- `AQuibarPlataformaQuebradiza` (C++): al pisarla tiembla `TiempoAntesDeRomper`, las piezas (`Piezas`, hasta 8, `SM_P_{cornisa|laja|tierra}_bN_s` con `Posicion` x = ±23,75/71,25/118,75) caen una tras otra y vuelve a aparecer tras `TiempoRegreso`. Detecta un `ACharacter` jugador en `ZonaPie`.
- `AQuibarTroncoRodante` (C++, malla `SM_P_tronco_main_s`): oculto hasta que el jugador entra en `ZonaActivacion`; cae `AlturaCaida`, rueda hacia el jugador (`TasaGiro`, `VelocidadMaxima`), lo empuja y aplica `Danio` (`ApplyDamage` + delegado `AlGolpearJugador`) y se despeña por el primer hueco (sin suelo bajo el centro). Se reinicia tras `TiempoReinicio`.
- Plataformas móviles: `AQuibarPlataformaMovil` con `Malla` = `SM_P_movil_losa_main_s` / `SM_P_movil_peldano_main_s`.
- Faroles (`SM_P_farol_*_main_{s,e,g}`: sólido, emisivo, vidrio) y luciérnagas (`SM_P_luci_*_main_l`) son decoración (StaticMeshActor).
- Ojo con las normales: las mallas importadas desde GLB necesitan el sentido de caras invertido para que el suelo sea sólido (los GLB son diestros, UE zurdo) y entonces el importador calcula las normales al revés; por eso todos los materiales `M_N3*` llevan una normal (0,0,−1) en `Normal`.

### Nivel 3: personaje, paredes y tronco (11-11-2026, 2.ª pasada)
- `AQuibarPersonajeLibre` + `AQuibarNivel3GameMode` (C++, `QuibarPersonajeLibre.h`): Quíbar de `BP_QuibarRunner` (`SKM_Quibar`, `UQuibarAnimadorTierra`, cápsula 35×90, salto 700 con gravedad 1,6 ≈ 1,5 m, velocidad 700) con movimiento libre, cámara fija pitch −30° / brazo 550 mirando a −Y, teclas por polling (W/↑ avanza = −Y, A/D = ∓X, Espacio o A del mando salta) y reaparición en el `PlayerStart` si cae por debajo de `CaidaMortalZ`. `lvl3` usa este GameMode (`WorldSettings.DefaultGameMode`).
- `AQuibarParedesCorredor` (C++): paredes invisibles (solo bloquean `Pawn`) a lo largo de dos polilíneas `PuntosIzquierda/Derecha` + cierre en los extremos. Instancia `N3_ParedesCorredor` (carpeta `Nivel3/Limites`, 56 puntos por lado, 112 cajas). Los puntos salen de la malla del terreno (UV u=0,35 y u=0,78 de cada fila; `SourceArt/Nivel3/corredor.json`, ancho 12–22 m). Las cajas son transitorias y se recrean en `BeginPlay`.
- `AQuibarTroncoRodante`: ahora el golpe se calcula contra el eje del tronco (largo en Y local), no contra su centro. `N3_Tronco` va con escala (2,2; 7; 2,2) ≈ 4,7 m de diámetro × 15 m de largo (tapa todo el sendero), cae desde 18 m a (162, 7900) y su zona de activación cubre todo el ancho en (500, 6700).

### Nivel 3: fondo 360 y ciclo sol/luna (11-11-2026)
- Mallas `SM_Fondo360_*` + `M_N3_Fondo_*` en `/Game/Nivel3_Fondo` (colocadas en `lvl3`, carpeta `Nivel3/Fondo`); `M_N3_Luna` (emisivo). `AQuibarCicloAmanecer` controla `MPC_N3_Ciclo` (`PesoNoche/Amanecer/Dia`, `FondoDia`, `ColorAnillos`, `ColorZenit/Horizonte/Sol`), sol (`N3_SolOrbe`), luna (`N3_LunaOrbe`), luces y niebla según el avance del jugador. Detalle en PLAN_DE_ACCION 11-11-2026 (4).

### Ramita recolectable (nivel 3, 11-11-2026)
- `AQuibarRamita` (C++, `QuibarRamita.h`): recolectable que suma `Valor` (1) a `Elementos` del GI; malla `/Game/Quibar/Meshes/SM_Ramita` (material `M_Ramita`, paleta `T_Ramita`). 50 instancias `Ramita_00…49` en `lvl3` (máximo permitido: 50). Conversor: `SourceArt/glb2obj_ramita.py`.
- Brillo: `M_Ramita` (emisivo, parámetro `Brillo`) + destello en estrella en `AQuibarRamita`.
- HUD del nivel 3: `UQuibarHudNivel3Widget` (hijo de `UQuibarHudWidget`; ramitas + pajarera, avance por Y, del `PlayerStart` al `AQuibarFinalNido` del mapa) usado por `AQuibarPlayerControllerNivel3` (lo asigna `AQuibarNivel3GameMode`). Iconos `T_Pack_Ramita`/`T_Pack_Pajarera`. En el nivel 2 la meta de la barra es `T_Pack_FamiliaPeces` (`IconoMeta` con `bModoRio`; generado con `SourceArt/Iconos/gen_icono_familia_peces.py`).

### Final del nivel 3: nido + Loica (11-11-2026)
- `AQuibarFinalNido` (zona + nido + ramitas voladoras; `ForzarNido` 1..3 para probar) y `AQuibarLoica` (ave articulada con 4 escenas; `bAutoReproducir`/`EscenaInicial` para probar). Assets en `/Game/Quibar/Final`. Conversor: `SourceArt/glb2loica.py`.
| `AQuibarCamaraCorredor` | C++ (11-11-2026) | Cámara de corredor de lvl1 (como la de lvl3): pivote centrado en el camino, usa el `CameraBoom` del Runner. Instancia `QuibarCamaraCorredor_0`. |
| `AQuibarFauna` | C++ (11-11-2026) | Animal de ambientación de partes rígidas animadas (10 especies de `QuibarFaunaDatos`): camina entre los puntos de `Ruta` y se detiene a comer. Mallas en `/Game/Quibar/Fauna/Mallas`. Instancias `QuibarFauna_0..9` en lvl1 (carpeta `Angostura_Level1/Fauna`). |
| `AQuibarFondoMapa` | C++ (12-11-2026) | Mapa visual de lvl2 = paisaje 2.5D del estudio `fondo_rio_biobio2.html`: 11 planos Unlit a su profundidad real (cielo… orillas, lecho submarino, interior de la represa, primer plano), oculta en juego el mapa 3D antiguo (`MapaAntiguoOculto`, conserva colisión). Materiales `M_Fondo_Opaco/Mascara/Translucido` y texturas `T_Fondo_*` en `/Game/Nivel2_Biobio/Fondo`. Instancia `QuibarFondoMapa_0`. |
| `SM_Nivel_Mapa` | Asset (12-11-2026) | Mapa 3D nuevo de lvl2 (del GLB `SM_Nivel_Rio_Biobio_seleccion_dia`): terreno, rocas, algas, represa; sin colisión; actor `StaticMeshActor_59`. Reemplaza visualmente al mapa viejo (oculto, con colisión). Ver bitácora 12-11-2026. |
| `AQuibarGuardianCaida` | C++ (22-11-2026, ampliado 02-12-2026) | Caída al vacío del nivel 1 (un actor en `lvl1`). Cuenta caída si: (a) los pies están más de `UmbralBajoCamino` (140 cm) bajo la altura del camino o fuera de su ancho + `MargenLateral` (150), aunque se pise suelo (el camino es la línea central de `QuibarParedesCorredor_0`); o (b) en el aire y > `UmbralCaida` bajo el último suelo pisado. Quita `VidasPorCaida`, reaparece en un punto firme del historial (retrocede `RetrocesoBase` + `RetrocesoPorReincidencia` por caída repetida en `VentanaReincidencia`) usando `Runner.Caer`/`Reaparecer` y `PosSegura`. |
| `AQuibarParedesCorredor` en `lvl1` | instancia (02-12-2026) | `Mirador_ParedesCorredor` (carpeta `Mirador`): paredes invisibles a ambos lados de todo el recorrido (borde = centro ± 410 cm, 34 puntos por lado, y = 390 … −32560, tapas en los extremos; solo bloquean `Pawn`, no la cámara). Copia de los puntos: `SourceArt/Nivel1_Mirador/pared_pts.json`. ⚠ Si cambia el mapa del nivel 1 hay que rehacerlos: el guardián de caídas usa esta línea. |
| `UQuibarMisionWidget` (`QuibarMisionWidget.*`) | C++ (25-11-2026) | **Pantalla de misión al empezar cada nivel** (pack de Gemini "Briefing v2", copia en `SourceArt/pantalla_mision/`): lienzo de 1920x1080 por código con posiciones medidas sobre los mockups (banner `¡AYUDA A QUÍBAR A ...!`, Quíbar señalando 3 pasos con iconos por nivel, tabla MEJORES PUNTAJES con el top 5 real del nivel (`UQuibarSaveGame::ObtenerTopRecords`), botón ¡JUGAR! y barra de controles). Textos de los pasos y títulos en `Titulo()`/`Paso()` del .cpp. Texturas `/Game/Quibar/Mision/T_Mision_*` (fondos reutilizan `T_Carga_BG_N1..3`). Entrada: ESPACIO/ENTER/A = jugar, ESC/B = volver al selector, o tocar el botón; se ignora mientras la pantalla de carga sigue abierta. `IniciarCuenta()` hace 3-2-1-¡YA! sobre el juego. Lo gestiona `AQuibarPlayerController::MostrarMision(nivel, bPartidaDirecta)`: **nivel 1** — `MostrarMenu(Preparar/Atracción)` (que llama el Blueprint) ahora muestra esta pantalla en vez de `WBP_Pantalla_Preparar`; ¡JUGAR! emite `MenuRoot->OnJugarSolicitado` y el Blueprint sigue con `OcultarMenu` + `ArrancarPartida` (su cuenta regresiva); **niveles 2 y 3** — se muestra sola en `BeginPlay` con el juego en pausa (`SetGamePaused`; el controlador sigue contando inactividad: `bShouldPerformFullTickWhenPaused`), y al pulsar ¡JUGAR! hace su propia cuenta y reanuda. 30 s sin tocar la misión = vuelve al selector (sesión terminada). `WBP_Pantalla_Preparar`/`WBP_MenuRoot` quedan sin uso visible (el MenuRoot se crea pero no se muestra). |
| `UQuibarPantallaCargaWidget` (`QuibarPantallaCargaWidget.*`) | C++ (25-11-2026) | **Pantalla de carga nueva** (pack de Gemini `Desktop/Assets`, copia en `SourceArt/pantalla_carga/`): lienzo de 1920x1080 por código (posiciones del HTML `00_Visor_Interactivo_Pantalla_Carga.html`) con fondo low-poly por nivel (N1 bosque, N2 río, N3 noche, otro = atardecer en la represa), viñeta, placa con el nombre del nivel, sticker 3D de Quíbar (uno de dos al azar) con resplandor pulsante, anillo giratorio y flotación, "CARGANDO..." con barra de progreso y piña como marcador, y tarjeta "¿SABÍAS QUE...?" con foto, nombre, nombre científico, dato y crédito. `Preparar(nivel, dato, título)`, `IniciarProgreso(desde, hasta, segundos)`. Textos de la tarjeta (02-12-2026): nombre y 706, científico y 782, dato y 820 (interlineado 0,94; caben 3 líneas), crédito y 976. Texturas `/Game/Quibar/Carga/T_Carga_*` (UI, sin mips; las pequeñas sin compresión). La usan `UQuibarTransicionBase` (cambio de mapa: cubre el `PanelCarga` de `WBP_Transicion`; la salida llena la 1ª mitad de la barra y la llegada la 2ª; `SegundosCarga` ahora 3 s) y `UQuibarFundidoWidget` (tubo; la barra dura `DuracionCarga`, el título es el `Mensaje` del portal). Los títulos de nivel están en `TituloNivel()` del .cpp (los del pack: Caminata al mirador / Aventura bajo el río Biobío / Descenso a la represa Colbún). |
| `QuibarDatosCuriosos` (`QuibarDatosCuriosos.*`, `QuibarDatosCuriososDatos.inl`) | C++ (25-11-2026; JSON 08-12-2026) | **Editable (08-12-2026):** lee `Contenidos/contenidos_educativos.json` (junto al exe, si no en la carpeta del proyecto): por dato `nivel` 1–3 (sin `id`: se quitó para evitar errores del personal), `nombre`, `cientifico`, `dato` (≤220 car.), `imagen` (ruta relativa, JPG/PNG cuadrado, se carga con `FImageUtils::ImportFileAsTexture2D` y queda en caché) y `credito`. Valida cada dato y omite los malos; si el archivo falta, no es JSON o no queda ningún dato, usa el banco interno de abajo. Imagen que falta → `T_Dato_XX` si el nombre del archivo es uno de los 28 originales (`ImagenesOriginales`). Escribe `Contenidos/registro_contenidos.txt`; `NuevaSesion()` relee el JSON si cambió su fecha. `Build.cs` agrega `Json` y copia `Contenidos/` al empaquetado como `NonUFS`. Las 28 imágenes de `Contenidos/imagenes` son los JPG encuadrados que venían dentro de `T_Dato_XX`. Banco interno:  **35 datos curiosos con foto** de `Datos_curiosos_Angostura_ampliado.docx` (14 de nivel 1, 10 de nivel 2, 11 de nivel 3) para la pantalla de carga. **Azar sin repetición por sesión:** `Elegir(nivel)` toma uno al azar del nivel al que se va (cualquiera si se va al selector) que no haya salido; si se agotan los del nivel vuelve a empezar. `ElegirPendiente`/`TomarPendiente` hacen que la carga de salida y la de llegada muestren el mismo dato. `NuevaSesion()` (en `AQuibarPlayerController::VolverAlSelector(bFinSesion)`, `VolverAlInicioKiosco` e inactividad) vacía la lista: tras ganar, perder o inactividad pueden repetirse. Fotos `/Game/Quibar/DatosCuriosos/T_Dato_01..28` (en `DirectoriesToAlwaysCook`). Se regeneran con `SourceArt/gen_datos_curiosos.py "<ruta al .docx>"` (escribe el `.inl` y `SourceArt/datos_curiosos/`; luego reimportar las fotos). **Encuadre (02-12-2026):** el recuadro de la tarjeta es cuadrado y antes recortaba al centro (la pocha se veía a la mitad). Ahora cada foto se entrega ya cuadrada (512×512) con el animal o planta completo según su caja en `SUJETO` del script; las que no caben (peces alargados) van enteras sobre la misma foto difuminada. Al cambiar el documento hay que revisar esas cajas. Reimportar = borrar `T_Dato_XX` e importar de nuevo (grupo UI, `TC_EditorIcon`, sin mips). |
| `AQuibarFlechaGuia` (`QuibarFlechaGuia.*`) + `SM_FlechaGuia`, `M_FlechaGuia`, `T_FlechaGuia` (`/Game/Quibar/Materiales`) | C++ + malla lowpoly (25-11-2026) | Flecha lowpoly facetada (prisma hexagonal + punta piramidal, paleta amarillo/dorado/naranja) que flota sobre Quíbar en el nivel 2 y **apunta siempre** al pez atrapado (`AQuibarRedRescate`); no se oculta por distancia ni por zona, sólo al liberar al pez o terminar/agotarse la partida. La crea `AQuibarNadoGameMode` al empezar (`bFlechaGuia`); no está en el mapa. Su tamaño se compensa con la distancia de cámara (`DistanciaCamaraReferencia` 3200; a pie la cámara está a 1300). Ajustes: `AlturaSobreNadador` (540), `Escala` (4.2: Quíbar mide ~410 cm), `AdelantoHaciaCamara`, `Balanceo`. La malla y la paleta se regeneran con `SourceArt/gen_flecha_guia.py` (salida en `SourceArt/flecha_guia/`). Material con luz (`BaseColor` = paleta, emisivo = paleta × `Brillo` 0,55). Componentes `Movable` (las mallas estáticas nacen `Static` y se quedaban en el origen). |
| `UQuibarCansadoWidget` | C++ (22-11-2026) | Panel de fin por TIEMPO "¡Quíbar se cansó!" armado por código (hijo de `UQuibarCaidaWidget`). Lo muestran `UQuibarAnimadorTierra` (niveles 1 y 3, `ClasePanelCansado`/`RetardoPanelCansado`) y `AQuibarNadoGameMode` (nivel 2). `AQuibarNivel3GameMode` lleva ahora el reloj del nivel 3 (`TiempoLimite` 120 s). |
| `AQuibarPersonajeLibre::Caer` | C++ (22-11-2026) | Caída al vacío del nivel 3: bloquea, cae con animación, quita vida y reaparece en el `Destino` de la zona o en un punto firme del historial. `AQuibarZonaCaida.Destino` es en coordenadas de MUNDO. |

## Mandos (C++)

- `QuibarMandos` (`QuibarMandos.h/.cpp`): lee con SDL3 los mandos que no son XInput y los entrega como `Gamepad_*` al jugador principal; suelta botones y ejes al desconectarse. Registrado en `AI_Unreal_Test.cpp`. Detalle en docs/02.

## Glifos por dispositivo (05-12-2026)

| Pieza | Tipo | Función |
|---|---|---|
| `QuibarDispositivo` (`QuibarDispositivo.h/.cpp`) | C++ (namespace) | Último dispositivo usado (teclado, Xbox, PlayStation, Nintendo) con un procesador de entrada de Slate; `Glifo(Accion, Disp)` y `Nombre(...)` para Aceptar / Volver / Mover. PlayStation usa ✕, ○ y la palanca izquierda. |
| `UQuibarGlifoWidget` | C++ widget | `Crear(WidgetTree, Accion, Escala, bSoloMando)`: imagen del botón que cambia sola al cambiar de dispositivo. |
| `/Game/Quibar/UI/Glifos/T_Glifo_*` | Texturas | `PS_Cruz`, `PS_Circulo`, `PS_Cuadrado`, `PS_Triangulo`, `PS_Palanca`, `Cruceta`, `Flechas` (fuente `SourceArt/Glifos/generar_glifos.py`). |
| `UQuibarControlesWidget` | C++ widget | Panel CONTROLES del selector (MOVER / ELEGIR / VOLVER / AJUSTES): con mando, armado por código con `UQuibarGlifoWidget`; con teclado, `PanelPC` = textura `T_Sel_ControlesPC` (compuesta con `SourceArt/ControlesPC/componer_panel.py`) + textos. |

## Calidad gráfica y sombra simple (14-12-2026)

- `UQuibarCalidadSubsystem` (C++, GameInstance): perfiles F1 Bajo / F2 Medio / F3 Alto; **Bajo por defecto** en el kiosco; fija la resolución de render del perfil.
- `UQuibarAmbienteSubsystem` (C++, World): recaptura las luces de cielo al cargar el nivel y crea `AQuibarSombraSimple`.
- `AQuibarSombraSimple` (C++, no colocable): sombra circular bajo el personaje cuando las sombras están apagadas (Bajo). Valores editables: `Diametro`, `OpacidadMax`, `AlturaMax`, `DistanciaBusqueda`.
- `/Game/Quibar/Materiales/M_SombraSimple`: material unlit Modulate de dos caras con degradado radial (excepción a `M_Kiosco_Base`: necesita mezcla, no es opaco). La carpeta se cocina siempre (`DirectoriesToAlwaysCook`).
