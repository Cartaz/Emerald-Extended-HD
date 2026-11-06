@echo off
setlocal
cd /d "%~dp0HD_prototipo"
set "ROM=%~dp0Pokemon - Versione Smeraldo.gba"
if not exist "SmeraldoHD_World.exe" (echo ERRORE: prototipo non presente.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: dump originale non presente.& pause & exit /b 1)
echo PROTOTIPO SPERIMENTALE: non usare salvataggi importanti.
echo Le aree fuori dalla schermata originale non sono ancora completamente verificate.
"SmeraldoHD_World.exe" --rom "%ROM%"
if errorlevel 1 pause
