# Pokémon Smeraldo HD — esperimento 480×320
17 novembre 2026. Prova locale privata; nessuna sincronizzazione remota.

## Stato della consegna

**Build separata disponibile e avviata realmente in fullscreen 4K.**
La viewport geografica è realmente 480×320, con tile e sprite nativi.
La verifica completa NON è superata: la continuità dei bordi periferici presenta un difetto riproducibile, già presente nella modalità 960×640. Non considerare questa prova una certificazione completa del renderer o di Hoenn.

L'utente ha osservato la prova e ha espresso una preferenza per 480×320 rispetto a 960×640. Gli eseguibili HD normalmente utilizzati non sono stati sostituiti.

## Avvio e isolamento

Eseguibile da aprire con doppio clic:

`C:\Giochi\Sviluppo\Emerald HD\EmeraldHD_480x320_Test.exe`

Il launcher apre direttamente:

`local-build\480x320-test\bin\EmeraldHD_World_480x320.exe`

Parte a schermo intero. Controlli del frontend: frecce per muoversi, Z=A, X=B, Invio=START, Backspace=SELECT; Esc chiude, F11 alterna fullscreen/finestra, F1 mostra il riferimento GBA centrato, F2 abilita/disabilita lo spostamento dei dialoghi riconosciuti. L'avvio fullscreen e il movimento nel replay sono stati osservati; la commutazione manuale F11 non è certificata da questa prova.

Il salvataggio sperimentale è separato:
`Salvataggi_privati\sessioni\480x320-test\Esperimento.sav`.
Alla prima apertura viene copiata una seed Flash128 valida dallo slot HD Ricerca; in sua assenza viene usata la seed Z08 verificata. La copia viene creata soltanto se lo slot sperimentale non esiste. Il file sorgente non viene scritto. Il normale lock del frontend impedisce a due sessioni di scrivere contemporaneamente lo stesso slot.

Il file .sav nella radice del progetto non ha la dimensione Flash128 attesa; non è stato convertito o modificato. Il primo tentativo di copiarlo nello slot sperimentale è stato rifiutato dal frontend. Quella copia invalida, creata durante la prova, è stata archiviata senza modificarla tra le evidenze; il launcher ora valida le dimensioni prima della copia.

Per tornare alla modalità abituale aprire `EmeraldHD.exe`. Nessun BAT nuovo, nessun cambio al launcher normale, nessuna chiusura intenzionale delle sessioni preesistenti. I replay QA creati durante questa prova terminano da soli.

## Architettura e scelta

Baseline prima della modifica: Albanova, frame 7000, replay intro autentico. mGBA stock e HD installato: entrambi exit 0; **0/38.400 differenze RGB** nel centro originale.

Alternative considerate:
1. Duplicare il frontend 480 e correggere separatamente compositing, UI e scene fisse: duplicazione e rischio di divergenza.
2. Un'unica geometria di presentazione selezionata in compilazione, conservando i default 960×640: scelta adottata.
3. Una risoluzione arbitraria a runtime avrebbe richiesto più stato e una nuova configurazione senza necessità per una prova separata.

`research/native/hd_viewport.h` è ora il proprietario delle dimensioni di presentazione. Il default resta 960×640. La build sperimentale compila con `SM_HD_W=480`, `SM_HD_H=320`. Terreno, buffer, texture, centro GBA, scene fisse e dialoghi derivano dalle medesime dimensioni.

Il compositore riceve direttamente 480 e 320 e lavora sulle coordinate geografiche originali. Non viene prima prodotto né ridimensionato un framebuffer 960×640. Negli stessi frame di esplorazione, il risultato 480 coincide pixel per pixel con la corrispondente regione centrale del 960, come atteso per due composizioni alla stessa densità nativa.

Nessuna modifica al core mGBA, alla ROM, agli ObjectEvent, alla RAM di gioco o alle collisioni. Nessuna aggiunta di terreno o NPC. Il percorso sperimentale live BG rimane opt-in; non è stato abilitato.

## Presentazione 4K

Misura reale registrata dal renderer:
`HD_DISPLAY output=3840x2160 integer_scale=6 nearest=1`
e
`HD_LOGICAL_VIEWPORT width=480 height=320 scene_scale=2 fullscreen=1`.

