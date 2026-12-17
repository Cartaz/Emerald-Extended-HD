# Emerald HD — audit F04: provenienza e rettangoli di connessione

**Data:** 7 novembre 2026. **Ambiente:** Windows 11, branch `local-dev`, ROM BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, mGBA stock 0.10.5. Non è una certificazione della visuale ampliata su tutte le 518 mappe.

## Problema riprodotto prima dell'intervento

Il vecchio `emerald_world_draw_hd` applicava `copy_neighbor_terrain_preserve_blank`: un tile 8×8 composto da RGB nero veniva ignorato quando il pixel della fascia GBA già presente era non nero. BG1 applicava invece `copy_rect_outside_native` e poteva pertanto scegliere una fonte differente.

Una prima sostituzione della regola sul colore con la copia geometrica di tutti i pixel della connessione ha reso neri **28.160 pixel** al frame reale Albanova 7000 e 7300, precisamente nel rettangolo **x=408..727, y=152..239** (320×88). Il centro GBA continuava ad avere 0 differenze, ma la fascia nera copriva la parte superiore di Albanova. La stessa modifica non introduceva pixel diversi nel Centro Pokémon di Cuordilava (frame 1600). Gli screenshot prima/dopo e la mappa delle differenze sono in `local-output/launcher/provenance-diff/` (materiale privato).

Questi 28.160 pixel NON erano prova di un tile ROM nero: provenivano da un **errore nel clipping del rettangolo sorgente**. Per una connessione a nord che terminava prima della fascia nativa, `copy_rect_outside_native` copiava da `y0` fino a `native_top` senza limitare la fine a `y1` del layout collegato. Lo scratch nero fuori dalla mappa sovrascriveva così un layout attivo reale. L'eccezione basata sul nero aveva mascherato il difetto, non risolto la causa.

## Alternative considerate

1. **Mantenere l'eccezione sul colore RGB**: riduceva il sintomo, ma confonde nero autentico e assenza di geometria; terreno e BG1 potevano provenire da mappe diverse. Respinta.
2. **Dare precedenza indiscriminata a tutta la banda di backup**: proteggeva il layout e i bordi, ma lasciava i colori del tileset attivo al posto delle texture della connessione anche nelle estensioni HD reali; non correggeva l'accesso oltre il rettangolo. Respinta come correzione generale.
3. **Definire la fonte sulla base dei rettangoli autentici e correggere il clipping**: unificare scelta geografica di terreno/BG1, non utilizzare il colore come validità, non copiare mai oltre i limiti della mappa, esporre la provenienza ROM. **Scelta.**

## Contratto e implementazione

File: `research/native/emerald_world.c` e `emerald_world.h`.

- La nuova `emerald_world_draw_hd_layers` determina **una sola volta** la geometria dei collegamenti diretti del `MapHeader`, usando il codice originale di decodifica mappa; applica esattamente gli stessi rettangoli fuori dal centro GBA a terreno e maschera BG1. Mantiene la precedenza dei collegamenti nell'ordine ROM e non visita collegamenti di secondo livello.
- I chiamanti storici `emerald_world_draw_hd` / `emerald_world_draw_hd_bg1_mask` sono compatibili ma delegano alla stessa implementazione semantica; il frontend normale chiama **una sola** operazione che restituisce i due livelli.
- `copy_rect_outside_native` calcola l'intersezione con **entrambe** le condizioni: rettangolo del layout collegato e complemento del 240×160 nativo. Le fasce superiore, inferiore, sinistra e destra non vanno mai oltre `x0/x1/y0/y1`.
- Il chiamante può passare una maschera a 1 byte/pixel `provenance` (opzionale) con valori ROM-stage: `UNKNOWN_BLACK`, `ACTIVE_LAYOUT`, `ACTIVE_BORDER`, `DIRECT_CONNECTION`. Nessun valore dipende dall'RGB o indovina un tile. Questa è **la fonte del terreno ROM prima** di disegnare i pixel live GBA, NPC e UI: non è ancora un audit pixel-per-pixel della composizione finale.
- Nel runtime `research/mgba_sdl_world.c`, la stessa operazione popola background, BG1 e provenienza. Se una delle due composizioni fallisce, l'estensione rimane disabilitata (fail closed). Gli snapshot producono `HD_ROM_STAGE_PROVENANCE` con i conteggi per classificazione.
- Il centro GBA continua a essere sovrapposto dall'originale mGBA; le scene con dialoghi riconosciuti mantengono la rilocazione pixel-perfect già verificata.

## Test e prove

