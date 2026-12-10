# 05 · Cómo trabajar con el editor mediante MCP (guía para Claude / automatización)

El editor de UE 5.8 expone un servidor MCP en `http://127.0.0.1:8000/mcp` (configurado en `.mcp.json`).
Si el editor se reinicia o se cierra, la conexión cae (`ECONNREFUSED`) y la sesión expira.

## Conectar / reconectar

1. Abrir el proyecto en Unreal Editor (`AI_Unreal_Test.uproject`).
2. Ejecutar en la consola del editor (Cmd): `ModelContextProtocol.StartServer`.
3. En Claude Code, reintentar la herramienta `mcp__unreal__*`.

## Estructura de las herramientas

`mcp__unreal__call_tool` con `toolset_name`, `tool_name`, `arguments`. Toolsets más usados:

| Toolset | Para qué |
|---|---|
| `editor_toolset.toolsets.blueprint.BlueprintTools` | Crear funciones/variables, nodos, conexiones, compilar. |
| `editor_toolset.toolsets.object.ObjectTools` | `get/set/reset_properties` de cualquier objeto (CDO, instancias, componentes). |
| `editor_toolset.toolsets.actor.ActorTools` | Transformaciones, componentes, etiquetas de actores. |
| `editor_toolset.toolsets.scene.SceneTools` | `find_actors`, `add_to_scene_from_asset`, `remove_from_scene`, carpetas, trazas. |
| `editor_toolset.toolsets.asset.AssetTools` | `save_assets`, `move` (renombrar), `find_assets`, `duplicate`. |
| `editor_toolset.toolsets.material_instance.MaterialInstanceTools` | `create`, `set_vector_parameter`… |
| `editor_toolset.toolsets.texture.TextureTools` | `import_file` (PNG → Texture2D). |
| `UMGToolSet.UMGToolSet` | Crear Widget Blueprints y su árbol (`AddWidget`, `ToggleWidgetAsVariable`). |
| `EditorToolset.EditorAppToolset` | `StartPIE`/`StopPIE`, `CaptureEditorImage`, cámara del viewport. |
| `EditorToolset.LogsToolset` | `GetLogEntries` (filtrar por categoría y regex). |
| `editor_toolset.toolsets.programmatic.ProgrammaticToolset` | `execute_tool_script`: script Python de orquestación (ver abajo). |

### `execute_tool_script`

Sandbox Python (`json`, `math`, `re`; hay que `import json`). `execute_tool('<toolset>.<tool>', json_str)` devuelve el
`dict` ya parseado; `run()` debe devolver un **dict**. Ideal para bucles (p. ej. recolocar 111 actores).
Los errores de herramientas internas se imprimen aunque se capturen con `try/except`.

## Peculiaridades (el editor está en **español**)

- Los IDs de nodos están localizados: `Utilidades|Operadores|Añadir`, `Variables|Predeterminado|ObtenerX`/`EstablecerX`,
  `Funcióndellamada|MiFuncion`, `Utilidades|Casting|CastToBP_X`, `Matemáticas|Interpolación|FInterptoConstant`.
  Descubrirlos con `find_node_types(graph, type_id_filter, context_pins=[])`.
- `write_graph_dsl` (`code=`) sirve bien para **datos/expresiones y funciones lineales**, pero:
  - los operadores `+ - * /` del DSL no existen en español: usar `(Utilidades|Operadores|Añadir a b)`, `Restar`, `Multiplicar`, `Dividir`;
  - un literal en el pin A de un operador wildcard falla: poner el literal en B;
  - argumentos posicionales en nodos con exec pueden engancharse al pin de ejecución: usar **argumentos por nombre** (`:Pin valor`);
  - `bind` de un `Cast` mete flujo de ejecución; para cadenas complejas crear nodos con `create_node` y conectarlos con `connect_pins` por nombre de pin;
  - la cadena de ejecución a menudo **no se conecta sola**: verificar con `get_node_infos` y conectar `then → execute` a mano.
- `read_graph_dsl` suele devolver vacío; para inspeccionar usar `find_nodes(graph, title="")` + `get_node_infos`.
- `connect_pins` usa `output_pin`/`input_pin`; `break_pins` igual. `set_pin_value(pin, value)` para literales.
- Al añadir un parámetro a una función, los nodos que la llaman en otros grafos hay que **recrearlos**.
- Al compilar, si el log muestra "No se encontró un pin…", recrear el nodo de llamada.
- `get_node_type_pins` crea nodos temporales; no persisten.

## Propiedades y guardado

- Propiedades de **instancias de componentes en el nivel** a veces se aplican parcialmente (vectores). Para componentes del
  Blueprint usar la plantilla: `/Game/.../BP_X.BP_X_C:Componente_GEN_VARIABLE`.
