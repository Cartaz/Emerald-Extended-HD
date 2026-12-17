# Pokémon Smeraldo HD — sviluppo locale

## Avvio corrente

Aprire **EmeraldHD.exe** da `C:\Giochi\Sviluppo\Emerald HD`, quindi scegliere lo slot ricerca o nuova partita.

Dal 17 novembre 2026 l'unico renderer di gioco mantenuto usa una viewport geografica **480×320**, con tile e sprite originali. Su monitor 3840×2160 la presentazione nearest-neighbor usa scala proporzionale **6,75×**: immagine **3240×2160**, centrata, con **300 pixel neri per lato** e nessun margine sopra/sotto.

La scala si adatta automaticamente al display conservando il rapporto 3:2; non viene stirata l'immagine. Il gioco emulato rimane 240×160 nel core originale. Intro, menu, Borsa e lotte usano i pixel originali replicati nella viewport logica.

Controlli: frecce, Z=A, X=B, Invio=START, Backspace=SELECT. Esc chiude, F11 alterna finestra/fullscreen, F1 mostra il riferimento GBA centrato, F2 gestisce lo spostamento dei dialoghi riconosciuti.

## Unica pipeline

- Frontend: `research/mgba_sdl_world.c`.
- Dimensioni: `research/native/hd_viewport.h`; gli strumenti Python leggono lo stesso contratto tramite `research/viewport.py`.
- Binario di gioco: `local-build/bin/SmeraldoHD_World_HD.exe`. Non contiene l'autopilota: se riceve `SM_ZONE_NAV_FILE` o `SM_AUTO_TARGET` esce con codice 4.
- Binario dei sopralluoghi: `local-build/bin/SmeraldoHD_Fieldwork.exe`, stesso renderer più l'autopilota di frontiera/zona (`research/hd_autopilot_fieldwork.c`); lo usa solo `research/local_hoenn_20_runner.py`. L'agente di frontiera richiede `SM_AUTO_REPORT`.
- Indirizzi RAM BPEI: un solo proprietario, `research/native/bpei_ram.h` (lettura runtime in `research/native/bpei_live.h`).
- Build del motore: pulsante **Compila il motore HD** dell'hub oppure `build-local-mgba.sh` in MSYS2 (produce entrambi i binari). Il parametro posizionale facoltativo indica una directory di output isolata per il QA.
- Build dell'hub: `bash build-hub.sh [output.exe]` in MSYS2 MinGW64 (default `EmeraldHD.exe`).
- Test: `.venv\Scripts\python.exe -m unittest discover -s tests -v`.
- Video QA: pulsante dell'hub, oppure `.venv\Scripts\python.exe research\qa_capture_video.py --preset intro`.
- NPC: `.venv\Scripts\python.exe research\verify_hd_npc_local.py --scene albanova`.
- Transizioni: `research/qa_transition_torture.py`, default 480×320, con replay e seed autentici.

I frontend prototipo, le vecchie cartelle HD compilate e la build separata del test 480 non sono più percorsi di avvio. Non ricrearli. Il repository GitHub è pubblico: i workflow storici con ROM cifrata o screenshot restano solo nell'archivio privato, e `osservazioni sul campo/`, `Salvataggi_privati/`, `local-output/` e `local-build/` non vengono mai committati.

## Salvataggi e riferimento originale

Gli slot normali rimangono `Salvataggi_privati/sessioni/hd/Ricerca.sav` e `NuovaPartita.sav`.
Il seed di sviluppo attuale è `Salvataggi_privati/zone-seeds/Lega_Completa_ITA.sav`: salvataggio pubblico **italiano**, Lega battuta, otto medaglie e otto MN nella Borsa, verificato con mGBA stock e 180 frame RGB contro il renderer HD. È importato nello slot `Ricerca.sav` e nello slot stock per test; le sessioni di gioco possono evolvere indipendentemente dal seed. **Non usarlo per certificare la legittimità storica degli eventi della partita di terzi.** Il vecchio `Z08.sav` resta solo come fixture di regressione dei replay già registrati; le vecchie copie duplicate e il test 480 separato sono stati rimossi.

La ROM personale BPEI deve avere SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Non modificarla o distribuirla. Il riferimento osservabile resta mGBA stock 0.10.5, avviabile dall'hub nella sua sessione separata.

`mGBA_stock`, `upstream/mgba`, `.venv` e `local-build/mgba` sono dipendenze condivise necessarie. Gli screenshot e i tracciati dei sopralluoghi sono evidenze storiche, non copie inutili del renderer.

## Stato e limiti

La migrazione 480×320 / 6,75× è installata e osservata su una finestra reale 4K. Il confronto stock dei nuovi replay verifica i pixel nativi e le scene fisse; non certifica ogni pixel periferico o tutti i perimetri di Hoenn.

Correzioni successive alla migrazione, validate nei replay del 17 novembre:
- continuità geografica e bordi nelle transizioni esaminate (inclusi Cuordilava e i raccordi di Ciclamipoli); **non** ancora certificata su tutta Hoenn;
- riconoscimento e ricollocazione del dialogo alternativo di Gemma, con test stock/HD PASS;
- suite ripetuta 196/196 PASS al 17 novembre (201/201 dopo l'audit del 17 dicembre 2026, con i test C senza GCC ora falliti invece che saltati).

NPC statici già osservati possono rimanere visibili fuori dal raggio GBA grazie alla cache conservativa (Cuordilava verificata). La nuova correzione degli NPC **vivi e mobili** dopo connessioni senza warp, verificata sul Percorso 117 Ciclamipoli–Mentania, autentica la mappa via SaveBlock1 e usa posizioni relative fra Sprite originali: 3 NPC extra al frame 2600, 180 frame stock/HD pixel-perfect, 481 frame di attraversamento senza anomalie. Non inventa NPC mai caricati né anima personaggi rimossi dal runtime. Restano aperti gli NPC mai caricati, gli stati script, effetti speciali e la grafica dinamica periferica. Rapporto: [NPC mobili Percorso 117](docs/HD_NPC_MOVING_ROUTE117_2026_11_17.md).

Il binario storico `SmeraldoHD_960_Reference.exe` non è più presente nel workspace (verificato il 17 dicembre 2026). Gli importatori possono leggere le prove storiche 960×640 senza mantenere un secondo renderer. Gli eseguibili diagnostici obsoleti e il vecchio alias `SmeraldoHD_World.exe` sono stati spostati in `local-output/archive/local-build-bin-20261217/`.

Dettagli: [NPC statici rimossi per distanza e relativo QA](docs/HD_NPC_CULLING_WITNESS_2026_11_17.md), [correzioni geografiche e dialogo Gemma](docs/HD_RENDER_CORRECTIONS_2026_11_17.md) e [migrazione 480×320 / pulizia precedente](docs/HD_480_MAIN_AND_CLEANUP_2026_11_17.md).
Per le regole vincolanti leggere [AGENTS.md](AGENTS.md). I report datati in docs descrivono ciò che era stato verificato allora e non sostituiscono questa procedura corrente.
