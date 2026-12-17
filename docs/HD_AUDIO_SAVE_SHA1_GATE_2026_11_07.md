# Emerald HD — chiusura parziale dell'audit F01/F02/F11 (7 novembre 2026)

## Ambito e risultato

**Punto di partenza:** audit `local-output/AUDIT_AGENTS_STRATEGICO_2026_11_07.md` e regole dell'attuale `AGENTS.md`. L'intervento corregge cause precise nel frontend locale e negli strumenti di test; non costituisce una certificazione di fedeltà HD dell'intera Hoenn.

| Rilievo | Risultato | Limite dichiarato |
| --- | --- | --- |
| F01: audio assente e pacing fisso | Canali mGBA e device audio Windows SDL realmente attivi, campioni non silenziosi, zero drop nel replay real-time; pacing riferito ai cicli GBA | Qualità soggettiva all'ascolto, latenza A/V precisa e sessioni lunghe non ancora misurate |
| F02: partita HD senza save persistente | Slot `Ricerca.sav` e `NuovaPartita.sav` separati, salvataggio in-game autentico, file ricaricato da mGBA stock e parità RGB PASS | Non verificati interruzioni di alimentazione, sessioni di molte ore e ogni evento di gameplay |
| F11: ROM verificata solo per header | Hash SHA-1 esatto verificato nel runtime prima di interpretare offset BPEI | SHA-1 è controllo di IDENTITÀ del dump privato, non sostituisce una firma crittografica |
| F08: due build divergenti | Già risolto con la pipeline autorevole `build-local-mgba.sh`; questa build include ora i nuovi moduli | I vecchi BAT rimangono come ingressi di compatibilità |

## Diagnosi originale-first

- Il frontend SDL stock mGBA 0.10.5 configura per default il volume a `0x100` in `upstream/mgba/src/platform/sdl/main.c`. Il frontend HD chiamava `mCoreLoadConfig` senza quel default: il core emetteva milioni di campioni di valore zero, pur eseguendo l'emulazione regolarmente. Il difetto non era nel codice audio della ROM.
- `upstream/mgba/src/platform/sdl/sdl-audio.c` usa gli originali canali mGBA tramite `getAudioChannel`, `blip_set_rates` e `blip_read_samples`. Il nostro modulo `research/native/hd_host_av.c` usa gli stessi canali, con `SDL_QueueAudio` e nessuna scrittura nel core. Il pacing è `280896/16777216` secondi per frame, al posto di `SDL_Delay(16)`. I processi headless non attendono il tempo reale.
- `upstream/mgba/src/gba/overrides.c` registra BPEI come `SAVEDATA_FLASH1M` con `HW_RTC`. `src/gba/savedata.c` salva 16 byte aggiuntivi al termine dei 131072 byte Flash: `GBASavedataRTCWrite`, `GBASavedataRTCRead`. Un file da **131088 byte** dopo un salvataggio autentico non è corrotto. Accettare soltanto 131072 byte rendeva impossibile riaprire il salvataggio dal frontend HD. Il contratto adesso riconosce entrambi i formati senza troncare il buffer RTC.
- Lo strumento `research/local_sdl_parity.py` e il core stock di confronto `research/mgba_local_scout.c` accettano ora entrambi i formati. `research/save_recovery.validate_flash` resta deliberatamente rigoroso per la sola porzione raw 128 KiB; la nuova `validate_mgba_savedata` rappresenta la forma con RTC.
- `research/mgba_sdl_world.c` verifica ora lo SHA-1 del dump privato **prima** di interpretare qualunque offset BPEI. `research/native/bpei_identity.c` usa vettori SHA-1 standard controllati in test indipendenti; non pubblica o incorpora dati Nintendo.

## Soluzioni comparate

**Audio e timing**:
A. Scrivere un emulatore audio/pacing separato da zero (duplicazione della semantica hardware).
B. Riutilizzare canali audio già elaborati dal core stock e inviarli a SDL, con pacing solo sul lato frontend. Scelta **B**: l'emulazione originale resta responsabile della generazione dei campioni.

**Salvataggi**:
A. Clonare la SRAM a intervalli ed esportarla manualmente (rischio di file parziali, perdita RTC, salvataggi con formato reinterpretato).
B. Usare `mCoreLoadSaveFile(..., false)` del core originale per una directory privata con blocco esclusivo per slot; lasciare `--save` come seed di ricerca read-only. Scelta **B**: persistenza e formati appartengono a mGBA.

**Identità ROM**:
A. Fidarsi dei quattro caratteri BPEI (offset potenzialmente sbagliati).
B. Validare l'identità del dump SHA-1 esatto all'ingresso, una sola volta. Scelta **B**: le funzioni con offset fissi ricevono solo il dump per cui sono state verificate.

## Prove effettive

