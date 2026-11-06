@echo off
setlocal
set "ROOT=%~dp0"
set "MGBA=%ROOT%mGBA_stock\mGBA-0.10.5-win64\mGBA.exe"
set "ROM=%ROOT%Pokemon - Versione Smeraldo.gba"
set "SAVE=%ROOT%Salvataggi_privati\recuperati\smeraldo_st2_flash128_recovered.sav"
set "SESSION=%ROOT%Salvataggi_privati\sessioni\avanzato"
set "SESSION_ROM=%SESSION%\Pokemon - Versione Smeraldo.gba"
set "SESSION_SAVE=%SESSION%\Pokemon - Versione Smeraldo.sav"
if not exist "%MGBA%" (echo ERRORE: mGBA non installato.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: ROM originale assente.& pause & exit /b 1)
if not exist "%SAVE%" (echo ERRORE: manca il save avanzato recuperato.& echo Esegui Importa_Salvataggi.bat dopo aver copiato lo snapshot originale nella cartella Salvataggi_privati\originali.& pause & exit /b 1)
if not exist "%SESSION%" mkdir "%SESSION%"
if not exist "%SESSION_ROM%" (
 copy /B "%ROM%" "%SESSION_ROM%" >nul
 if errorlevel 1 (echo Copia ROM di lavoro fallita.& pause & exit /b 1)
)
if not exist "%SESSION_SAVE%" (
 copy /B "%SAVE%" "%SESSION_SAVE%" >nul
 if errorlevel 1 (echo Copia save di sessione fallita.& pause & exit /b 1)
)
echo Questa sessione conserva progressi separatamente e non sovrascrive il dump o il save originale.
start "" "%MGBA%" "%SESSION_ROM%"
