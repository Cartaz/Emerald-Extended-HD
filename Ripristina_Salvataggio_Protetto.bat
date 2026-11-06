@echo off
setlocal
cd /d "%~dp0"
set "OUTPUT=%~dp0Salvataggi_privati\recuperati\smeraldo_st2_flash128_recovered.sav"
if not exist "%~dp0Salvataggi_privati\recuperati" mkdir "%~dp0Salvataggi_privati\recuperati"
set "PY=%~dp0.venv\Scripts\python.exe"
if not exist "%PY%" (echo ERRORE: ambiente Python non disponibile.& exit /b 1)
if exist "%OUTPUT%" (echo ERRORE: salvataggio gia' presente; non sovrascrivo.& exit /b 2)
if not defined EMERALD_ROM_AES256_KEY_B64 (
  echo Salvataggio sigillato disponibile, ma manca la chiave nella variabile d'ambiente.
  echo Configurare privatamente EMERALD_ROM_AES256_KEY_B64 sulla macchina.
  echo Non pubblicare la chiave in chat, log, repository o script.
  exit /b 3
)
"%PY%" research\private_fieldwork_transport.py unseal --output "%OUTPUT%"
if errorlevel 1 (
  echo ERRORE: autenticazione o decifratura del salvataggio non riuscita.
  exit /b 4
)
echo Salvataggio di ricerca ripristinato; usa l'emulatore originale per aprirlo.