| Presentazione | Logica | Scala sul 4K | Immagine | Margini per lato |
|---|---:|---:|---:|---:|
| Esplorazione sperimentale | 480×320 | 6× | 2880×1920 | 480 orizzontali, 120 verticali |
| Esplorazione HD abituale | 960×640 | 3× | 2880×1920 | 480 orizzontali, 120 verticali |
| Scene fisse sperimentali | GBA 240×160 replicato 2× nel 480 | 12× totale | 2880×1920 | come sopra |
| Scene fisse HD abituali | GBA replicato 4× nel 960 | 12× totale | 2880×1920 | come sopra |

480×320 mostra quattro volte la superficie GBA e un quarto della superficie 960×640.
A parità di presentazione fisica, tile, sprite e testo nativo del mondo hanno dimensione lineare doppia rispetto al 960; le scene fisse mantengono invece la stessa dimensione fisica.

Chiarimento richiesto durante la prova: l'immagine mGBA mostrata dall'utente riempie tutta l'altezza, mantenendo bande laterali. Su 3840×2160, un'immagine 3:2 a tutta altezza misura 3240×2160: scala GBA 13,5× oppure scala 480×320 6,75×, margini laterali di 300 pixel. Questo conserva le proporzioni ma rinuncia allo scaling intero. Nearest-neighbor può evitare interpolazione, pur producendo pixel fisici di larghezza/altezza alternata. La build consegnata mantiene 6×, come richiesto inizialmente; la modalità 6,75× non è stata implementata.

Una viewport geografica 640×360 a 6× potrebbe riempire anche la larghezza senza deformare il mondo, ma è una proposta distinta, non una funzione della build consegnata. Le scene originali fisse 3:2 non diventano scene 16:9 semplicemente cambiando lo scaling.

## Confronti stock / 480 / 960

Tre processi indipendenti, stessi input, stessa seed quando prevista, stessi frame.
Il riferimento stock è il runner indipendente che chiama il core originale mGBA 0.10.5; non è un confronto fra due processi HD. I confronti avvengono sui buffer RGB prima della compressione.

| Scenario | Frame campionati | Esito stock/480 e stock/960 |
|---|---:|---|
| Albanova, 7000–7059 | 60 | PASS; mondo autentico, NPC extra in tutti i campioni |
| Dialogo Albanova, 7240–7299 | 60 | PASS; regione non UI e finestra originale ricollocata |
| Percorso 112, 4450–4569 | 120 | PASS; viewport geografica attiva |
| Ingresso edificio, 3390–3569 | 180 | PASS; esterno 0:12 → interno 4:5, camera interna ripristinata |
| Uscita edificio, 3650–3829 | 180 | PASS; interno → Cuordilava, camera esterna ripristinata |
| Intro, da 190, passo 2 | 120 | PASS; tutti i campioni FULL |
| Menu iniziale, 5700–5819 | 120 | PASS; tutti i campioni FULL |
| Borsa, da 4800, passo 2 | 180 | PASS; callback BPEI autentico, FULL finale |
| Lotta Numel, da 5810, passo 2 | 180 | PASS; 120 campioni con battle flag autentico, sempre FULL |
| **Totale** | **1200** | **Zero differenze RGB nelle regioni previste** |

Il riquadro originale resta identico quando la UI non viene spostata. Durante il dialogo riconosciuto vengono confrontati separatamente la parte non UI e i pixel originali della finestra ricollocata. Per FULL vengono confrontati tutti i pixel della viewport contro l'esatto ingrandimento nearest del frame stock.

La build di controllo 960, compilata separatamente dagli stessi sorgenti modificati, passa ulteriori confronti stock ai frame 420, 7000, 7300 e 10700. Non è stata installata al posto della build abituale.

Queste prove non certificano tutti i menu, ogni cinematic, tutte le palestre o una partita completa. I fallback durante registrazione/fade restano visibili nel tracciato; non sono stati eliminati per rendere gradevole il video.

## Transizioni: difetto confermato e gate FAIL

`research/qa_transition_torture.py` è stato verificato e corretto prima e durante l'uso:
- rettangoli GBA e dimensioni derivati dalla viewport;
- coordinata frame conservata nei metadata delle anomalie;
- confronto RGB esatto anche per una differenza di un solo bit blu;
- trasformazione tramite la connessione ROM, non confronto di pixel alla stessa posizione sullo schermo;
- confronto anche dei colori dei bordi e della loro scomparsa/comparsa verso UNKNOWN_BLACK.

