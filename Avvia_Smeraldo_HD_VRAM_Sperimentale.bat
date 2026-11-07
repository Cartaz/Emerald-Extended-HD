@echo off
setlocal
set "SM_LIVE_BG=1"
echo [SPERIMENTALE] Rendering terreno con tile e palette VRAM originali.
echo Sulle aree non ancora validate il risultato non garantisce fedelta completa.
call "%~dp0Avvia_Smeraldo_HD_Locale.bat" %*
exit /b %ERRORLEVEL%
