@echo off
setlocal
rem Same save policy as EmeraldHD.exe: validated graphics play on a persistent
rem private slot; the research seed itself is never written.
set "ROOT=%~dp0"
set "ROM=%ROOT%Pokemon - Versione Smeraldo.gba"
set "EXE=%ROOT%local-build\bin\SmeraldoHD_World_HD.exe"
set "SEED=%ROOT%Salvataggi_privati\zone-seeds\Lega_Completa_ITA.sav"
set "SLOTS=%ROOT%Salvataggi_privati\sessioni\hd"
set "LOG=%ROOT%local-output\last-live-session.log"
set "SM_INPUT_REPLAY_OUTPUT=%ROOT%local-output\last-live-inputs.txt"
if not exist "%EXE%" (echo ERRORE: compila prima con Compila_Smeraldo_HD_Locale.bat.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: ROM BPEI non trovata.& pause & exit /b 1)
cd /d "%ROOT%"
if not exist "%ROOT%local-output" mkdir "%ROOT%local-output"
echo Emerald HD - build locale corrente.
echo Diagnostica automatica ultima sessione: "%LOG%"
echo Pulsanti GBA registrati per riprodurre i problemi: "%SM_INPUT_REPLAY_OUTPUT%"
echo F1 = estensione terreno, F2 = dialoghi HD in basso, F11 = schermo intero.
echo ROM e salvataggio di ricerca originali rimangono inalterati.
if "%SM_LIVE_BG%"=="1" goto readonly
if /I "%~1"=="nuovo" (set "SLOT=%SLOTS%\NuovaPartita.sav") else (set "SLOT=%SLOTS%\Ricerca.sav")
if not exist "%SLOTS%" mkdir "%SLOTS%"
if not exist "%SLOTS%" (echo ERRORE: impossibile creare "%SLOTS%".& pause & exit /b 1)
if /I not "%~1"=="nuovo" if not exist "%SLOT%" if exist "%SEED%" (
 copy "%SEED%" "%SLOT%" >nul || (echo ERRORE: impossibile inizializzare lo slot dal seed.& pause & exit /b 1)
)
echo Slot persistente: "%SLOT%" ^(i salvataggi in gioco vengono conservati^).
"%EXE%" --fullscreen --rom "%ROM%" --save-session "%SLOT%" 2>"%LOG%"
goto end
:readonly
rem Non-validated live VRAM graphics must not write any saved progress.
echo [SPERIMENTALE] Seed aperto in SOLA LETTURA: i progressi NON vengono salvati.
if /I "%~1"=="nuovo" echo [SPERIMENTALE] "nuovo" ignorato: come nell'hub, la grafica VRAM usa sempre il seed di ricerca.
if exist "%SEED%" (
 "%EXE%" --fullscreen --rom "%ROM%" --save "%SEED%" 2>"%LOG%"
) else (
 "%EXE%" --fullscreen --rom "%ROM%" 2>"%LOG%"
)
:end
if errorlevel 1 pause
exit /b %ERRORLEVEL%
