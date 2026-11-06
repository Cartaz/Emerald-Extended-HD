@echo off
setlocal
cd /d "%~dp0HD_compilato_locale"
set "ROM=%~dp0Pokemon - Versione Smeraldo.gba"
if not exist "SmeraldoHD_World.exe" (echo ERRORE: compila prima con Compila_Smeraldo_HD.bat.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: dump originale non trovato.& pause & exit /b 1)
echo Build di ricerca compilata sul PC, NON ancora verificata per i salvataggi.
"SmeraldoHD_World.exe" --rom "%ROM%"
if errorlevel 1 pause
