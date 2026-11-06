@echo off
setlocal
cd /d "%~dp0"
set "PY=%~dp0.venv\Scripts\python.exe"
set "SRC=%~dp0Salvataggi_privati\originali"
set "OUT=%~dp0Salvataggi_privati\recuperati"
if not exist "%PY%" (echo ERRORE: Python virtuale non trovato.& pause & exit /b 1)
if not exist "%SRC%" mkdir "%SRC%"
if not exist "%OUT%" mkdir "%OUT%"
set "FOUND=0"
if exist "%SRC%\Pokemon - Versione Smeraldo (Italy).st2.gz" (
 set "FOUND=1"
 if not exist "%OUT%\smeraldo_st2_flash128_recovered.sav" (
  "%PY%" research\save_recovery.py --state-gz "%SRC%\Pokemon - Versione Smeraldo (Italy).st2.gz" --out-dir "%OUT%"
  if errorlevel 1 (echo Recupero snapshot non riuscito.& pause & exit /b 1)
 ) else (echo Save avanzato da snapshot gia' presente, NON sovrascritto.)
)
if exist "%SRC%\Angelo - Pokemon Smeraldo.zip" (
 set "FOUND=1"
 if not exist "%OUT%\angelo_flash128_experimental.sav" (
  "%PY%" research\save_recovery.py --sav-zip "%SRC%\Angelo - Pokemon Smeraldo.zip" --out-dir "%OUT%"
  if errorlevel 1 (echo Recupero ZIP non riuscito.& pause & exit /b 1)
 ) else (echo Save da ZIP gia' presente, NON sovrascritto.)
)
if "%FOUND%"=="0" echo Mancano le due fonti originali in "%SRC%". Il save cifrato importato da GitHub non puo' essere aperto senza la chiave privata.
if exist "%OUT%\smeraldo_st2_flash128_recovered.sav" "%PY%" research\save_preflight.py "%OUT%\smeraldo_st2_flash128_recovered.sav"
if exist "%OUT%\angelo_flash128_experimental.sav" "%PY%" research\save_preflight.py "%OUT%\angelo_flash128_experimental.sav"
echo I salvataggi personali non vengono caricati su GitHub.
pause
