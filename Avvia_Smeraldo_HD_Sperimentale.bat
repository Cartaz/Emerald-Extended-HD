@echo off
setlocal
set "ROOT=%~dp0"
set "ROM=%ROOT%Pokemon - Versione Smeraldo.gba"
set "EXE=%ROOT%local-build\bin\SmeraldoHD_World.exe"
if not exist "%EXE%" set "EXE=%ROOT%HD_prototipo\SmeraldoHD_World.exe"
if not exist "%EXE%" (echo ERRORE: build HD assente. Esegui Compila_Smeraldo_HD_Locale.bat.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: dump originale assente.& pause & exit /b 1)
echo Prototipo HD senza audio e senza persistenza affidabile dei salvataggi.
echo Le aree non verificate della visuale HD devono rimanere nere.
cd /d "%ROOT%"
"%EXE%" --rom "%ROM%"
if errorlevel 1 pause