- **Red-green** ROM-free: il test nativo `tests/test_native_active_border.c` riproduce un collegamento a nord che termina sopra l'area nativa e verifica che nessun pixel del layout/bordo attivo venga cancellato; prima della correzione fallisce, dopo passa. È stato aggiunto anche un caso simmetrico a ovest.
- Il test verifica inoltre la medesima scelta di fonte per terreno e BG1, un nero ROM autentico come colore valido e il secondo collegamento/non-layout come `UNKNOWN_BLACK`. Le due vecchie API producono lo stesso risultato delle uscite corrispondenti della nuova API.
- La suite completa senza ROM dopo le modifiche conta **161/161 PASS** (`local-output/launcher/provenance-final-suite.log`).
- I replay indipendenti mGBA stock/HD nei frame 420, 7000, 7300, 10700, 1600 conservano centro nativo o, quando previsto, le due regioni di dialogo originali. Report `local-output/launcher/provenance-clipped-stock-*.json`.
- Confronto diretto **prima/dopo** sull'intero viewport HD: frame Albanova 7000, Albanova 7300 e Cuordilava 1600 = **0 pixel RGB diversi** sul centro e sulla periferia, dopo la correzione del rettangolo. Questa identità conserva il risultato grafico già osservato senza dipendere da una regola fondata sul nero. `local-output/launcher/provenance-clipped/provenance-clipped-summary.json`.

## Validazione finale del binario installato

Dopo le prove sullo stage, compilata la pipeline autorevole `build-local-mgba.sh` con esito `BUILD_OK` (log `local-output/launcher/provenance-release-build.log`) e installati `local-build/bin/SmeraldoHD_World_HD.exe` / alias `SmeraldoHD_World.exe`, SHA-256 dell'alias **identico** alla build HD installata. Backup ripristinabile del precedente eseguibile in `local-output/launcher/history/SmeraldoHD_World_HD-before-provenance-20261107.exe`.

- **161/161 test PASS** a fine implementazione, log `local-output/launcher/provenance-final-suite.log`.
- **5/5 replay mGBA stock/HD PASS anche sul binario di produzione**, frame 420, 7000, 7300, 10700, 1600: `local-output/launcher/production-provenance-stock-*.json`; dialoghi verificati con regioni separate.
- **Persistenza in-game PASS sulla build installata**: menu originale, file Flash128+RTC, ricaricamento tramite stock indipendente; test `research/verify_hd_save_local.py`, log `local-output/launcher/provenance-release-save-e2e.log`. Seed originale intatto.
- **Temporizzazione Windows reale PASS (Cuordilava, 900 frame)**: `59,730 FPS` medi contro `59,728` teorici, `663.884` campioni audio PCM, `413.781` non nulli, `0` scartati, real-time attivo. Log `local-output/launcher/benchmark-provenance-release.log`. Si tratta di un singolo scenario e non di un benchmark 4K/periferie difficili.
- Confronto HD prima/dopo il fix, **3/3 scene zero pixel RGB differenti sull'intero 960×640**: `local-output/launcher/provenance-clipped/provenance-clipped-summary.json`. Il primo confronto ancora difettoso, conservato per riprodurre la causa, è in `local-output/launcher/provenance-diff/`.
- `git diff --check` e hash ROM ricontrollati prima della consegna; nessun push, ROM o salvataggio sorgente esportato.

## Limiti e rischi ancora aperti

La provenienza ROM-stage deriva dalla geometria verificata, non certifica che tutti i tile grafici esterni siano animati, che gli NPC non istanziati dal gioco siano visibili o che il colore/naturalezza del tileset esteso corrisponda a un inesistente framebuffer stock 960×640. Metatile modificati in RAM, overlay meteo, riflessi, VRAM BG dinamica, finestra di UI non riconosciuta, transizioni non campionate e 518 perimetri ancora non certificati restano problemi distinti.

Questa correzione non modifica ROM, core originale, input, RNG, salvataggi o eventi; non usa asset inventati, non pubblica screenshot e non sincronizza il repository.

## Autorità

- `pret/pokeemerald/src/fieldmap.c`: mappa attiva, buffer GBA finito, coppie di collegamento diretto e bordo di metatile, con precedenza originale.
- `pret/pokeemerald/src/field_camera.c`: livelli e composizione BG della scena.
- `upstream/mgba` tag 0.10.5, commit locale `26b7884`: pixel del framebuffer originale e mGBA emulato indipendente.
- Test `tests/test_native_active_border.c`, `research/local_sdl_parity.py`, log e screenshot privati indicati sopra.

**Esito:** corretto il problema strutturale di selezione dei livelli e di clipping dei collegamenti; NON certificata ancora la visuale allargata su tutte le scene.
