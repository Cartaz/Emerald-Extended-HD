@echo off
setlocal
cd /d "%~dp0"
set "MGBA=%~dp0mGBA_stock\mGBA-0.10.5-win64\mGBA.exe"
set "ROM=%~dp0Pokemon - Versione Smeraldo.gba"
if not exist "%MGBA%" (echo ERRORE: mGBA non trovato.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: dump originale non trovato.& pause & exit /b 1)
start "" "%MGBA%" "%ROM%"