- Arrays de propiedades: poner `[]` primero y luego la lista completa (los cambios de tamaño + contenido a la vez son ambiguos).
- `set_actor_transform` con xform parcial **resetea la ubicación**; pasar siempre `location`, `rotation` y `scale`.
- `reset_properties` en una instancia puede dejar `None`/valor nativo en vez del valor del Blueprint; mejor re-crear la instancia.
- `save_assets` solo guarda assets sucios. Con `asset_paths=[]` guarda todo. Verificar fechas de archivo en disco.
- PIE: actores en `/Game/UEDPIE_0_lvl1.lvl1:PersistentLevel.<NombreActor>`; la instancia de `BP_QuibarRunner` es `…BP_QuibarRunner_C_0`.
  Con `get_properties` se leen variables (`Distancia`, `OffsetLateral`) y se verifica el comportamiento sin teclado.
- No se pueden simular teclas: para probar un carril, poner temporalmente `Carril` en el CDO (`Default__BP_QuibarRunner_C`) y devolverlo a 0.

## Capturas

`CaptureEditorImage` devuelve PNG en base64 (muy grande para imprimir). Decodificarlo con un script local
(PowerShell `[Convert]::FromBase64String`) y abrir el PNG. El viewport del editor a veces deja de redibujarse fuera de PIE.

## Archivos grandes

Salidas de `describe_toolset` o de `SplineCurves` superan el límite: se guardan en un archivo; buscar con `Grep`/`Select-String`,
no leerlo entero.

## Trampas añadidas (25-10-2026)

- `ObjectTools.set_properties` recibe `values` como **string JSON** (no objeto). Para colisión de componentes: `{"BodyInstance":{"collisionEnabled":"NoCollision","collisionProfileName":"NoCollision"}}` (ambos campos).
- Componentes añadidos con `add_component` se llaman `<Nombre>_GEN_VARIABLE`. Su getter de variable existe aunque `find_node_types` no lo liste: `create_node('Variables|Predeterminado|ObtenerNombre')`. Los widgets UMG usan `Variables|<WBP>|ObtenerTxt_X` y solo existen tras compilar.
- Los eventos (`K2Node_Event`) tienen `OutputDelegate` en el pin 0: la ejecución es el índice 1. En `Cast`, `As…` es el índice 2.
- `Utilidades|Operadores|Añadir` (wildcard) toma el tipo del primer pin conectado; los literales vectoriales se escriben `0,0,190`.
- No aparecen por MCP `SpawnActorFromClass` ni `Delay`: usar `SetTimerbyFunctionName` y actores reutilizados.
- `SlateInspectorToolset`: el menú UMG solo aparece tras `Observe(ref)` del splitter del viewport; luego `Snapshot` da el ref de JUGAR. Para probar la meta basta teletransportar al corredor con `ActorTools.set_actor_transform` (el overlap dispara aunque el Tick esté apagado).
- Widgets UMG: no se puede crear el evento `OnClicked` con `add_component_bound_event`; usar `AssignOnClicked` (`Botón|Evento|AssignOnClicked`) en `Construct`: crea solo el `CustomEvent`. `InterfazDeUsuario|Crearwidget` (minúscula `w`) sí es creable; el literal de la clase va en el pin `Class`. Self: `Variables|Obtenerunareferenciaasímismo`. `SetHiddenInGame` de componente: `Desarrollo|SetHiddeninGame`.
- `SlateInspectorToolset.Click/PressKey` no activan botones UMG del viewport de juego (JUGAR, `Btn_Ahora`): esas pruebas hay que hacerlas a mano.

## Compilar C++ con el editor abierto (procedimiento de Claude, 01-11-2026)

**Atajo (07-12-2026):** `Tools/EditorQuibar.ps1 -Accion Reiniciar` hace los pasos 1–3 y espera al MCP; ver [AGENTS.md](../AGENTS.md) (sirve también para agy/Antigravity).

**Claude debe hacer la compilación él mismo** (cerrar → compilar → abrir → servidor MCP); el usuario no tiene que hacer nada. Cada vez que se cambie C++ (`Source/AI_Unreal_Test/`):

1. **Cerrar el editor guardando.** Los assets sucios (casi siempre `lvl2`) abren el diálogo "Guardar contenido"; se confirma con Enter:
   ```powershell
   $p = Get-Process UnrealEditor -ErrorAction SilentlyContinue
   if ($p) { $p.CloseMainWindow() | Out-Null; $p | Wait-Process -Timeout 45 -ErrorAction SilentlyContinue }
   if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
     (New-Object -ComObject WScript.Shell).AppActivate('Guardar contenido') | Out-Null; Start-Sleep 1
     Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.SendKeys]::SendWait('{ENTER}')
     Get-Process UnrealEditor -ErrorAction SilentlyContinue | Wait-Process -Timeout 60 -ErrorAction SilentlyContinue }
   ```
   Antes de cerrar conviene `AssetTools.save_assets` con `asset_paths=[]`. Si "sigue abierto", capturar la pantalla (`System.Drawing` + `CopyFromScreen`) para ver qué diálogo bloquea.
