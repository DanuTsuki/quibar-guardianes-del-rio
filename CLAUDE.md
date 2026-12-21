# CLAUDE.md — Quíbar y sus aventuras: Guardianes del Río

Runner 3D de kiosco para el Centro de Visitantes Angostura (Colbún S.A.). Unreal Engine **5.8**, proyecto **híbrido C++/Blueprint** desde el 26-10-2026
(`AI_Unreal_Test.uproject`; el gameplay sigue en Blueprint, el menú nuevo usa C++ + UMG), 100 % offline, objetivo **30 FPS** en un all-in-one táctil con GPU integrada.
Idioma del equipo y del editor: **español**.

## Requisitos que no se negocian

- **Jugabilidad estilo Crash Bandicoot (26-10-2026, aprobado por el docente):** el jugador controla avance y movimiento lateral libre dentro de un pasillo con vallas (mando/teclado; táctil pendiente), salto. Ver docs/02.
- **Decisión 24-10-2026 (prevalece lo que pide el profesor):** 3 corazones (cada tropiezo quita 1), tiempo límite (contra reloj), tabla de posiciones global por tiempo (pendiente). Al agotarse tiempo o vidas Quíbar se detiene cansado. Contador de elementos ambientales (piñas del pino; ya reemplazaron las gotas). Ver [docs/07_OBSERVACIONES_PROFESOR.md](docs/07_OBSERVACIONES_PROFESOR.md).
- Sesiones de 2–3 min, reinicio automático por inactividad.
- Datos curiosos (texto + imagen + crédito) desde `Contenidos/contenidos_educativos.json` + `Contenidos/imagenes/` junto al ejecutable (banco interno si falta o está roto; `registro_contenidos.txt` informa errores; guía para el personal en `Contenidos/LEEME.txt`). ✅ 08-12-2026. Los demás textos de UI siguen en el código.
- Tipografía corporativa **Montserrat Bold/ExtraBold** (pendiente de importar).
- Render kiosco: Forward Shading, sin Lumen/Nanite/VSM/Substrate, SM5. No reactivarlos.

## Menú nuevo: arquitectura híbrida C++/UMG (26-10-2026)

Flujo: Atracción → Misión → Preparar → (cuenta 3-2-1 → juego) → Resultado; inactividad 30 s → Atracción.
C++ en `Source/AI_Unreal_Test/` (módulo `AI_Unreal_Test`, prefijo `Quibar*`); widgets en `Content/Quibar/UI/Menu/`.
El `WBP_Menu` antiguo sigue siendo el que usa el juego hasta migrar (ver docs/06).

| Clase C++ | Hijos UMG | Función |
|---|---|---|
| `UQuibarMenuRootWidget` | `WBP_MenuRoot` | `WidgetSwitcher` `Pantallas` (orden = enum `EPantallaMenu`), `IrAPantalla`, fade `AnimFadeOut/In` opcionales, foco al CTA |
| `UQuibarPantallaBase` | `WBP_Pantalla_*` | `BotonCTA`, `AlPulsarCTA`, `NotificarJugar`; subclases `UQuibarPantallaPreparar` (chips, top 5, ¡JUGAR!) y `UQuibarPantallaResultado` |
| `UQuibarButtonBase` | `WBP_BotonQuibar`, `WBP_BotonToque` | `Boton`, escala 0.96/1.06, `ColorFondo`, `SetSeleccionado`, `bBloqueado`, `OnClick` |
| `UQuibarPasoMisionBase` | `WBP_PasoMision` | número, ícono, verbo, detalle por instancia |
| `UQuibarSaveGame` | – | `FRecordData`, top 5 por tiempo, slot `Quibar_Records` (⚠ convive con `SG_Ranking` BP: unificar) |
| `AQuibarPlayerController` | `BP_QuibarPlayerController` (reparent pendiente) | crea el menú, inactividad 30 s (`OnInactividadExpirada`), modo de entrada |

