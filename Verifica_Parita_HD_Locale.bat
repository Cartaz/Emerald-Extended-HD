@echo off
setlocal
cd /d "%~dp0"
set "PY=%~dp0.venv\Scripts\python.exe"
if not exist "%PY%" (echo ERRORE: Python virtuale non disponibile.& exit /b 1)
if not exist "local-build\bin\SmeraldoHD_World_HD.exe" (echo ERRORE: compila prima con Compila_Smeraldo_HD_Locale.bat.& exit /b 1)
if not exist "_migration" mkdir "_migration"
echo === FRAME 420: intro originale a tutto schermo, 2x intero nel quadro 480x320 ===
"%PY%" research\local_sdl_parity.py --frame 420 --expect-fullscreen-original
if errorlevel 1 goto :error
echo === FRAME 7000: Albanova 0:9, estensione attiva ===
"%PY%" research\intro_input.py --output "_migration\intro_italian_replay.txt"
if errorlevel 1 goto :error
"%PY%" research\local_sdl_parity.py --frame 7000 --script "_migration\intro_italian_replay.txt" --expect-extended
if errorlevel 1 goto :error
echo === FRAME 7300: Albanova con dialogo HD riposizionato ===
"%PY%" research\local_sdl_parity.py --frame 7300 --script "_migration\intro_italian_replay.txt" --expect-extended --expect-ui-bottom
if errorlevel 1 goto :error
echo === FRAME 10700: abitazione 1:0, layout interno HD e dialogo in basso ===
"%PY%" research\intro_to_house.py --output "_migration\intro_house_replay.txt"
if errorlevel 1 goto :error
"%PY%" research\local_sdl_parity.py --frame 10700 --script "_migration\intro_house_replay.txt" --expect-extended --expect-ui-bottom
if errorlevel 1 goto :error
if exist "Salvataggi_privati\zone-seeds\Z08.sav" if exist "Salvataggi_privati\zone-seeds\Z08.boot.txt" (
 echo === FRAME 1600: Cuordilava, save pubblico verificato con mGBA originale ===
 "%PY%" research\local_sdl_parity.py --frame 1600 --save "Salvataggi_privati\zone-seeds\Z08.sav" --script "Salvataggi_privati\zone-seeds\Z08.boot.txt" --expect-extended
 if errorlevel 1 goto :error
)
echo PASS: tutti i campioni indipendenti di ROM e UI.
echo Pixel non UI invariati, dialogo pixel-perfect in basso.
echo Layout interni estesi usando la ROM originale.
echo Nessuna ROM e nessun salvataggio modificato.
exit /b 0
:error
echo FALLITO: controlla i report locali in _migration.
exit /b 1
