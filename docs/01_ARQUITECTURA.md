# 01 · Arquitectura general

Proyecto: **Quíbar y sus aventuras — Guardianes del Río** (Centro de Visitantes Angostura, Colbún S.A.).
Motor: Unreal Engine 5.8, proyecto **solo Blueprint** (`AI_Unreal_Test.uproject`). Kiosco táctil, 100 % offline.

## Resumen del juego (estado actual)

Runner 3D de recorrido lineal automático: el jugador corre solo por un camino (desde el cartel
"Angostura" hasta el mirador), cambia de carril (izquierda / centro / derecha), salta y recoge
**gotas de agua** (elementos ambientales). No hay Game Over, vidas ni puntaje competitivo.

## Mapa de carpetas

| Ruta | Contenido |
|---|---|
| `Config/DefaultEngine.ini` | Perfil de render **kiosco**, mapa por defecto, GameMode y GameInstance. Ver `04_RENDER_KIOSCO.md`. |
| `Content/lvl1` (`/Game/lvl1`) | Único nivel. Desde 17-11-2026 usa el mapa del GLB `Nivel1_Caminata_Mirador` (`/Game/Nivel1_Mirador`; ver bitácora de `PLAN_DE_ACCION.md`), 62 piñas, 25 latas, 34 obstáculos, luces y anillos de fondo. Respaldo del anterior: `/Game/lvl1_respaldo_mapa_anterior`. |
| `Content/Quibar/Blueprints` | Toda la lógica del juego (ver tabla siguiente). |
| `Content/Quibar/Input` | Enhanced Input: `IMC_Quibar`, `IA_Izquierda`, `IA_Derecha` (el salto reutiliza `IA_Jump` de la plantilla). |
| `Content/Quibar/UI` | `WBP_HUD` (contador) y `T_IconoGota` (icono 2D). |
| `Content/Nivel1_Angostura` | Arte del nivel (mallas, materiales `M_Kiosco_Base`, `M_Kiosco_Sky`, `Gota_agua`…). |
| `Content/ThirdPerson`, `Content/Characters` | Plantilla de UE (personaje, AnimBP `ABP_Unarmed`). **No se modifican**; se hereda de ellos. |
| `PLAN_DE_ACCION.md` | Plan por fases + bitácora cronológica de todo lo hecho. |
| `docs/` | Documentación por tema (este directorio). |

## Blueprints de `Content/Quibar/Blueprints`

| Blueprint | Responsabilidad | Documento |
|---|---|---|
| `BP_QuibarGameMode` | Define `BP_QuibarRunner` como pawn y `BP_QuibarPlayerController` como controlador. | 02 |
| `BP_QuibarPlayerController` | Añade el contexto de entrada, fija la cámara (pitch/yaw) y crea el HUD. | 02, 03 |
| `BP_QuibarRunner` | Personaje jugable (hijo de `BP_ThirdPersonCharacter`). Avanza por el spline, carriles, cámara. | 02 |
| `BP_RutaQuibar` | Actor con 3 splines (`Ruta`, `RutaIzq`, `RutaDer`). Es el recorrido. | 02 |
| `BP_Recolectable` | Gota de agua recogible (overlap → suma 1). Antes se llamaba `BP_Coleccionable` (puede quedar un redirector). | 03 |
| `WBP_Menu` (UI) | Menú de inicio con botón JUGAR. Lo crea el controller; al pulsar quita el menú y activa el Tick del peón. | 03 |
| `BP_QuibarGameInstance` | Estado que persiste entre niveles: contador `Elementos`. | 03 |

## Cadena de arranque

`Config/DefaultEngine.ini` → `GameDefaultMap=/Game/lvl1` + `GlobalDefaultGameMode=BP_QuibarGameMode`
+ `GameInstanceClass=BP_QuibarGameInstance`.
`lvl1` también fija el GameMode en World Settings y tiene `PlayerStart_1` en (0, -269, 93) con yaw -90.

1. GameMode instancia `BP_QuibarRunner` + `BP_QuibarPlayerController`.
2. Controller (BeginPlay): `ConfigurarEntrada` (mapping context + rotación de cámara), crea/añade `WBP_HUD` y `WBP_Menu`.
   El runner nace con el Tick desactivado: no avanza hasta que se pulsa JUGAR.
3. Runner (BeginPlay): `IniciarRuta` (busca el `BP_RutaQuibar` del nivel) y `ConfigurarCamara`.
4. Runner (Tick): `ActualizarCarril(Dt)` → `AvanzarSpline(Dt)`.

## Geometría del nivel (útil para editar)

- El camino va en dirección **-Y** (yaw -90); la **derecha del jugador es +X**.
- Cartel "Angostura" en y ≈ -712; Meta/mirador en y ≈ -45000. Longitud total ≈ 45 km de unidades (≈ 450 m).
- Hitos (TargetPoints): Start (0,-1500), Forest (0,-12000), Bridge (0,-22500), Climb (0,-33500), Lookout (0,-44500).
- El sendero es una meseta plana de ≈ 5,5 m de ancho; los carriles están a ±200 cm del centro.

## Reglas de trabajo del proyecto

1. **No editar** los Blueprints de la plantilla (`/Game/ThirdPerson`, `/Game/Characters`); se crean hijos o assets nuevos.
2. El personaje es un **placeholder**: cuando diseño entregue el modelo de Quíbar solo hay que cambiar malla/AnimBP
   en `BP_QuibarRunner` (componente `CharacterMesh0`). Ver `02_MOVIMIENTO_Y_RUTA.md`.
3. Todo texto educativo irá en `contenidos_educativos.json` junto al ejecutable (pendiente, ver `06_ESTADO_Y_PENDIENTES.md`).
4. Mantener el perfil de render kiosco (Forward, sin Lumen/Nanite). Ver `04`.