2. **Compilar** (1–2 min; `Result: Succeeded` al final; filtrar la salida con `Select-String "error|Result"`):
   ```powershell
   & "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" AI_Unreal_TestEditor Win64 Development `
     -Project="C:\Users\ivanl\Desktop\Quibar_GitHub\AI_Unreal_Test.uproject" -WaitMutex -NoHotReload
   ```
   Si da error de include/clase sin definir, corregir y repetir; no abrir el editor con el módulo roto.
3. **Abrir el editor y arrancar el servidor MCP en el mismo paso** (sin tocar la consola a mano; el MCP no arranca solo):
   ```powershell
   Start-Process "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" `
     -ArgumentList '"C:\Users\ivanl\Desktop\Quibar_GitHub\AI_Unreal_Test.uproject"','/Game/lvl2','-ExecCmds="ModelContextProtocol.StartServer"'
   Start-Sleep 100; Test-NetConnection 127.0.0.1 -Port 8000 -WarningAction SilentlyContinue | Select-Object TcpTestSucceeded
   ```
   Cuando `TcpTestSucceeded` es True las herramientas `mcp__unreal__*` vuelven a responder (`get_current_level` para comprobar). El editor puede abrir otro nivel: cargar `/Game/lvl2` con `SceneTools.load_level` (comprobar antes con `AssetTools.is_dirty` que el abierto no tenga cambios sin guardar).
4. Tras recompilar, las propiedades nuevas de las clases C++ ya existen: asignarlas con `ObjectTools.set_properties` (valores como string JSON; referencias a actores como `refPath`) y volver a guardar.

## Escribir en la consola (Cmd) del editor por MCP (10-12-2026)

No hay herramienta para ejecutar comandos de consola: se escriben en el cuadro "Cmd" de la barra inferior con
`SlateInspectorToolset.Type(ref, texto, submit=True)`. El `ref` del cuadro se busca en cada sesión del editor (`Snapshot`, `textbox` junto a `"Cmd"`).
- **Nunca enviar `Ctrl+A`, `Retroceso` ni `Supr` con `PressKey` para "limpiar" el cuadro.** Si el foco no está en el cuadro (por ejemplo, justo
  después de abrir el editor o de un PIE), van al visor: `Ctrl+A` selecciona todos los actores y `Retroceso` los **borra** (pasó el 10-12-2026 en
  `lvl_selector`: 49 actores; se recuperaron con `TRANSACTION UNDO` porque aún no se había guardado). Si el texto se pega con el anterior, repetir.
- Para deshacer por consola: `TRANSACTION UNDO` (comprobar en el log `LogEditorTransaction: Undo …`).
- Las teclas simuladas por Slate no llegan al `PlayerController` (`WasInputKeyJustPressed`), pero sí a los widgets UMG con foco (pantalla del nombre).

## Importar FBX al proyecto por MCP (procedimiento de Claude)

No hay herramienta de importar FBX en `AssetTools`; se usa **`editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file`** (es lo que se usó para los mapas y los packs):

```python
res = execute_tool('editor_toolset.toolsets.static_mesh.StaticMeshTools.import_file', json.dumps({
  'folder_path': '/Game/Nivel2_Biobio', 'asset_name': 'SM_Nombre',
  'source_file': 'C:/Users/ivanl/Desktop/Quibar_GitHub/carpeta/archivo.fbx',   # ruta absoluta con /
  'import_materials': False, 'import_textures': False, 'combine_meshes': True}))['returnValue']
```

Después, **siempre**:
1. **Material:** con `import_materials=False` la malla no trae material; asignar el existente con `StaticMeshTools.get_material_slots` + `set_material` (los mapas del nivel 2 usan `/Game/Nivel2_Biobio/Angostura_3Zonas_Atlas_Mat`; si el FBX trae textura nueva, importarla una vez con `import_materials=True` en un asset aparte).
2. **Nanite apagado:** `set_nanite_enabled(mesh, False)` (regla del proyecto).
3. **Colisión:** el import genera **un único casco convexo** que rellena todo el volumen (el nadador nace "dentro" y sale disparado). Poner `ObjectTools.set_properties` sobre `<ruta_del_asset>:BodySetup_0` con `{"CollisionTraceFlag":"CTF_UseComplexAsSimple"}`.
4. **Colocar:** `SceneTools.add_to_scene_from_asset(asset_path, name, xform completo)` (nunca transform parcial) y `set_actor_folder`. Comprobar con `ActorTools.get_actor_bounds`.
5. **Guardar** (`save_assets`) y capturar el viewport.

