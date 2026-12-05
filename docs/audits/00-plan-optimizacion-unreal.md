# Auditoría de Rendimiento y Plan de Optimización — Proyecto Angostura (Unreal Engine 5.8)

**Fecha:** 2026-12-05  
**Modo:** Solo lectura (no se modificó ningún actor, material, Blueprint ni archivo de configuración del proyecto).  
**Nivel abierto inspeccionado vía MCP:** `/Game/Selector/lvl_selector` (91 actores totales: 80 `StaticMeshActor`, 1 `SkeletalMeshActor`, 2 luces, 1 `ExponentialHeightFog`).  
**Archivos revisados:** `AI_Unreal_Test.uproject`, `Config/DefaultEngine.ini`, estado de `Config/DefaultScalability.ini` (inexistente), actores/mallas/materiales/texturas/Blueprints vía MCP de Unreal Engine y código C++ en `Source/AI_Unreal_Test/`.

---

## Resumen Diagnóstico (Hallazgos Verificados)

### 1. Configuración Global del Motor (`AI_Unreal_Test.uproject` y `Config/DefaultEngine.ini`)
El proyecto (UE **5.8**) ya aplica un **"Perfil KIOSCO"** en `Config/DefaultEngine.ini` con muchas tecnologías pesadas desactivadas, pero presenta inconsistencias importantes y **carece de `Config/DefaultScalability.ini`**:

| Característica | Estado en `.ini` / Editor | Observación |
|---|---|---|
| **Lumen GI / Reflections** | **Desactivado** (`r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`, `r.Lumen.TraceMeshSDFs=0`) | Correcto para PC modesto. |
| **Nanite** | **Desactivado** (`r.Nanite.ProjectEnabled=False`, `r.Nanite=0`) | `bGenerateNaniteFallbackMeshes=True` sigue activo innecesariamente en `WindowsTargetSettings`. |
| **Virtual Shadow Maps (VSM)** | **Desactivado** (`r.Shadow.Virtual.Enable=0`) | Correcto; usa CSM estándar. |
| **Anti-Aliasing / TSR** | **FXAA** (`r.AntiAliasingMethod=1`, `r.DefaultFeature.AntiAliasing=1`) | TSR (4) está desactivado. En Forward Shading (`r.ForwardShading=True`), MSAA 2x/4x o FXAA son opciones válidas. |
| **Distance Field Shadows** | **Desactivado globalmente** (`r.GenerateMeshDistanceFields=False`) | Sin embargo, `DirectionalLight` en `lvl_selector` tiene `bUseRayTracedDistanceFieldShadows=True`. |
| **Volumetric Fog** | **Desactivado** (`r.VolumetricFog=0` y `bEnableVolumetricFog=False` en `ExponentialHeightFog`) | `DirectionalLight` y `SkyLight` mantienen `VolumetricScatteringIntensity=1`. |
| **Static Lighting** | **Desactivado** (`r.AllowStaticLighting=False`) | Impide hornear luz estática (lightmaps), obligando a que toda la iluminación sea dinámica incluso con Forward Shading y Lumen apagados. |
| **Ray Tracing / Skin Cache** | `r.RayTracing=False`, pero `RayTracingMode=Full` en `WindowsTargetSettings` y `r.SkinCache.CompileShaders=True` | Sobrecarga de compilación/VRAM de shaders sin uso real. |
| **Texture Streaming Pool** | `r.Streaming.PoolSize=512` (512 MB) | Crítico en conjunto con las **55 texturas 2K–8K sin mipmaps (`TMGS_NoMipmaps`) y sin compresión (`TC_EditorIcon`)** detectadas. |
| **`Config/DefaultScalability.ini`** | **No existe** | No hay perfiles Bajo/Medio/Alto calibrados; los cambios de `sg.*` en runtime pueden sobreescribir los CVars de `[SystemSettings]`. |

---

