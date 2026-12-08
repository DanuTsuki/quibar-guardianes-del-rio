# AGENTS.md — guía para agentes (Antigravity/agy, Claude Code y otros)

Las reglas del proyecto están en [CLAUDE.md](CLAUDE.md): léelo primero (aplica a cualquier agente, no solo a Claude).
Este archivo explica **cómo controlar Unreal Editor tú mismo**: abrirlo con el servidor MCP, cerrarlo guardando y compilar C++.

## Idea clave

Unreal no se maneja "por dentro": se maneja con **dos cosas distintas**:

1. **La terminal (PowerShell)** abre, cierra y compila el editor. Esto no usa MCP.
2. **El servidor MCP del editor** (`http://127.0.0.1:8000/mcp`, nombre `unreal`) solo existe **mientras el editor está abierto**
   y se arrancó con `ModelContextProtocol.StartServer`. Sirve para guardar, mover actores, PIE, etc.

Por eso, si el editor está cerrado, las herramientas MCP de `unreal` fallan: **no digas que lo abriste si no ejecutaste el comando**.
Ábrelo con la terminal, espera a que el puerto 8000 responda y recién ahí usa MCP.

## Un solo script para todo: `Tools/EditorQuibar.ps1`

Ejecútalo con tu herramienta de terminal, desde la carpeta del proyecto, con **tiempo de espera de 6 min o más**
(abrir tarda 1–4 min, compilar 1–3 min). Termina con código 0 si salió bien y 1 si falló, e imprime qué pasó.

| Quiero… | Comando |
|---|---|
| Saber si el editor y el MCP están arriba | `powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Estado` |
| Abrir el editor con el MCP (nivel 2 por defecto) | `powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Abrir -Nivel /Game/lvl2` |
| Cerrar guardando | `powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Cerrar` |
| Compilar C++ (editor cerrado) | `powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Compilar` |
| Tras cambiar C++: cerrar + compilar + abrir | `powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Reiniciar` |

Qué hace por dentro (por si quieres hacerlo a mano):

- **Abrir:** registra y arranca la tarea programada `QuibarAbrirEditor`, que ejecuta `C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe` con los argumentos
  `"<ruta>\AI_Unreal_Test.uproject" /Game/lvl2 -ExecCmds="ModelContextProtocol.StartServer"`
  y luego comprueba cada 4 s si `127.0.0.1:8000` acepta conexiones (máx. 5 min). `-ExecCmds` arranca el MCP solo; sin eso hay que
  escribir `ModelContextProtocol.StartServer` en la consola (Cmd) del editor.
- **Cerrar:** `CloseMainWindow()` del proceso `UnrealEditor`; si aparece el diálogo **"Guardar contenido"**, lo activa y pulsa Enter (= guardar).
  Nunca matar el proceso con trabajo sin guardar.
- **Compilar:** `Engine\Build\BatchFiles\Build.bat AI_Unreal_TestEditor Win64 Development -Project=<uproject> -WaitMutex -NoHotReload`.
  Debe terminar en `Result: Succeeded`. Con el editor abierto **no se compila** (Live Coding no sirve aquí).

Ruta real del proyecto: `C:\Users\ivanl\Desktop\Quibar_GitHub\AI_Unreal_Test.uproject`
(documentos antiguos dicen `ProyectoAngostura`: **esa carpeta ya no se usa**).

## ⚠ El editor abierto "en segundo plano" queda invisible

Si lanzas `UnrealEditor.exe` desde una terminal **en segundo plano / persistente** (como hace agy por defecto), el editor arranca
en un escritorio oculto: el proceso corre y el MCP responde, pero **el usuario no ve ninguna ventana** y no se puede cerrar normal.
Pasó el 07-12-2026 (el usuario creyó que nunca se abrió). Por eso:

- **Solución (07-12-2026):** `-Accion Abrir` ya no lanza el editor directo: registra y arranca la tarea del Programador de tareas
  `QuibarAbrirEditor` (sesión interactiva). El editor siempre sale visible, sin importar desde qué terminal se llame
  (verificado: proceso padre `svchost`, ventana `AI_Unreal_Test - Unreal Editor`). **No lances `UnrealEditor.exe` tú mismo**, ni con
  `Start-Process`, `explorer.exe` ni accesos directos: desde la terminal de agy quedan invisibles.
- Ejecuta el script **en primer plano** (que tu herramienta espere a que termine), no como tarea de fondo.
- Comprueba con `-Accion Estado` y pídele al usuario que confirme que ve la ventana.
- Si quedó un editor sin ventana: guarda por MCP (`save_assets`) y luego `-Accion Cerrar -Forzar`, y vuelve a `Abrir`.

## Después de abrir: reconectar el MCP

Cada vez que el editor se cierra, la conexión MCP se pierde. Después de `Abrir`/`Reiniciar`:

1. Reconecta/recarga el servidor `unreal` en tu agente (en agy: gestor de servidores MCP → refrescar `unreal`; o empieza un mensaje nuevo).
2. Prueba con una llamada barata, p. ej. `editor_toolset.toolsets.asset.AssetTools.is_dirty` o `get_current_level`.

Config de agy (`%USERPROFILE%\.gemini\config\mcp_config.json`), ya configurada:

```json
"unreal": { "url": "http://127.0.0.1:8000/mcp" }
```

**Problema conocido en agy:** el log muestra `MCP server connection closed unexpectedly for unreal: sending "notifications/roots/list_changed": Bad Request`.
Agy le avisa al editor que cambió la carpeta de trabajo y el servidor de Unreal no entiende ese aviso, así que agy corta la conexión.
Si pasa: no cambies de carpeta/espacio de trabajo durante la sesión y reconecta `unreal`. No es que el editor esté cerrado:
compruébalo con `-Accion Estado`.

## Guardar desde MCP

- Guardar todo: `editor_toolset.toolsets.asset.AssetTools.save_assets` con `{"asset_paths": []}`. Hazlo **antes** de cerrar.
- Más trampas del MCP (editor en español, transformaciones, PIE): [docs/05_HERRAMIENTAS_MCP.md](docs/05_HERRAMIENTAS_MCP.md).

## Reglas

- Verifica antes de afirmar: tras abrir, mira la salida del script (`Listo: MCP respondiendo…`) o `-Accion Estado`. Nada de "ya está abierto" sin comprobarlo.
- Si `Cerrar` dice que sigue abierto, hay un diálogo en pantalla: pídele al usuario que lo mire, no mates el proceso.
- El usuario también edita el nivel a mano: no muevas lo que no te pidieron.