I primi report PASS erano incompleti: non contavano bordo → sconosciuto. Sono conservati come storia della diagnosi, **non sono l'esito finale**.

| Passaggio | Campioni | Layout RGB diversi | Bordo → nero | Nero → bordo | Esito completo |
|---|---:|---:|---:|---:|---|
| Cuordilava → Percorso 112, 480 | 180 | 0 | 5440 | 0 | **FAIL** |
| Percorso 112 → Cuordilava, 480 | 103 | 0 | 0 | 4800 | **FAIL** |
| Cuordilava → Percorso 112, controllo 960 | 180 | 0 | 107520 | 48384 | **FAIL** |

Nel passaggio di andata 480 vengono confrontati 105.280 pixel di layout; al ritorno 105.920. Lo spostamento della camera trasformata nel riferimento geografico precedente è [0,0] al cambio: la discrepanza non è uno scorrimento dello screenshot.

**Causa individuata:** `emerald_world_draw_active` e il marcatore `sm_mark_active_rom_source` usano il backup finito della mappa attiva, esteso di 7 metatile (8 a est). Quando cambia la mappa attiva, cambia anche il dominio del bordo 2×2. Il layout autentico direttamente collegato resta stabile, ma parti del precedente bordo decorativo perdono la sorgente e diventano nere. La semplice riduzione della viewport diminuisce l'area coinvolta; non corregge la causa.

Gravità **alta per il requisito di continuità visiva**, senza evidenza di alterazione del gameplay originale. Non è una regressione geografica introdotta dal 480: si riproduce anche a 960.

Non sono stati aggiunti cache di vecchi pixel, riempimenti ripetuti illimitati o atlanti di secondo livello: maschererebbero il difetto o violerebbero la provenienza prevista dalle istruzioni. La correzione strutturale ancora necessaria appartiene al compositore/provenienza geografica: distinguere il bordo del backup nativo da una superficie periferica stabile con proprietario geografico verificato. Serve una regola documentata e verificata sui collegamenti reali, prima di cambiare il renderer principale. L'esperimento non può essere dichiarato completamente validato finché questo gate resta rosso.

Report autorevoli:
- `local-output/480x320-test-20261117/torture-border-complete/report.json`
- `local-output/480x320-test-20261117/torture-480-return-complete/report.json`
- `local-output/480x320-test-20261117/torture-960-border-complete/report.json`

## NPC: runtime autentico e limite degli oggetti non caricati

La sonda stock indipendente ad Albanova frame 7000 osserva:
- 8 template ROM, che NON equivalgono a 8 NPC attivi;
- 3 ObjectEvent runtime reali: giocatore, camion e un personaggio;
- il personaggio fuori dalla finestra GBA ha ObjectEvent.offscreen=1 e ObjectEvent.invisible=0;
- lo Sprite è censurato dalla finestra nativa ma resta caricato;
- palette 16/16 e immagine OBJ VRAM 256/256 byte corrispondenti al frame autentico.

Il renderer 480 disegna questo NPC fuori dalla finestra originale (218 pixel al frame 7000) e preserva il centro stock. Il disegno usa coordinate, animazione, flip, palette e priorità live esistenti, con i gate VRAM già presenti. Non sono stati creati nuovi ObjectEvent.

Gravità/limiti: gli eventi non istanziati dal gioco restano assenti. Animazioni/occlusioni speciali, riflessi, meteo, despawn e tutti gli altri NPC di Hoenn non sono certificati da questi campioni. I test di sorting, maschera BG1 e VRAM restano prove sintetiche, non una certificazione visiva universale.

## Test senza ROM e integrità

