<#
  EditorQuibar.ps1 - Abre, cierra (guardando), compila y reinicia Unreal Editor con el servidor MCP.
  Pensado para agentes (Claude Code, Antigravity/agy, etc.): cada acción ESPERA a terminar y devuelve
  un código de salida (0 = bien, distinto de 0 = falló), así el agente no tiene que adivinar.

  Uso (desde la carpeta del proyecto):
    powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Estado
    powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Abrir   [-Nivel /Game/lvl2]
    powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Cerrar
    powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Compilar
    powershell -ExecutionPolicy Bypass -File Tools\EditorQuibar.ps1 -Accion Reiniciar [-Nivel /Game/lvl2]   # Cerrar + Compilar + Abrir

  Abrir tarda 1-4 min y Compilar 1-3 min: el agente debe dejar un tiempo de espera de al menos 6 min.
#>
param(
    [ValidateSet('Estado', 'Abrir', 'Cerrar', 'Compilar', 'Reiniciar')]
    [string]$Accion = 'Estado',
    [string]$Nivel = '/Game/lvl2',
    [int]$EsperaAbrir = 300,
    [switch]$Forzar
)

$ErrorActionPreference = 'Stop'
$Proyecto = (Resolve-Path (Join-Path $PSScriptRoot '..\AI_Unreal_Test.uproject')).Path
$Motor    = 'C:\Program Files\Epic Games\UE_5.8\Engine'
$Editor   = Join-Path $Motor 'Binaries\Win64\UnrealEditor.exe'
$Build    = Join-Path $Motor 'Build\BatchFiles\Build.bat'
$Puerto   = 8000

function Test-Puerto {
    $c = New-Object Net.Sockets.TcpClient
    try { $c.Connect('127.0.0.1', $Puerto); return $true } catch { return $false } finally { $c.Dispose() }
}
function Get-Editor { Get-Process UnrealEditor -ErrorAction SilentlyContinue }

function Show-Estado {
    $p = Get-Editor
    Write-Host ("Editor abierto: {0}{1}" -f [bool]$p, $(if ($p) { " (PID $($p.Id -join ','))" } else { '' }))
    Write-Host ("MCP en 127.0.0.1:{0}: {1}" -f $Puerto, (Test-Puerto))
}

function Invoke-Cerrar {
    $p = Get-Editor
    if (-not $p) { Write-Host 'El editor ya estaba cerrado.'; return $true }
    if (-not ($p | Where-Object { $_.MainWindowHandle -ne 0 })) {
        # Pasa cuando otro agente lo lanzó desde una terminal en segundo plano: corre en un escritorio oculto, sin ventana.
        if ($Forzar) {
            Write-Host 'El editor no tiene ventana; -Forzar: se detiene el proceso (debiste guardar antes con save_assets por MCP).'
            $p | Stop-Process; Start-Sleep 3
            return -not (Get-Editor)
        }
        Write-Host 'ERROR: el editor está abierto pero SIN VENTANA (lanzado en segundo plano por un agente), así que no se puede cerrar normal.'
        Write-Host '  1) Guarda por MCP: AssetTools.save_assets {"asset_paths": []}   2) Repite con -Forzar.'
        return $false
    }
    Write-Host 'Cerrando el editor (si pregunta, se guarda todo)...'
    $p | ForEach-Object { $_.CloseMainWindow() | Out-Null }
    $p | Wait-Process -Timeout 45 -ErrorAction SilentlyContinue
    if (Get-Editor) {
        # Diálogo "Guardar contenido" (editor en español). Enter = "Guardar seleccionados".
        $sh = New-Object -ComObject WScript.Shell
        foreach ($titulo in 'Guardar contenido', 'Save Content') {
            if ($sh.AppActivate($titulo)) {
                Start-Sleep 1
                Add-Type -AssemblyName System.Windows.Forms
                [System.Windows.Forms.SendKeys]::SendWait('{ENTER}')
                Write-Host "Confirmado el diálogo '$titulo' (guardar)."
                break
            }
        }
        Get-Editor | Wait-Process -Timeout 90 -ErrorAction SilentlyContinue
    }
    if (Get-Editor) {
        Write-Host 'ERROR: el editor sigue abierto. Hay un diálogo esperando: míralo en pantalla y respóndelo (no matar el proceso sin guardar).'
        return $false
    }
    Write-Host 'Editor cerrado.'
    return $true
}