Nombres de widgets exigidos por `BindWidget`: `Pantallas`, `Boton`, `BotonCTA`, `ChipFacil/Normal/Dificil`, `Txt_RecN1..5`, `Txt_RecT1..5`.
Con el editor abierto no se compila C++: **Claude lo hace él mismo** (cerrar el editor → `Build.bat` → abrir con `-ExecCmds="ModelContextProtocol.StartServer"` → comprobar el puerto 8000); pasos exactos en [docs/05_HERRAMIENTAS_MCP.md](docs/05_HERRAMIENTAS_MCP.md#compilar-c-con-el-editor-abierto-procedimiento-de-claude-01-11-2026). El usuario no tiene que compilar.

**C++ preferido para lógica nueva (27-10-2026):** el proyecto cuenta con C++ además de Blueprint, y cuando es mejor se hace en C++.
Usar **C++** para lógica, estado, comparaciones/ramas y clases base (actores, componentes, GameInstance, SaveGame, widgets base).
Dejar en **Blueprint** solo lo visual y ajustable por instancia: mallas, materiales, valores, hijos de las clases C++ y el gameplay ya existente.
Motivo: el editor está en español y los nodos por MCP son frágiles (IDs localizados, `if`/`==` del DSL no existen, `Desiguala(==)` es en realidad `NotEqual`,
la ejecución no se conecta sola); en C++ no hay esa fricción y se lee mejor. Patrón: clase C++ `Quibar*` + hijo `BP_*` que solo asigna malla/valores.
No migrar el gameplay existente sin pedirlo; aplica a lo nuevo.

## Dónde está cada cosa (leer antes de tocar)

| Si vas a… | Lee |
|---|---|
| Entender el proyecto, carpetas, Blueprints y cadena de arranque | [docs/01_ARQUITECTURA.md](docs/01_ARQUITECTURA.md) |
| Cambiar movimiento, ruta (splines), carriles, entrada, cámara, personaje | [docs/02_MOVIMIENTO_Y_RUTA.md](docs/02_MOVIMIENTO_Y_RUTA.md) |
| Tocar gotas, contador del Game Instance o el HUD | [docs/03_RECOLECTABLES_Y_HUD.md](docs/03_RECOLECTABLES_Y_HUD.md) |
| Tocar render, iluminación, cielo, materiales, rendimiento, kiosco | [docs/04_RENDER_KIOSCO.md](docs/04_RENDER_KIOSCO.md) |
| Automatizar el editor por MCP (herramientas, trampas del editor en español) | [docs/05_HERRAMIENTAS_MCP.md](docs/05_HERRAMIENTAS_MCP.md) |
| Saber qué falta y en qué orden | [docs/06_ESTADO_Y_PENDIENTES.md](docs/06_ESTADO_Y_PENDIENTES.md) |
| Ver el plan por fases y la bitácora cronológica completa | [PLAN_DE_ACCION.md](PLAN_DE_ACCION.md) |

## Mapa mínimo del juego

```
BP_QuibarGameMode ─▶ BP_QuibarRunner (pawn) + BP_QuibarPlayerController (entrada, cámara, crea WBP_HUD)
BP_QuibarRunner.Tick ─▶ ActualizarCarril(Dt) ─▶ AvanzarSpline(Dt)   (sigue Ruta/RutaIzq/RutaDer de BP_RutaQuibar)
BP_Recolectable (gota) ─ overlap ─▶ BP_QuibarGameInstance.AgregarElemento ─▶ WBP_HUD lo muestra
```

Código en `Content/Quibar/{Blueprints,Input,UI}`; nivel único `/Game/lvl1`; arte en `Content/Nivel1_Angostura`.
El camino va en **-Y**; la derecha del jugador es **+X**.

## Índice de código (qué asset/función tocar)

Definición completa de cada pieza: [Content/Quibar/README.md](Content/Quibar/README.md). **Leer solo el asset que toca el cambio.**
✅ existe · ⬜ por crear (ver plan de migración en el README).

| Tema | Asset → función |
|---|---|
| Arranque, pawn/controller | `BP_QuibarGameMode`; `BP_QuibarPlayerController.ConfigurarEntrada` |
| Estado global (vidas, tiempo) | `BP_QuibarGameInstance` → ✅ `QuitarVida`, `GanarVida`, `ActualizarTiempo(Dt)`, `ReiniciarPartida`, vars `Vidas/VidasMax/TiempoLimite(90)/TiempoRestante/Agotado`; `AgregarElemento` (piñas), ✅ `AgregarBasura`, vars `Basura/Meta`; ⬜ `AgregarPina`/dificultad |
| Avance por spline / velocidad | `BP_QuibarRunner.AvanzarSpline` → destino `AC_MovimientoRuta` ⬜ |
| Carriles | `BP_QuibarRunner.ActualizarCarril` → destino `AC_Carriles` ⬜ |
| Cámara / caída | `BP_QuibarRunner.ConfigurarCamara` → destino `AC_Camara` ⬜ |
| Tropiezo / vidas / fin de partida | `BP_QuibarRunner`: ✅ `Tropezar` (sin empuje) → `RegistrarChoque` → `QuitarVida`; Tick → `ActualizarPartida(Dt)` → `Agotarse` → `ReiniciarNivel` (6 s). Destino modular: `AC_Tropiezo`, `AC_Vidas` ⬜ |
| Caída al vacío (nivel 1) | `AQuibarGuardianCaida` (C++, actor `QuibarGuardianCaida_0` en `lvl1`): detecta caída real o estar bajo/fuera del camino (línea de `QuibarParedesCorredor_0`, que además son las paredes invisibles), quita 1 vida, reaparece en punto firme del historial (retrocede más si reincide) y reutiliza `Runner.Caer`/`Reaparecer` (rama `Z<PosSegura−100` de `RevisarCaida` desconectada) |
| Caída en la sala del nivel 2 | `AQuibarNadador` (`PisaPlataforma`, `IniciarCaida`): solo los actores con etiqueta `PlataformaSala` son apoyo; tocar otra cosa = −1 vida y vuelve a la última plataforma. Plataforma nueva en la sala → ponerle la etiqueta |
| Recorrido / splines | `BP_RutaQuibar` |
| Piñas (ya reemplazan las gotas), basura, corazón, reloj | `BP_Recolectable` (hoy piña), ✅ `BP_Basura` → `AgregarBasura`; corazón/reloj ⬜; futura base `BP_RecolectableBase` ⬜ |
| Nivel 3 (mapa v5 "Bosque Estrellado" 25-11-2026: `/Game/Nivel3_v5`, `SourceArt/glb2nivel3_v5.py`; plataformas que se rompen/móviles, tronco rodante, faroles) | `/Game/lvl3`, `AQuibarPlataformaQuebradiza`, `AQuibarTroncoRodante`, `AQuibarPlataformaMovil`, `AQuibarPersonajeLibre`, `AQuibarParedesCorredor`; ver `Content/Quibar/README.md` (Nivel 3) y bitácora 11-11-2026 |
| Meta: tarro y lanzamiento de basura | ✅ `BP_TarroBasura` (`Cadencia`, `Fin`), `BP_BasuraTiro.Lanzar`, `BP_QuibarRunner.LlegarMeta`, `GI.Meta` |
| Obstáculos, plataformas, vallas | `BP_ObstaculoBase`, `BP_PlataformaMovil`, `BP_Valla` ⬜ |
| Puzzles (obsoleto) | `BP_CompuertaPuzzle`, `WBP_Puzzle_Timing`; `Runner.PausarPuzzle/ReanudarPuzzle` |
| Audio (música, efectos, ambiente) | ✅ `UQuibarAudioSubsystem` (`ReproducirSFX`, `CambiarMusica`, `AcentoMusical`) + `/Game/Quibar/Audio/DA_BancoSonidos`; enums en `QuibarAudioTipos.h`; eventos comunes de los 3 niveles en `UQuibarAudioEventos` (tabla `ConfigDeNivel`), los propios en cada clase C++ con `UQuibarAudioSubsystem::Obtener(this)`; WAV fuente en `SourceArt/Audio` → `Quibar.Audio.Importar`; consola `Quibar.Audio.*`; ajustes del usuario (5 volúmenes guardados en el PC, slot `Quibar_AjustesAudio`) en `UQuibarAjustesSonidoWidget` (TAB/Y en el selector o `Quibar.Ajustes`) |
| Guardado a prueba de archivos dañados | `QuibarSaveSeguro` (`Cargar`/`Guardar`/`Borrar`: valida el `.sav`, aparta `.corrupto`, restaura `.bak`, suma `.crc`); lo usan `UQuibarSaveGame` y `UQuibarAudioSubsystem`. Scripts del kiosco en `Kiosco/` (reapertura automática, respaldo, guía) |
| Timer, ranking, dificultad | `AC_Temporizador`, `AC_Ranking`/`SG_Ranking`, `DT_Dificultad` ⬜ |
| HUD / menús | `WBP_HUD` (`ActualizarHUD` datos; ✅ `AnimarHUD`/`AnimarProgreso` animación), `WBP_Menu` (✅ intro animada, `IniciarCuenta` → cuenta 3-2-1-¡YA! → `Comenzar`; `AnimarMenu`/`Entrada`) |
| Calidad gráfica, sombras, luz de cielo | `UQuibarCalidadSubsystem` (F1/F2/F3, Bajo por defecto, `r.ScreenPercentage` 75/85/100), `Config/DefaultScalability.ini` (Bajo sin sombras), `UQuibarAmbienteSubsystem` (recaptura SkyLight, crea la sombra), `AQuibarSombraSimple` + `M_SombraSimple`; ver docs/04 |
| Glifos por mando | `QuibarDispositivo` + `UQuibarGlifoWidget` (teclado/Xbox/PlayStation) |
| Entrada | `IMC_Quibar`, `IA_*`; mandos no XInput (PS4/PS5/otros): `QuibarMandos` (C++, SDL3 en `Source/ThirdParty/SDL3Quibar`), ver docs/02 |

## Cómo modificar lo más habitual

| Quiero… | Dónde |
|---|---|
| Ajustar la ruta o los carriles | Seleccionar `RutaQuibar` en `lvl1`, editar los splines `Ruta` / `RutaIzq` / `RutaDer` y guardar el nivel. |
| Velocidad / ancho de carril / rapidez de cambio | `BP_QuibarRunner`: `VelocidadBase` (800, variable editable; `AvanzarSpline` usa `Velocidad`), `ActualizarCarril` (200 y 14). |
| Cámara | `BP_QuibarPlayerController.ConfigurarEntrada` (pitch -30°), `BP_QuibarRunner.ConfigurarCamara` (850). |
| Añadir/mover piñas | Instancias de `BP_Recolectable` en `lvl1` (carpeta `Angostura_Level1/Pinas`). |
| Cambiar la forma de la piña | Componentes de `BP_Recolectable`, **y luego re-crear las instancias** del nivel (guardan valores viejos). |
| Icono, posición o fuente del contador | `WBP_HUD` (`Img_Moneda`, `Txt_Puntos`, slot de `Caja`). |
| Cambiar el modelo del personaje | `BP_QuibarRunner` → `CharacterMesh0` (malla + AnimBP). Ver nota de aceleración en docs/02. |
| Probar sin teclado | PIE + `ObjectTools.get_properties` sobre `BP_QuibarRunner_C_0`; poner `Carril` en el CDO para forzar un carril. |

## Reglas de trabajo

1. **No modificar** `/Game/ThirdPerson` ni `/Game/Characters` (plantilla): crear hijos/assets nuevos.
2. Materiales nuevos = instancias de `M_Kiosco_Base`. Mallas nuevas = Nanite desactivado.
3. Tras editar assets por herramientas, **guardar explícitamente** (`save_assets`) y verificar; no confiar en que quedó sucio.
4. Al automatizar el nivel: nunca usar `set_actor_transform` con transform parcial (resetea la ubicación a 0).
5. Verificar cada cambio de lógica en PIE (leer variables o capturar el editor) y revisar `LogBlueprint` por errores.
6. Cada cambio relevante se anota en `PLAN_DE_ACCION.md` (bitácora) y, si cambia el diseño, en el `docs/` correspondiente.
7. No inventar assets de marca (logos, tipografía corporativa): pedirlos al cliente.
8. Descargar archivos externos (fuentes, imágenes) solo con aprobación del usuario.
9. **Código modular:** una responsabilidad por asset, lógica en componentes `AC_*`, comunicación por interfaces `BPI_*` y dispatchers,
   funciones cortas. Nada grande en `BP_QuibarRunner`. Cada cambio de asset/función actualiza `Content/Quibar/README.md` y el índice de arriba.
   Ver las reglas completas en ese README. Las observaciones del profesor están en [docs/07_OBSERVACIONES_PROFESOR.md](docs/07_OBSERVACIONES_PROFESOR.md).

## Conexión con el editor

`.mcp.json` apunta a `http://127.0.0.1:8000/mcp`. Si da `ECONNREFUSED`: Claude abre el editor con
`-ExecCmds="ModelContextProtocol.StartServer"` (ver docs/05) o se ejecuta `ModelContextProtocol.StartServer` en su consola. Detalles y trampas en [docs/05_HERRAMIENTAS_MCP.md](docs/05_HERRAMIENTAS_MCP.md).

## Estado resumido (21-10-2026)

Hecho: render kiosco, ruta por splines con 3 carriles, salto, animación de correr, cámara, 111 gotas, contador y HUD.
Siguiente: obstáculos con tropiezo, meta + zona de la Pocha, máquina de estados con un solo botón, JSON de textos,
pantallas UMG, fuente Montserrat, medición en el PC real. Lista completa en [docs/06_ESTADO_Y_PENDIENTES.md](docs/06_ESTADO_Y_PENDIENTES.md).

## Importar FBX (Claude lo hace por MCP)

Usar `StaticMeshTools.import_file` (no hay otra vía) y luego material, Nanite apagado y **colisión `CTF_UseComplexAsSimple`** (el import genera un casco convexo que rellena todo el volumen). Procedimiento completo, ejes, ubicación de las secciones del mapa del nivel 2 y trampas en [docs/05_HERRAMIENTAS_MCP.md](docs/05_HERRAMIENTAS_MCP.md#importar-fbx-al-proyecto-por-mcp-procedimiento-de-claude). Los FBX nuevos se dejan en una carpeta del proyecto (`Nivel 2 mapa/`, `zona 2/`) y se importan a `/Game/Nivel2_Biobio`.
