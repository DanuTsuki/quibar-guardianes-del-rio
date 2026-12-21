@echo off
rem QUIBAR - arranque del kiosco.
rem Abre el juego y, si se cierra por cualquier motivo, lo vuelve a abrir a los pocos segundos.
rem Para cerrar el juego a proposito (personal del centro): primero cierre ESTA ventana y despues el juego.
cd /d "%~dp0..\.."
:inicio
start /wait "" "AI_Unreal_Test.exe" -fullscreen
ping -n 4 127.0.0.1 >nul
goto inicio
