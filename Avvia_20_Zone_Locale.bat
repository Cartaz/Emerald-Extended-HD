@echo off
setlocal
cd /d "%~dp0"
set "PY=%~dp0.venv\Scripts\python.exe"
if not exist "%PY%" (echo ERRORE: Python locale mancante.& pause & exit /b 1)
if "%~1"=="" (
 echo VERIFICA PRELIMINARE DELLE 20 ZONE, NESSUN MOVIMENTO.
 "%PY%" research\local_hoenn_20_runner.py --mode dry-run --parallel 4
) else (
 "%PY%" research\local_hoenn_20_runner.py %*
)
set "RESULT=%ERRORLEVEL%"
echo.
echo Risultato locale: exit %RESULT%
echo Report in local-output\local-fieldwork\RUN_ID\summary.json
echo Nessuna ROM, chiave, salvataggio o screenshot e' stata caricata online.
if "%~1"=="" pause
exit /b %RESULT%
