@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "PY=%CD%\.venv\Scripts\python.exe"
set "ROM=%CD%\Pokemon - Versione Smeraldo.gba"
set "OUT=%CD%\local-output\hoenn_518_2026_11_06"
set "PATH=C:\msys64\mingw64\bin;C:\msys64\usr\bin;%PATH%"
if not exist "%PY%" (
 echo ERRORE: venv Python locale non trovato.
 exit /b 1
)
if not exist "%ROM%" (
 echo ERRORE: ROM privata originale non trovata.
 exit /b 1
)
if not exist "%OUT%" mkdir "%OUT%"
echo [1/5] ROM BPEI: modello originale / 518 mappe
"%PY%" research\fieldmap_518_reference_audit.py --rom "%ROM%" --out "%OUT%" > "%OUT%\audit_fieldmap.log" 2>&1
if errorlevel 1 goto :fail
echo [2/5] Decoder Python vs C nativo / 518 mappe
"%PY%" research\compare_native.py --rom "%ROM%" --compiler "C:\msys64\mingw64\bin\gcc.exe" --output "%OUT%\native_parity_518.json" > "%OUT%\audit_native.log" 2>&1
if errorlevel 1 goto :fail
echo [3/5] Archivio e catalogo 518 mappe, foto verificate
"%PY%" research\local_hoenn_518_control.py --pixel-check --out "%OUT%" > "%OUT%\audit_control.log" 2>&1
if errorlevel 1 goto :fail
echo [4/5] Pianificazione statica delle 20 zone
"%PY%" research\local_hoenn_zone_static_plans.py --out "%OUT%\zone-plans" > "%OUT%\audit_zone_plans.log" 2>&1
if errorlevel 1 goto :fail
echo [5/5] Suite test senza ROM
"%PY%" -m unittest discover -s tests > "%OUT%\audit_tests.log" 2>&1
if errorlevel 1 goto :fail
echo OK: controlli STATICI 518/518 e archivio. Zero perimetri certificati.
echo Dashboard: "%OUT%\hoenn_518_dashboard.html"
exit /b 0
:fail
echo ERRORE: audit interrotto. Consultare i log in "%OUT%".
exit /b 1
