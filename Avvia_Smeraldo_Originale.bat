@echo off
setlocal
set "ROOT=%~dp0"
set "MGBA=%ROOT%mGBA_stock\mGBA-0.10.5-win64\mGBA.exe"
set "SOURCE_ROM=%ROOT%Pokemon - Versione Smeraldo.gba"
set "SESSION_DIR=%ROOT%Salvataggi_privati\sessioni\originale"
set "SESSION_ROM=%SESSION_DIR%\Pokemon - Versione Smeraldo.gba"
if not exist "%MGBA%" (echo ERRORE: mGBA stock 0.10.5 non trovato.& pause & exit /b 1)
if not exist "%SOURCE_ROM%" (echo ERRORE: dump privato BPEI assente.& pause & exit /b 1)
if not exist "%SESSION_DIR%" mkdir "%SESSION_DIR%"
if not exist "%SESSION_ROM%" (
  copy /B "%SOURCE_ROM%" "%SESSION_ROM%" >nul
  if errorlevel 1 (echo ERRORE: copia privata ROM fallita.& pause & exit /b 1)
)
echo Emulatore originale mGBA 0.10.5.
echo La partita e i salvataggi di questa sessione restano nella cartella privata:
echo "%SESSION_DIR%"
echo Il dump originale nella radice del progetto non viene modificato.
start "" "%MGBA%" "%SESSION_ROM%"