### 2. Escena y Actores Actuales (`/Game/Selector/lvl_selector` vía MCP)
* **Luces en escena:**
  * `DirectionalLight`: `Mobility=Movable`, `CastShadows=True`, `DynamicShadowDistanceMovableLight=40000` (400 m), `DynamicShadowCascades=4`, `bUseRayTracedDistanceFieldShadows=True`.
  * `SkyLight`: `Mobility=Movable`, `CastShadows=True`, `bRealTimeCapture=False`.
  * `APointLight` dinámico (`LuzQuibar` creado en `QuibarSelectorController.cpp:211-220`): `Movable`, pero correctamente con `SetCastShadows(false)`.
* **Mallas estáticas (80 únicas, 129.862 triángulos totales):**
  * **80 de 80 mallas (100%) tienen `LOD Count = 1` (sin LODs)**.
  * **74 de 80 mallas (92,5%) usan `CTF_UseComplexAsSimple`** (colisión compleja por triángulo usada como colisión simple), incluyendo árboles lejanos (`SM_G_Arboles_Lejanos_Sin_Sombra`, **25.844 tris**), sets decorativos (`SM_Sel_Deco_30_Set_Araucarias_Del_Alto_Biobio`, **17.280 tris**; `SM_Sel_Deco_31_Set_Robles_Y_Coigues_Nativos`, **12.096 tris**), agua, anillos de fondo, nubes y hologramas.
  * **79 de 80 `StaticMeshActor` tienen `CastShadow=True`** — el **único** con `CastShadow=False` es `Fondo_Cielo`. Incluso `Arboles_Lejanos_Sin_Sombra` (25.844 tris), `Anillo_00_cielo` a `Anillo_04_colinas` y las superficies de agua proyectan sombras dinámicas.
  * **36 actores ocultos de una versión anterior (`/Game/Selector/Nuevo/SM_Sel_*`)** siguen presentes en `lvl_selector` (`bHidden=True`, 0 visibles), manteniendo referencias de mallas/texturas en memoria y cuerpos `CTF_UseComplexAsSimple` en la escena de físicas.
  * **80 de 80 `StaticMeshActor`** tienen `LDMaxDrawDistance = 0` (sin culling por distancia).
  * **Overlap Events:** 0 de 80 `StaticMeshActor` tienen `bGenerateOverlapEvents=True` en `lvl_selector` (correcto).
* **Actores con Tick real (`bCanEverTick=True` y `bStartWithTickEnabled=True`):**
  * En `lvl_selector` (editor estático): solo `AbstractNavData-Default`.
  * En los Blueprints y clases C++ de jugabilidad: `BP_Recolectable`, `BP_Basura`, `BP_QuibarPlayerController` y más de 20 clases C++ de juego tienen `bCanEverTick=True` con `TickInterval=0` (cada frame).

---

### 3. Blueprints, Código C++, Materiales y Texturas
* **Blueprints y C++ (cuellos de botella de CPU por frame):**
  * `BP_Recolectable` y `BP_Basura`: `bCanEverTick=True` y `bStartWithTickEnabled=True` (`TickInterval=0`) en cada instancia solo para ejecutar la función `Flotar`.
  * `Source/AI_Unreal_Test/QuibarEtiquetasWidget.cpp:50-71` (`NativePaint`): ejecuta **dos `TActorIterator` completos por frame** (`AQuibarCriatura` y `AQuibarPezEsqueletico`) + proyección 3D→2D y medición de texto Slate en cada cuadro.
  * `Source/AI_Unreal_Test/QuibarCriatura.cpp:410-413` y `Source/AI_Unreal_Test/QuibarPezEsqueletico.cpp:175-176` (`SeguirSuelo`): ejecutan `LineTraceMultiByChannel` de 3.400 unidades con **`bTraceComplex = true`** en cada `Tick`.
  * `Source/AI_Unreal_Test/QuibarTroncoRodante.cpp:214-219`: `LineTraceSingleByChannel` con **`bTraceComplex = true`** y `GetPlayerPawn` en `Tick`.
  * `Source/AI_Unreal_Test/QuibarZonaLiberacion.cpp:42-106`: `Tick` permanente (no se desactiva al completar `bCompleta=true`), actualiza intensidad de `PointLight` cada frame y hace polling con `Cast<AQuibarNadador>` + `IsOverlappingActor` en lugar de usar eventos de overlap.
  * `Source/AI_Unreal_Test/QuibarFlechaGuia.cpp:54-95`: llama `GetPlayerPawn`, `GetGameMode` + `Cast<AQuibarNadoGameMode>` y `GetPlayerCameraManager` cada frame en `Tick`, incluso estando oculta.
  * `WBP_HUD`: grafos extensos (`AnimarHUD` con 164 nodos, `ActualizarHUD` con 81 nodos).
