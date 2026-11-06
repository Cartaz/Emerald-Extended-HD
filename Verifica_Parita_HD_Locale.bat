@echo off
setlocal
cd /d "%~dp0"
set "PY=%~dp0.venv\Scripts\python.exe"
if not exist "%PY%" (echo ERRORE: Python virtuale non disponibile.& exit /b 1)
if not exist "local-build\bin\SmeraldoHD_World.exe" (echo ERRORE: compila prima con Compila_Smeraldo_HD_Locale.bat.& exit /b 1)
if not exist "_migration" mkdir "_migration"
echo === FRAME 420: inizio gioco, periferia nera ===
"%PY%" research\local_sdl_parity.py --frame 420 --expect-black-periphery
if errorlevel 1 goto :error
echo === FRAME 7000: Albanova 0:9, estensione attiva ===
"%PY%" research\intro_input.py --output "_migration\intro_italian_replay.txt"
if errorlevel 1 goto :error
"%PY%" research\local_sdl_parity.py --frame 7000 --script "_migration\intro_italian_replay.txt" --expect-extended
if errorlevel 1 goto :error
echo === FRAME 10700: abitazione 1:0, periferia nera ===
"%PY%" research\intro_to_house.py --output "_migration\intro_house_replay.txt"
if errorlevel 1 goto :error
"%PY%" research\local_sdl_parity.py --frame 10700 --script "_migration\intro_house_replay.txt" --expect-black-periphery
if errorlevel 1 goto :error
echo PASS: 3 riproduzioni indipendenti, nessuna ROM e nessun salvataggio modificato.
exit /b 0
:error
echo FALLITO: controlla i report locali in _migration.
exit /b 1