- Build frontend 480, controllo 960 e launcher: PASS con GCC, `-Wall -Wextra -Werror`.
- Nuovi test geometria/diagnostico: **9/9 PASS**.
- Suite completa finale: **195 eseguiti, 194 PASS, 1 ERROR, nessun test saltato**.
- L'errore è `test_detect_and_bottom_anchor_real_pixels`, variante palette del dialogo Gemma: riprodotto sul file del renderer precedente alla modifica, con la stessa asserzione ed exit 3. Gravità **bassa per questo esperimento**; ricollocazione di quella variante non verificata/corretta. Nessuna modifica al riconoscitore per far passare il test.
- Prove stock/960 di controllo: 4/4 PASS.
- Hash di 11 file protetti (ROM, salvataggi originali, eseguibili HD canonici e hub): **11/11 invariati** dopo le prove.
- Video reale: recorder exit 0, gioco exit 0, decodifica FFmpeg PASS.
- Una sessione reale aggiuntiva da checkpoint è terminata normalmente a 2400 frame, exit 0; questo non certifica da solo la commutazione F11.

## Screenshot e video

`local-output/480x320-test-20261117/Confronto_EmeraldHD_240_480_960.html` contiene le PNG native in modo autosufficiente e permette di alternare tre renderer nello stesso frame. Il canvas applica scaling intero con smoothing disabilitato; il pulsante fullscreen conserva il rapporto e centra l'immagine.

Ogni scenario ha stock.png, 480.png, 960.png e confronto.png: pannelli tutti da 960×640, con ingrandimenti interi rispettivamente 4×, 2× e 1×. Le immagini con suffisso -4k.png simulano esattamente la presentazione centrata 2880×1920 su una tela 3840×2160; sono ricostruzioni di presentazione dalle PNG native, non fotografie del desktop.

`fullscreen-480x320-4k.mp4`: **registrazione effettiva della finestra fullscreen**, 3840×2160, 30 fps, 13 secondi. Include movimento e attraversamento in entrambe le direzioni. Parte da un checkpoint originale ottenuto mediante replay ordinario; nessuna modifica di RAM o salvataggi. La registrazione H.264 è lossy e serve all'osservazione umana; i confronti esatti usano i buffer precompressione. Il difetto dei bordi non è rimosso dal video.

## Riproduzione della build e file modificati

Dalla radice del progetto:
`.venv\Scripts\python.exe research\build_experimental_480.py`

Lo script usa la DLL mGBA già compilata e invariata, genera gli output in una directory separata e copia lì le dipendenze. Non riconfigura Ninja/CMake né sovrascrive i binari HD normali. Chiudere soltanto la propria istanza sperimentale prima di ricompilarne il file.

Sorgenti aggiunti: `hd_viewport.h`, launcher dedicato, build dedicata, strumenti QA/confronto e registrazione; test dedicati C/Python.
Sorgenti condivisi modificati: `mgba_live_extended.c`, `mgba_sdl_world.c`, `field_ui_reflow.h`, `hd_scene_presentation.h`, funzione di confronto di `qa_capture_video.py`, diagnostico `qa_transition_torture.py`.
Il diff della sola sessione rispetto alla copia dei sorgenti iniziali è in `our-changes.diff`; il lavoro non committato preesistente non è stato eliminato o ripristinato.

## Fonti primarie

1. Dump personale BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, letto senza modifiche.
2. Frame, ObjectEvent e OBJ VRAM osservati tramite processi indipendenti del core originale mGBA 0.10.5; log/report di questa sessione.
3. Codice locale `emerald_world_draw_active`, `emerald_world_draw_hd_layers`, `sm_mark_active_rom_source`, bridge runtime e renderer NPC.
4. Codice originale di riferimento: [fieldmap.c](https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c), [field_camera.c](https://github.com/pret/pokeemerald/blob/master/src/field_camera.c), [sprite.c](https://github.com/pret/pokeemerald/blob/master/src/sprite.c). La decompilazione inglese non viene usata per inventare indirizzi BPEI o certificare pixel mai osservati.
5. [SDL integer scaling](https://wiki.libsdl.org/SDL2/SDL_RenderSetIntegerScale), [logical size](https://wiki.libsdl.org/SDL2/SDL_RenderSetLogicalSize), [nearest-neighbor](https://wiki.libsdl.org/SDL2/SDL_HINT_RENDER_SCALE_QUALITY).
6. [FFmpeg gdigrab](https://ffmpeg.org/ffmpeg-devices.html#gdigrab), per la cattura reale della finestra.

La centralizzazione della geometria rende più semplice la prossima modifica di presentazione senza cambiare il gioco originale; il difetto di proprietà dei bordi resta una responsabilità distinta, esplicitamente non risolta.