* **Materiales (87 materiales propios del juego revisados):**
  * Los conteos de expresiones son bajos y saludables (máximo 40 en `M_Kiosco_Sky`, mayoría entre 2 y 13).
  * **Problema principal:** la gran mayoría de materiales opacos sólidos (`M_Selector_Atlas`, `M_Selector_Detalle`, `M_G_Paleta`, `M_Kiosco_Base`, `M_Nivel1_Base`, `M_Nido1/2/3`, `M_Ramita`, `M_Loica`, `Recolectables_Agua_Atlas_Mat`) tienen **`TwoSided = True`**, desactivando el backface culling y duplicando trabajo de sombreado.
  * Materiales translúcidos con iluminación completa (`BLEND_Translucent` + `MSM_DefaultLit` + `TwoSided=True`): `M_G_Agua`, `M_Nivel1_AguaBase`, `Quibar_Glass_Mat` (muy costosos en Forward Shading).
* **Texturas (301 texturas propias del juego revisadas):**
  * Distribución: **202** ≤ 512px | **44** de 1024px | **40** de 2048–3072px | **15** de 4096–8192px (**55 texturas ≥ 2K**).
  * **Hallazgo crítico de VRAM:**
    * Texturas panorámicas de hasta **8192×1524** (`T_Fondo_Lecho`), **8192×672** (`T_Fondo_PrimerPlano`), **6144×2172** (`T_Fondo_Orillas`), **4096×1536** (`T_Fondo_Valle`) y **4072×2308** (`T_Fondo_Interior`) con dimensiones **no potencia de dos** y **`TMGS_NoMipmaps`** (no pueden hacer streaming ni reducir mips).
    * **18+ texturas 3K–4K sin compresión (`TC_EditorIcon` = RGBA8 sin comprimir, 4x–8x más VRAM que BC7/DXT)** en anillos de fondo de `Selector`, `Nivel1_Mirador` y `Nivel3_v4` (ej. `T_Anillo_nubes`, `T_Anillo_cerros`, `T_Anillo_colinas`, `T_N4_R1..R4_*`).
    * Texturas de cielo marcadas erróneamente como mapa de normales (`TC_Normalmap` / `TEXTUREGROUP_WorldNormalMap`): `/Game/Selector/GLB/Tex/T_Anillo_cielo` (4096×1024), `/Game/Nivel1_Mirador/Texturas/T_Anillo_cielo` (2048×768) y `/Game/Nivel3_v4/Ciclo/T_N4_R0_dia` (2048×768).

---

## Nivel 1 (Gratis en FPS) — Ganancia sin pérdida visual perceptible

1. **Corregir compresión y mipmaps de las texturas 2K–8K (Ahorro masivo de VRAM y tirones):**
   * Cambiar todas las texturas de anillos/fondos que usan `TC_EditorIcon` (sin comprimir) a `TC_Default` (DXT1/DXT5/BC7).
   * Corregir las 3 texturas de cielo con `TC_Normalmap` (`T_Anillo_cielo`, `T_N4_R0_dia`) a `TC_Default` y `TEXTUREGROUP_World` / `TEXTUREGROUP_Skybox`.
   * Reescalar a potencia de 2 (ej. `2048×512` o `2048×1024` máx.) y habilitar `TMGS_FromTextureGroup` (mipmaps) para que entren al Texture Streaming Pool de 512 MB.
