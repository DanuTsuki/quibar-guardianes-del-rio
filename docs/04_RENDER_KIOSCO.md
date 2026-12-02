# 04 · Render, optimización y modo kiosco

Objetivo: **30 FPS estables** en un all-in-one táctil con GPU integrada, 100 % offline.

## Perfil de render (`Config/DefaultEngine.ini`)

`[/Script/Engine.RendererSettings]`:

- `r.ForwardShading=True` (no deferred). Sin Lumen (`DynamicGlobalIlluminationMethod=0`), sin reflejos (`ReflectionMethod=0`),
  sin distance fields, sin Virtual Shadow Maps (`r.Shadow.Virtual.Enable=0`).
- `r.Nanite.ProjectEnabled=False`, `r.Substrate=False`, `r.RayTracing=False`.
- Sin motion blur, AO, bloom, lens flare. `AntiAliasingMethod=1` (FXAA). Auto-exposición activada con rango extendido.
- Shaders D3D12 **solo SM5** (SM6 quitado a propósito: con SM6 los materiales/terreno se veían negros y Nanite lo exigía).
- Hardware class `Scalable`.

`[SystemSettings]` (cvars que se aplican al ejecutar): `r.Nanite=0`, pool de streaming 512 MB, sombras 1024 px / 2 cascadas /
`DistanceScale 0.6`, `StaticMeshLODDistanceScale 1.5`, volumetric fog off, SSR/SSS/DoF off, translucency volume 16,
foliage/grass reducidos, `t.MaxFPS=60`.

Copias de seguridad previas al perfil kiosco: `Config/_backup_pre_kiosco/` y `Saved/_backup_pre_kiosco/`
(incluye `lvl1.umap` y `__ExternalActors__`).

Resultado medido: GPU ≈ 21 ms → ≈ 4–5,6 ms; Standalone ≈ 136 FPS @720p en el PC de desarrollo.
**Falta medir en el PC real del kiosco** (ver `06`).

## Reglas para no romper el rendimiento

1. No reactivar Nanite, Lumen, VSM ni Substrate. Si UE los pide, es señal de que algún asset nuevo los exige.
2. Mallas nuevas: desactivar Nanite al importarlas (los 1076 meshes del nivel ya lo tienen desactivado).
3. Materiales nuevos: usar **instancias de `M_Kiosco_Base`** (parámetros `BaseColorFactor`, `MetallicFactor`, `RoughnessFactor`).
   Los materiales importados con parent `M_GLTF` se veían negros tras quitar Substrate.
4. Los cambios hechos por herramientas a veces **no marcan el asset como sucio**: tras reparentar/editar, guardar explícitamente
   (`save_assets`) y verificar en disco.
5. Evitar Tick masivo: las 111 gotas hacen un Tick barato (`Flotar`); si el rendimiento cae, desactivar tick por distancia
   o mover la flotación a un material (World Position Offset).

## Iluminación y cielo

- `DirectionalLight`: distancia de sombra 6000, 2 cascadas, sin volumetric.
- `SkyLight`: captura en tiempo real (cubemap 64), hemisferio inferior no negro.
- Fog volumétrico off. `VolumetricCloud` oculto en juego.
- **Cielo = `SkyDome_Kiosco`** (StaticMeshActor, escala 6000, mesh `SM_SkyDome`, material `M_Kiosco_Sky`):
  esfera sin colisión (copia de la esfera base con `remove_collisions`; con la esfera original el jugador se caía),
  material **unlit** con degradado horizonte/cenit (`HorizonColor`, `ZenithColor`, `CloudColor`), dos capas de nubes con UV
  espejadas, panner lento y desvanecido en el horizonte (ajustar umbral -0.12 y escalas 0.3/0.6 si se ven repeticiones).

## Materiales base

`M_Kiosco_Base` + 17 instancias (`Agua_turquesa`, `Coleccionable_dorado` (sin uso), `Corte_tronco`, `Follaje_0-3`, `Letras_crema`,
`Madera_oscura`, `Pasto_0-3`, `Roca_gris`, `Sendero_ocre`, `Tablas_miel`, `Techo_verde`) y `Gota_agua` (recolectables).

## Qué falta del modo kiosco (Fase 6)

Pantalla completa/ventana sin bordes, ocultar cursor, bloquear Alt+F4/Esc, reinicio por inactividad, arranque automático,
manejo de pérdida de foco, modo "attract" y empaquetado Shipping. Ver `06_ESTADO_Y_PENDIENTES.md`.

## Nivel 2 (lvl2): exposición fija

`PP_Biobio` (PostProcessVolume unbound) usa `AutoExposureMethod = Manual` con `AutoExposureBias = 10`. En manual la exposición suma la cámara física (≈ EV 9,9), por eso bias 0 deja todo negro y 10 deja las emisivas/luces en su valor lineal. Las dos DirectionalLight necesitan `ForwardShadingPriority` distinto (sol 1, relleno 0) o UE avisa.
