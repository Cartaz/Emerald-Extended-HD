# Emerald HD — ambiente di sviluppo locale (Windows 11)

## Percorso e origine

Workspace: `C:\Giochi\Sviluppo\Emerald HD`.
Importazione dalla repository privata `Cartaz/Pokemon-emerald-extended-HD-research`, branch `main`, commit GitHub `5edd2b4d37ffd27c79c5f9e81bee817a4ca0486b` (6 novembre 2026). I dati di ricerca e le coppie di screenshot sono stati scaricati e confrontati con gli hash Git sorgente. Il collegamento GitHub sul PC non è autenticato: **nessuna sincronizzazione automatica o push configurato**.

Il dump privato `Pokemon - Versione Smeraldo.gba` era già in questa cartella. È stato lasciato intatto e verificato come BPEI, 16 MiB, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Non modificare, committare, sincronizzare o pubblicare ROM, salvataggi o chiavi.

## Avvio

- `Avvia_Smeraldo_Originale.bat`: mGBA ufficiale 0.10.5, via `mGBA_stock\mGBA-0.10.5-win64\mGBA.exe`. Crea una **copia separata** del dump in `Salvataggi_privati\sessioni\originale` e conserva lì i futuri salvataggi; non avvia direttamente il dump sorgente.
- `Avvia_Smeraldo_HD_Sperimentale.bat`: `HD_prototipo\SmeraldoHD_World.exe` e DLL della build Windows GitHub Actions n. 41883381550, 4 novembre 2026. È **solo un prototipo grafico**, non è verificato su Windows reale e non garantisce salvataggi SRAM persistenti; non usare salvataggi importanti.
- `Avvia_Smeraldo_HD_Locale.bat`: apre la build compilata direttamente sul PC, in `HD_compilato_locale`. Restano le stesse limitazioni sperimentali sui salvataggi e sul rendering esteso.
- `Compila_Smeraldo_HD.bat`: compila il fork di ricerca contro il codice **upstream mGBA 0.10.5** presente in `upstream\mgba`, usando la toolchain `C:\msys64` e lo script `scripts\build-local.sh`; log in `_migration\build-local.log`.
- `Verifica_Smeraldo_Locale.bat`: lancia i test Python senza ROM e l'audit della ROM locale; risultati in `_migration\unittest.log` e `_migration\rom-audit.log`.
- `Verifica_Parita_HD_Locale.bat`: verifica due processi indipendenti mGBA sugli stessi input/frame (420, 7000 Albanova, 10700 casa), registra report in `_migration` e fallisce se il centro RGB differisce o l'interno non ha periferia nera.

Dipendenze già installate: Python 3.12.10, ambiente `.venv` con `cryptography==46.0.4` e Pillow; mGBA 0.10.5 stock portable; build sperimentale Windows con libmgba.dll e SDL2.dll. Toolchain locale MSYS2/MinGW64 con GCC, CMake, Ninja, pkg-config e SDL2 **già disponibile e utilizzata con successo**. La compilazione del 6 novembre 2026 ha prodotto entrambi gli eseguibili e la DLL mGBA con exit code 0.

## Salvataggi di gioco

In `fieldwork-inbox\secure-session` sono presenti `transported_save.enc.b64`, `receiver_private.enc.b64` e `receiver_public.b64` importati dal repository. Si tratta di un salvataggio **cifrato**, NON di un `.sav` caricabile da mGBA. Il ripristino con `research\private_fieldwork_transport.py` richiede la chiave AES-256-GCM `EMERALD_ROM_AES256_KEY_B64`, disponibile ai precedenti workflow Actions ma **non presente sul PC**. Non richiedere che venga incollata in chat, commit, log o script.

Prima di caricare un salvataggio avanzato in mGBA stock, ottenere una copia `.sav` autentica (Flash128 da 131072 byte) oppure ripristinare in ambiente locale il salvataggio cifrato con il segreto disponibile al proprietario. Il launcher `Ripristina_Salvataggio_Protetto.bat` esegue la decifratura soltanto se la variabile d'ambiente `EMERALD_ROM_AES256_KEY_B64` è già disponibile localmente, e **non sovrascrive mai** un `.sav` esistente. Proteggere e fare backup dei salvataggi: il renderer HD sperimentale non è idoneo all'uso per una partita importante.

## Materiale migrato

- `research`: strumenti di audit/render, bridge mGBA, controller e replay reali delle 20 zone.
- `tests`, `data`, `docs`, `docs\fieldwork-results\Z01..Z20`, `docs\fieldwork-zones`, `.github\workflows`, `fieldwork-control`: implementazione e tracciabilità precedenti.
- `osservazioni sul campo`: **3375 file originali della repository** (circa 110 MB), compresi screenshot 240x160, HD 960x640, tracce e manifest. La presenza degli screenshot non implica il completamento certificato dei perimetri.
- `mGBA_stock`, `HD_prototipo`, `HD_compilato_locale`, `upstream\mgba`: emulatori, build locale e sorgenti upstream separati dalla ROM.
- `_migration`: log, script e copie di lavoro tecniche locali, non da versionare.