2. **Eliminar o mover a un subnivel de respaldo los 36 actores ocultos `/Game/Selector/Nuevo/SM_Sel_*` de `lvl_selector`:**
   * Hoy permanecen ocultos (`bHidden=True`) pero cargan geometría, materiales y cuerpos físicos `CTF_UseComplexAsSimple` en memoria.
3. **Desactivar `CastShadow` en geometría de fondo y no-proyectora en `lvl_selector` (y replicar el criterio en `lvl1`/`lvl2`/`lvl3`):**
   * Desactivar `CastShadow` en `Arboles_Lejanos_Sin_Sombra` (25.844 tris), `Anillo_00_cielo`, `Anillo_01_nubes`, `Anillo_02_cordillera`, `Anillo_03_cerros`, `Anillo_04_colinas`, `Agua_*` y `Holo_*`.
4. **Quitar `CTF_UseComplexAsSimple` de mallas decorativas y de fondo (74 de 80 mallas en `lvl_selector`):**
   * Cambiar a `NoCollision` en árboles lejanos, anillos panorámicos, cielo, nubes, hologramas y decoración fuera del área caminable; usar colisión simple (cajas/cápsulas) en edificios y props cercanos.
5. **Desactivar `TwoSided` en materiales opacos cerrados:**
   * Desmarcar `TwoSided` en `M_Selector_Atlas`, `M_Selector_Detalle`, `M_G_Paleta`, `M_Kiosco_Base`, `M_Nivel1_Base`, `M_Nido1/2/3`, `M_Ramita`, `M_Loica` y `Recolectables_Agua_Atlas_Mat`. Reduce el sombreado de caras ocultas sin ningún cambio visual en mallas cerradas.
6. **Eliminar `TActorIterator` y `Cast` repetidos por frame en C++:**
   * `QuibarEtiquetasWidget.cpp`: cachear referencias débiles (`TWeakObjectPtr`) a criaturas/peces al inicio del nivel o mediante registro en el `GameMode`, en lugar de iterar el mundo entero dentro de `NativePaint` cada frame.
   * `QuibarZonaLiberacion.cpp`: reemplazar el polling de `IsOverlappingActor` en `Tick` por `OnComponentBeginOverlap` y llamar `SetActorTickEnabled(false)` cuando `bCompleta == true`.
   * `QuibarFlechaGuia.cpp`: cachear `PlayerPawn`, `GameMode` y `CameraManager` en `BeginPlay` y desactivar `Tick` cuando la flecha está oculta.
   * `QuibarCriatura.cpp` / `QuibarPezEsqueletico.cpp` / `QuibarTroncoRodante.cpp`: cambiar `bTraceComplex` de `true` a `false` en los `LineTrace` y reducir la frecuencia de `SeguirSuelo` (ej. cada 0.05–0.1 s o solo cuando el actor se desplaza horizontalmente).
7. **Limpiar flags residuales en `Config/DefaultEngine.ini`:**
   * Cambiar `r.SkinCache.CompileShaders=False`, `bGenerateNaniteFallbackMeshes=False` y `RayTracingMode=Disabled` (ya que Nanite y Ray Tracing están apagados).
   * En `DirectionalLight` de `lvl_selector`, desactivar `bUseRayTracedDistanceFieldShadows=False` (no tiene efecto con `r.GenerateMeshDistanceFields=False`).

---

## Nivel 2 (Equilibrio Calidad/Rendimiento) — Alto impacto con mínima pérdida visual

1. **Generar LODs automáticos en todas las mallas > 1.000 triángulos (0% tienen LODs hoy):**
   * Priorizar `SM_G_Arboles_Lejanos_Sin_Sombra` (25.844 tris), `SM_Sel_Terreno_*` (4.600–8.800 tris), `SM_G_Caminos_Durmientes_Y_Soleras` (3.756 tris) y equivalentes en `lvl1`, `lvl2` y `lvl3`: generar 3 LODs (100% / 50% / 20%) y configurar `LDMaxDrawDistance` en props pequeños/lejanos.