1. Suite integrale dopo il cambiamento: **161/161 test PASS**, output `local-output/launcher/full-regression-after-RTC.log`. Le nuove prove senza ROM includono vettori SHA-1 e casi di memoria Flash128 con/senza RTC.
2. ROM del proprietario, originale e immutata, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Una **copia temporanea** modificata in un byte con header BPEI intatto viene rifiutata dal nuovo eseguibile: `local-output/launcher/rom-identity-report.txt`.
3. Audio su SDL dummy dal vero core, senza cambiamento di ROM o pulsanti: **1.254.567 campioni**, **1.092.699 non silenziosi** a 1700 frame. `local-output/launcher/test-av-session-report.txt`. **Test ulteriore sul dispositivo Windows effettivo**: 900 frame in modalità real-time, device SDL stereo 44.100 Hz correttamente aperto, **663.884 campioni**, **502.016 non silenziosi**, **0 scartati**, exit 0; `local-output/launcher/physical-audio-smoke.err.log`. Non è ancora un giudizio di qualità sonora all'ascolto né un benchmark di latenza.
4. Salvataggio autentico dal menu italiano (solo joypad, replay locale `local-output/launcher/menu-save-final.txt`): schermata originale *DIXIE ha salvato i dati di gioco*. Il file scrivibile viene creato da un seed COPIATO in cartella temporanea ed evolve da 131072 a 131088 byte, con **28 settori validi e due generazioni complete**. Il save di partenza resta SHA-256 identico.
5. Lo stesso file nuovo da 131088 byte viene accettato da processi stock/HD indipendenti tramite i loader mGBA con l'intero RTC: **0/38400 pixel RGB differenti** al frame 1600, camera originale registrata. La prova completa è ripetibile tramite `.venv\\Scripts\\python.exe research/verify_hd_save_local.py` (script di progetto) ed è stata ripetuta sul **binario definitivo**, con esito `SAVE_E2E_PASS`, report privato `local-output/launcher/save-e2e-20261107-132730.json`. Il vecchio test diagnostico isolato è `local-output/launcher/real-save-report.txt`.
6. Salvataggi non validi rifiutati, nessuna persistenza implicita dei seed, doppio processo sullo stesso slot impedito da lock Windows: `local-output/launcher/test-av-session-report.txt`.
7. **5/5 PASS** sui replay original-first della build definitiva compilata alle 13:29, frame 420/7000/7300/10700/1600. Le scene senza dialogo conservano il centro originale 38.400/38.400 RGB; i dialoghi conservano 27.360 pixel originali al centro e 11.040 pixel trasferiti fedelmente in fondo, nessun mismatch. Evidenze `local-output/launcher/release-pacing-parity-*.json`.
8. `EmeraldHD.exe --self-test`: **6 prerequisiti PASS**; GUI reale Windows verificata con avvio dello slot persistente `Ricerca.sav` e chiusura ordinaria. Log della sessione (2.712 frame) `HD_AUDIO_STARTED` a 44.100 Hz stereo, **1.839.914 campioni non silenziosi e 0 scartati**, modalità realtime `1`; non è un test d'ascolto soggettivo. I file di ricerca non vengono aperti in scrittura.

## Confini, ownership, regole

- `research/native/hd_host_av.[ch]`: unicamente presentazione di suono e pacing host. Zero ROM, SRAM, camera o sprite.
- `research/mgba_sdl_world.c`: inizializzazione delle API originali mGBA, distinzione esplicita modalità di ricerca vs partita, prima verifica ROM.
- `research/native/bpei_identity.[ch]`: verifica ingresso dump BPEI, non decodifica né gameplay.
- `launcher/EmeraldHD.c`: nomi e collocazione degli slot locali; esclusione avvii paralleli dalla stessa GUI. La funzione `--save-session` è comunque protetta da lock nel runtime.
- `research/save_recovery.py`: contratto raw Flash vs file mGBA+RTC. Nessuna conversione distruttiva.
- Modalità `SM_LIVE_BG=1` ancora opt-in: usa seed temporaneo, NON uno slot persistente.
- Nessun ROM/salvataggio originale modificato, nessun nuovo push/Actions. Tutti i replay, snapshot e file di lavoro privati sono ignorati da Git.

## Benchmark host misurato (Cuordilava, Windows)

La prima misura di prestazioni dopo il ripristino del pacing non è ricavata dal tempo di startup ma dagli orologi SDL all'interno di `research/native/hd_host_av.c`: `HD_PACING_METRICS`. In una sessione Windows reale (driver video ordinario, audio SDL dummy per non disturbare l'utente), ROM BPEI originale, salvataggio Z08 caricato in memoria, joypad autenticato, **900 frame** (incluso intro/boot e mappa Cuordilava), il frontend ha registrato **15,053 secondi** tra le osservazioni dei frame, **59,724 FPS** medi contro **59,728 FPS** attesi dal clock GBA (280896 cicli a 16777216 Hz). La differenza è ~0,007% nella scena campionata. Sono stati generati **663.884 campioni audio**, di cui **413.781 non nulli**, con `dropped=0`. Log privato: `local-output/launcher/fps-z08-realtime.log`. Non è un benchmark di rendering 4K, di tutte le mappe, del peggior caso di camera/NPC o della latenza effettiva dell'altoparlante. F15 è **parzialmente risolto come misura**, non come certificazione prestazionale complessiva.

## Rilievi NON risolti in questo intervento

**F03, F04, F05, F06, F07, F09, F10, F12 e F15** restano aperti o parziali: bridge runtime coerente; origine/provenienza dei pixel e politica sulle lacune nere; registrazione camera durante fade/warp; NPC despawnati; BG dinamici/meteo/riflessi; 518 perimetri fisici da visitare; output 480×320/4K; tutte le interfacce UI e benchmark real-time audio/video.

Prima di toccare `emerald_world.c` per rimuovere le lacune nere, definire nel modulo ROM l'invariante **tile autenticamente nero ≠ tile privo di dati** e l'ownership dei metadati di provenienza. La patch attuale basata sul colore è ancora un limite del prototipo. Non colorare regioni sconosciute.

## Riferimenti autorevoli

- `upstream/mgba` commit `26b7884` (tag mGBA `0.10.5`), `src/platform/sdl/main.c`, `src/platform/sdl/sdl-audio.c`, `src/gba/savedata.c` (`GBASavedataRTCWrite/Read`), `src/gba/overrides.c` (override BPEI).
- File locali indicati sopra; `docs/VIDEO_113211_EXACT_LIVE_REPLAY_2026_11_07.md` e audit in `local-output/`.
