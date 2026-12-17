@echo off
setlocal
set "ROOT=%~dp0"
set "ROM=%ROOT%Pokemon - Versione Smeraldo.gba"
set "EXE=%ROOT%local-build\bin\SmeraldoHD_World_HD.exe"
set "SAVE=%ROOT%Salvataggi_privati\zone-seeds\Lega_Completa_ITA.sav"
set "LOG=%ROOT%local-output\last-live-session.log"
set "SM_INPUT_REPLAY_OUTPUT=%ROOT%local-output\last-live-inputs.txt"
if not exist "%EXE%" (echo ERRORE: compila prima con Compila_Smeraldo_HD_Locale.bat.& pause & exit /b 1)
if not exist "%ROM%" (echo ERRORE: ROM BPEI non trovata.& pause & exit /b 1)
cd /d "%ROOT%"
if not exist "%ROOT%local-output" mkdir "%ROOT%local-output"
echo Emerald HD - build locale corrente, non il vecchio HD_compilato_locale.
echo Diagnostica automatica ultima sessione: "%LOG%"
echo Pulsanti GBA registrati per riprodurre i problemi: "%SM_INPUT_REPLAY_OUTPUT%"
echo Solo tasti del gioco (frame e maschera), nessun input di altre applicazioni.
echo F1 = estensione terreno, F2 = dialoghi HD in basso, F11 = schermo intero.
echo NPC attivi fuori dalla schermata GBA: primo renderer ROM originale sperimentale.
echo Animazioni complesse e NPC non caricati restano da validare; nessun personaggio inventato.
echo ROM e salvataggi originali rimangono inalterati.
if /I "%~1"=="nuovo" goto fresh
if exist "%SAVE%" (
 echo Salvataggio di ricerca con Lega completata e 8 MN: Centro Pokemon di Ciclamipoli.
 "%EXE%" --fullscreen --rom "%ROM%" --save "%SAVE%" 2>"%LOG%"
 goto end
)
:fresh
echo Avvio nuova partita senza salvataggio.
"%EXE%" --fullscreen --rom "%ROM%" 2>"%LOG%"
:end
if errorlevel 1 pause
exit /b %ERRORLEVEL%
