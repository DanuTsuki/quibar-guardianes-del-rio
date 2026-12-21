@echo off
rem QUIBAR - respaldo de los puntajes y de los contenidos editables.
rem Uso:  Respaldar_Quibar.bat E:\Respaldos      (E: = pendrive o disco de respaldo)
rem Sin argumento, deja la copia en la carpeta "Respaldos" junto al juego.
setlocal
set "RAIZ=%~dp0.."
set "DESTINO=%~1"
if "%DESTINO%"=="" set "DESTINO=%RAIZ%\..\Respaldos"
for /f %%f in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd_HHmm"') do set "FECHA=%%f"
set "SALIDA=%DESTINO%\Quibar_%FECHA%"
mkdir "%SALIDA%" 2>nul
if exist "%LOCALAPPDATA%\AI_Unreal_Test\Saved\SaveGames" xcopy "%LOCALAPPDATA%\AI_Unreal_Test\Saved\SaveGames" "%SALIDA%\SaveGames\" /E /I /Y /Q >nul
if exist "%RAIZ%\Saved\SaveGames" xcopy "%RAIZ%\Saved\SaveGames" "%SALIDA%\SaveGames\" /E /I /Y /Q >nul
if exist "%RAIZ%\Contenidos" xcopy "%RAIZ%\Contenidos" "%SALIDA%\Contenidos\" /E /I /Y /Q >nul
echo Respaldo listo en: %SALIDA%
