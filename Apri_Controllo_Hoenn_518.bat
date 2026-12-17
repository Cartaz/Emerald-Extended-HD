@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "DASH=%CD%\local-output\hoenn_518_2026_11_06\hoenn_518_dashboard.html"
if not exist "%DASH%" (
 echo Dashboard non disponibile: eseguire prima Controlla_Hoenn_518.bat.
 exit /b 1
)
start "" "%DASH%"