2. **Reducir rango y cascadas de sombra dinámica en `DirectionalLight`:**
   * En `lvl_selector`, bajar `DynamicShadowDistanceMovableLight` de `40000` (400 m) a `12000–18000` (120–180 m, suficiente para el diorama visible) y `DynamicShadowCascades` de `4` a `2–3`.
   * Evaluar desactivar `CastShadows` en `SkyLight` (o usar iluminación estática/estacionaria horneada habilitando `r.AllowStaticLighting=True` si el ciclo día/noche no exige sombra dinámica en todo el mapa).
3. **Mover la animación `Flotar` de `BP_Recolectable` y `BP_Basura` fuera de `Event Tick`:**
   * Reemplazar el `Tick` por instancia por un desplazamiento vertical en el material (World Position Offset con nodo `Time` + `Sine`), o bien establecer `TickInterval = 0.033` (30 Hz) y desactivar `Tick` cuando el objeto esté lejos de cámara (`MaxDrawDistance` / culling).
4. **Optimizar materiales translúcidos en Forward Shading:**
   * Cambiar `M_G_Agua`, `M_Nivel1_AguaBase` y `Quibar_Glass_Mat` de `MSM_DefaultLit` a `MSM_Unlit` (simulando brillo especular/fresnel barato en el shader) o desactivar `TwoSided` en superficies planas de agua vistas solo desde arriba.
5. **Aplicar `MaxTextureSize` y `LODGroup` coherentes en texturas 2K–8K:**
   * Limitar fondos panorámicos a `2048` px de ancho en perfil Alto y `1024` px en perfil Bajo/Medio mediante `LODGroup` + `MaxTextureSize` (actualmente las texturas 8K tienen `MaxTextureSize=8192` explícito).
6. **Optimizar `WBP_HUD`:**
   * Evitar ejecutar los 164 nodos de `AnimarHUD` cada frame cuando los valores no cambiaron (activar animaciones solo por evento o `Tick` condicional con bandera de estado sucio).

---

## Nivel 3 (Perfil Bajo / PC Modesto) — Configuración Recomendada de `Config/DefaultScalability.ini`

Actualmente el proyecto **no tiene `Config/DefaultScalability.ini`**, por lo que cambiar niveles de calidad (`sg.*`) usa los valores por defecto de UE 5.8 (pensados para PCs modernos con Deferred/TSR). Se recomienda crear `Config/DefaultScalability.ini` con tres perfiles calibrados para **Bajo (`@0`)**, **Medio (`@1`)** y **Alto (`@2`)**, manteniendo el renderizador ligero (Forward Shading, sin Lumen/Nanite/VSM):