**Texturas (regla 02-11-2026):** no dejar PNG ni carpetas `*.fbm` junto a los FBX ni repartidas por la raíz. Las texturas del nivel 2 viven en **un solo lugar**: el asset `/Game/Nivel2_Biobio/angostura_3zonas_atlas_1024` (usado por `Angostura_3Zonas_Atlas_Mat`) y su fuente PNG en `SourceArt/Nivel2_Biobio_Texturas/`. Los FBX de `zona 2/` traen el atlas embebido (es idéntico al ya importado: mismo MD5), por eso se importan con `import_materials=False` y se les asigna el material existente; no se crea ninguna textura nueva. Si un FBX futuro trae un atlas distinto, extraerlo (bloque `Content:` base64 del ASCII) a `SourceArt/Nivel2_Biobio_Texturas/`, importarlo a `/Game/Nivel2_Biobio` y no dejar ninguna otra copia. Las `.fbm` antiguas de la raíz (`mapa_3_zonas_sin_plataformas_base.fbm`, etc.) son restos de importaciones previas y pueden borrarse a mano.

Reemplazar un asset: borrar primero el actor (`remove_from_scene`) y luego el asset (`AssetTools.delete`), y reimportar con el mismo nombre.

**Ejes y escala del FBX** (ASCII 7.4 generado por IA): el eje vertical del archivo es Y (UE Z), la profundidad es Z (UE Y), unidades en cm, escala 1. El pivote es el origen del archivo: los FBX de `Nivel 2 mapa/` y `zona 2/` vienen **centrados cada uno en su origen**, así que se ubican unidos cara con cara (la sección 1 empieza en x = −15100 − xmin_local, cada siguiente empieza donde acaba la anterior, y = 0, z = −2000 porque la altura local = z mundo + 2000). Ubicaciones vigentes de `zona 2/`: sección 1 (−9750, 0, −2000), sección 2 (−754, 0, −2000), sección 3 (8992, 0, −1968,3; el z lo había ajustado el usuario a mano y se conservó). Para ver los vértices sin abrir el editor: leer `Vertices: *N { a: … }` del ASCII con Python (`python -I`, solo lectura). Para saber si dos secciones encajan, comparar los vértices de sus caras de corte (deben coincidir exactamente).

## Otras trampas aprendidas (01-11-2026)

- `SceneTools.trace_world` también choca con **zonas de overlap** (`OverlapOnlyPawn`) y con muros invisibles: no sirve para medir suelos después de colocar zonas; medir el suelo antes o con `get_actor_bounds`.
- `CaptureViewport` exige `captureTransform` y `annotations` (todos los campos, con 0) y devuelve un base64 enorme que se guarda en un archivo: extraer con Python (`re.search(r'[A-Za-z0-9+/=]{5000,}', texto)` → `base64.b64decode` → PNG) y abrirlo con `Read`. Desde el lado de la cámara de juego se mira con `yaw = −90` y `y > 0` (el corte de la sala solo se ve desde +Y).
- PIE: el nadador es `…UEDPIE_0_lvl2.lvl2:PersistentLevel.QuibarNadador_0`; su movimiento es `.CharMoveComp` y el brazo de cámara `.Brazo`. Para probar zonas/portales basta mover al nadador con `ActorTools.set_actor_transform` (el overlap dispara) y leer el resultado en una segunda llamada (hace falta un cuadro entre ambas).
- El usuario puede mover cosas a mano en el editor mientras se trabaja: antes de reescribir una posición, leer el transform actual y cambiar solo el eje necesario.
- Si `mcp__unreal__*` da timeout, el editor está bloqueado por un diálogo (ver el paso 1 de compilar).
- (01-11-2026) Si una clase C++ carga un asset por `ConstructorHelpers::FObjectFinder` y ese asset se **borra/renombra con el editor abierto** (p. ej. reimportar `SKM_QuibarPecera`), el CDO queda con la referencia en `None` hasta reiniciar el editor: la pecera no aparecía en la sala. Tras reemplazar un asset así, reiniciar el editor (y comprobar con `get_properties` sobre `Default__<Clase>`). Al reiniciar, cerrar del todo el editor anterior: si sigue vivo, el nuevo no consigue el puerto 8000.



**Reemplazar una textura (02-12-2026):** `TextureTools.import_file` no sobrescribe ("already exists"). Borrar con `AssetTools.delete` en una llamada aparte, comprobar que el `.uasset` ya no está en disco (a veces queda; respaldarlo y quitarlo), importar en otra llamada y volver a poner grupo/compresión/mips y guardar.
