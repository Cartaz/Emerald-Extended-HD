@echo off
setlocal
cd /d "%~dp0"
if exist "C:\msys64\mingw64\bin\gcc.exe" set "PATH=C:\msys64\mingw64\bin;C:\msys64\usr\bin;%PATH%"
if not exist "_migration" mkdir "_migration"
set "PY=%~dp0.venv\Scripts\python.exe"
if not exist "%PY%" (echo ERRORE: ambiente Python non trovato.& exit /b 1)
echo === TEST SENZA ROM ===
"%PY%" -m unittest discover -s tests -v > "_migration\unittest.log" 2>&1
set "TEST_EXIT=%ERRORLEVEL%"
findstr /C:"Ran " /C:"OK" /C:"FAILED" "_migration\unittest.log"
echo TEST_EXIT=%TEST_EXIT%
echo === AUDIT ROM BPEI LOCALE ===
"%PY%" research\rom_audit.py --rom "%~dp0Pokemon - Versione Smeraldo.gba" --output "%~dp0local-output" > "_migration\rom-audit.log" 2>&1
set "AUDIT_EXIT=%ERRORLEVEL%"
type "_migration\rom-audit.log"
echo ROM_AUDIT_EXIT=%AUDIT_EXIT%
if not "%TEST_EXIT%"=="0" exit /b %TEST_EXIT%
exit /b %AUDIT_EXIT%