```ini
; =============================================================================
; Config/DefaultScalability.ini — Perfiles recomendados Proyecto Angostura
; Nivel 0 = Bajo (PC modesto / GPU integrada)
; Nivel 1 = Medio (PC gama media / portátil dedicada entrada)
; Nivel 2 = Alto (PC potente / máxima nitidez sin Lumen ni Nanite)
; =============================================================================

[ResolutionQuality@0]
r.ScreenPercentage=75

[ResolutionQuality@1]
r.ScreenPercentage=85

[ResolutionQuality@2]
r.ScreenPercentage=100

[ViewDistanceQuality@0]
r.SkeletalMeshLODBias=1
r.ViewDistanceScale=0.5
r.StaticMeshLODDistanceScale=2.0
foliage.LODDistanceScale=0.5

[ViewDistanceQuality@1]
r.SkeletalMeshLODBias=0
r.ViewDistanceScale=0.75
r.StaticMeshLODDistanceScale=1.35
foliage.LODDistanceScale=0.75

[ViewDistanceQuality@2]
r.SkeletalMeshLODBias=0
r.ViewDistanceScale=1.0
r.StaticMeshLODDistanceScale=1.0
foliage.LODDistanceScale=1.0

[AntiAliasingQuality@0]
r.AntiAliasingMethod=0
r.PostProcessAAQuality=0

[AntiAliasingQuality@1]
r.AntiAliasingMethod=1
r.PostProcessAAQuality=2

[AntiAliasingQuality@2]
r.AntiAliasingMethod=1
r.PostProcessAAQuality=4

[ShadowQuality@0]
r.ShadowQuality=1
r.Shadow.MaxResolution=512
r.Shadow.MaxCSMResolution=512
r.Shadow.CSM.MaxCascades=1
r.Shadow.DistanceScale=0.4
r.Shadow.RadiusThreshold=0.08
r.Shadow.CSM.TransitionScale=0.5

[ShadowQuality@1]
r.ShadowQuality=2
r.Shadow.MaxResolution=1024
r.Shadow.MaxCSMResolution=1024
r.Shadow.CSM.MaxCascades=2
r.Shadow.DistanceScale=0.65
r.Shadow.RadiusThreshold=0.05
r.Shadow.CSM.TransitionScale=0.8

[ShadowQuality@2]
r.ShadowQuality=3
r.Shadow.MaxResolution=2048
r.Shadow.MaxCSMResolution=2048
r.Shadow.CSM.MaxCascades=3
r.Shadow.DistanceScale=1.0
r.Shadow.RadiusThreshold=0.03
r.Shadow.CSM.TransitionScale=1.0

[TextureQuality@0]
r.Streaming.MipBias=1
r.MaxAnisotropy=2
r.Streaming.PoolSize=400

[TextureQuality@1]
r.Streaming.MipBias=0
r.MaxAnisotropy=4
r.Streaming.PoolSize=768

[TextureQuality@2]
r.Streaming.MipBias=0
r.MaxAnisotropy=8
r.Streaming.PoolSize=1536

[EffectsQuality@0]
r.TranslucencyLightingVolume.Dim=16
r.RefractionQuality=0
r.SSR.Quality=0
r.SSS.Quality=0
r.VolumetricFog=0
r.MaterialQualityLevel=0
r.DetailMode=0

[EffectsQuality@1]
r.TranslucencyLightingVolume.Dim=24
r.RefractionQuality=0
r.SSR.Quality=0
r.SSS.Quality=0
r.VolumetricFog=0
r.MaterialQualityLevel=1
r.DetailMode=1

[EffectsQuality@2]
r.TranslucencyLightingVolume.Dim=32
r.RefractionQuality=1
r.SSR.Quality=0
r.SSS.Quality=1
r.VolumetricFog=0
r.MaterialQualityLevel=1
r.DetailMode=2

[PostProcessQuality@0]
r.MotionBlurQuality=0
r.AmbientOcclusionLevels=0
r.DepthOfFieldQuality=0
r.BloomQuality=0
r.LensFlareQuality=0
r.Tonemapper.Quality=2

[PostProcessQuality@1]
r.MotionBlurQuality=0
r.AmbientOcclusionLevels=0
r.DepthOfFieldQuality=0
r.BloomQuality=2
r.LensFlareQuality=0
r.Tonemapper.Quality=3

[PostProcessQuality@2]
r.MotionBlurQuality=0
r.AmbientOcclusionLevels=1
r.DepthOfFieldQuality=1
r.BloomQuality=4
r.LensFlareQuality=0
r.Tonemapper.Quality=5

[FoliageQuality@0]
foliage.DensityScale=0.35
grass.DensityScale=0.25
foliage.MinimumScreenSize=0.03

[FoliageQuality@1]
foliage.DensityScale=0.65
grass.DensityScale=0.5
foliage.MinimumScreenSize=0.02

[FoliageQuality@2]
foliage.DensityScale=1.0
grass.DensityScale=1.0
foliage.MinimumScreenSize=0.01
```

### Notas de aplicación para el Perfil Bajo / PC Modesto
* En `BP_QuibarGameInstance` (al arrancar), detectar hardware o exponer un selector de calidad que invoque `UGameUserSettings::SetOverallScalabilityLevel(0/1/2)` seguido de `ApplySettings(false)`.
* Mantener `t.MaxFPS=60` (o `30`/`45` opcional en PC muy modesto) y `r.Streaming.LimitPoolSizeToVRAM=1` en `DefaultEngine.ini` para evitar sobreasignación de VRAM en GPUs integradas.