function Invoke-Compilar {
    if (Get-Editor) { Write-Host 'ERROR: cierra el editor antes de compilar (Accion Cerrar).'; return $false }
    Write-Host 'Compilando AI_Unreal_TestEditor Win64 Development...'
    $salida = & $Build AI_Unreal_TestEditor Win64 Development "-Project=$Proyecto" -WaitMutex -NoHotReload 2>&1
    $salida | Select-String -Pattern 'error|Result:' | ForEach-Object { Write-Host $_.Line }
    if ($LASTEXITCODE -ne 0 -or -not ($salida -match 'Result: Succeeded')) {
        Write-Host "ERROR: la compilación falló (código $LASTEXITCODE). Corrige el C++ y repite; no abras el editor con el módulo roto."
        return $false
    }
    Write-Host 'Compilación correcta.'
    return $true
}

function Invoke-Abrir {
    if ((Get-Editor) -and (Test-Puerto)) { Write-Host 'El editor ya está abierto y el MCP responde.'; return $true }
    if (-not (Get-Editor)) {
        Write-Host "Abriendo $Proyecto en $Nivel con el servidor MCP..."
        # Se abre con el Programador de tareas (tarea 'QuibarAbrirEditor', solo con sesión iniciada = interactiva).
        # Así el editor sale SIEMPRE en el escritorio visible del usuario, aunque el agente (p. ej. agy) ejecute
        # este script desde una terminal en segundo plano: lo que esa terminal lanza directo queda invisible.
        $tarea = 'QuibarAbrirEditor'
        $accion = New-ScheduledTaskAction -Execute $Editor -Argument "`"$Proyecto`" $Nivel -ExecCmds=`"ModelContextProtocol.StartServer`"" -WorkingDirectory (Split-Path $Proyecto)
        $quien = New-ScheduledTaskPrincipal -UserId "$env:USERDOMAIN\$env:USERNAME" -LogonType Interactive -RunLevel Limited
        $ajustes = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero) -MultipleInstances IgnoreNew
        Register-ScheduledTask -TaskName $tarea -Action $accion -Principal $quien -Settings $ajustes -Description 'Abre Unreal Editor (Quibar) con el servidor MCP en el escritorio visible. La lanza Tools/EditorQuibar.ps1.' -Force | Out-Null
        Start-ScheduledTask -TaskName $tarea
    } else {
        Write-Host 'El editor está abierto pero el MCP no responde: ejecuta en su consola (Cmd) ModelContextProtocol.StartServer. Esperando...'
    }
    $limite = (Get-Date).AddSeconds($EsperaAbrir)
    while ((Get-Date) -lt $limite) {
        if (Test-Puerto) { Write-Host "Listo: MCP respondiendo en http://127.0.0.1:$Puerto/mcp. Reconecta el servidor 'unreal' en tu agente."; return $true }
        if (-not (Get-Editor)) { Start-Sleep 5; if (-not (Get-Editor)) { Write-Host 'ERROR: el editor se cerró al arrancar (revisa Saved\Logs\AI_Unreal_Test.log).'; return $false } }
        Start-Sleep 4
    }
    Write-Host "ERROR: pasaron $EsperaAbrir s y el puerto $Puerto no abrió. Puede haber un diálogo en pantalla (p. ej. 'recompilar módulos')."
    return $false
}

$ok = switch ($Accion) {
    'Estado'    { Show-Estado; $true }
    'Abrir'     { Invoke-Abrir }
    'Cerrar'    { Invoke-Cerrar }
    'Compilar'  { Invoke-Compilar }
    'Reiniciar' { (Invoke-Cerrar) -and (Invoke-Compilar) -and (Invoke-Abrir) }
}
if ($ok) { exit 0 } else { exit 1 }