## Test del 6 novembre 2026

- Suite `python -m unittest discover -s tests -v`: **134/134 superati su Windows con GCC** nell'ultimo controllo integrale (124 iniziali più 10 nuovi test dei registri/replay, nessuno saltato). Un test nativo e lo script `compare_native.py` sono stati corretti per liberare i DLL caricati prima della cancellazione della directory temporanea; non cambia il comportamento del gioco.
- Audit `research/rom_audit.py`: SHA-1 e BPEI validi, 518 mappe e 134 connessioni planari censite, nessuna connessione malformata.
- Build MSYS2 del renderer HD: compilazione C di mGBA e dei due prototipi **PASS**, artefatti in `HD_compilato_locale`.
- `research/local_bpei_smoke.py` ha completato **420/420 frame** sulla ROM italiana autentica con `local-build/bin/mgba_local_scout.exe` e codifica binaria stdin corretta per Windows. **Non ancora verificati**: boot grafico interattivo con save avanzato, esecuzione dei 20 worker interamente locali, replay stock su tutte le mappe e fedeltà completa del prototipo HD.

## Controllo completo delle 518 mappe — livello di prova STATICO

- `Controlla_Hoenn_518.bat`: ripete sulla ROM locale tutti gli audit statici, decoder C/Python, archivio e collisioni per 20 zone; esegue la suite di test. Non avvia sopralluoghi virtuali o teletrasporti.
- `research/local_zone_stock_replay.py`: ricostruisce gli input realmente registrati dal controller Z01, a partire dal replay iniziale di gioco; verifica un frame indipendente stock/HD senza attribuire completamenti falsi. Nuovo campione house `1:0` al frame 12177 con **38.400/38.400 RGB identici** e periferia interna nera.
- `Apri_Controllo_Hoenn_518.bat`: apre la tabella interattiva offline `local-output\\hoenn_518_2026_11_06\\hoenn_518_dashboard.html`, con tutte le 518 mappe filtrabili per zona, tipo e stato.
- Resoconto e limiti: `docs/LOCAL_HOENN_518_AUDIT_2026_11_06.md`. **518/518 statiche verificate; 29 con tracciati storici; 489 senza; 0/518 perimetri completi certificati**. Il salvataggio avanzato autentico non è ancora stato recuperato localmente: nessun agente deve descrivere gli obiettivi statici come screenshot di gioco.

## Nuovo coordinatore Windows delle 20 zone (7 novembre 2026)

- `Avvia_20_Zone_Locale.bat` avvia per impostazione predefinita il **preflight dry-run** dei 20 incarichi (518 mappe esclusive). Per le sessioni reali si passa `--mode live --parallel 4 --frames 40000 --follow-connections --follow-warps`; il controller usa mGBA locale, nessun workflow GitHub o LD_PRELOAD Linux.
- Ogni job salva una directory isolata in `local-output/local-fieldwork/<run_id>/Zxx`. Una zona senza salvataggio autentico e normale replay joypad è `BLOCKED_NO_AUTHENTIC_START` e non produce false visite.
- Primo Z01 reale da reset: la storia blocca l'uscita dalla casa; screenshot stock confermano due dialoghi della madre. La prima finestra è stata chiusa con soli pulsanti B; un movimento genuino `1:0 (8,7) → (8,8)` è stato registrato al frame 13777 e **verificato automaticamente** con due processi mGBA indipendenti, 38.400/38.400 pixel RGB centrali, periferia interna nera. **0 perimetri certificati.**
- Script, parametri, blocchi e salvataggi di partenza: `docs/LOCAL_HOENN_20_RUNNER.md`. Il lavoro rimane locale.

## Regole per gli agenti successivi

**Lavorare localmente in questa cartella come sorgente principale**. Non avviare GitHub Actions o importatori da GitHub, non effettuare push senza richiesta esplicita. Consultare `AGENTS.md`, `docs\ROM_BOOTSTRAP_BPEI.md`, `docs\HOENN_20_JOB_COORDINATOR.md`, `docs\fieldwork-zones\PROTOCOLLO.md` come documentazione delle regole di fedeltà, distinguendo sempre i vecchi comandi CI dal percorso locale. Niente teleport, hack della ROM, screenshot inventati o completamenti del perimetro non certificati. Il gioco originale in mGBA stock resta l'autorità; la periferia HD non verificata rimane nera.
