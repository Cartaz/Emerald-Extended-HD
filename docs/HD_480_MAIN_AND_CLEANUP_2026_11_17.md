# Emerald HD — modalità principale 480×320 e pulizia
17 novembre 2026.

> **Rapporto storico della migrazione:** i difetti dei bordi e del dialogo citati sotto sono quelli osservati **prima** del lavoro successivo dello stesso giorno. Per correzioni, prove e limiti aggiornati leggere [HD_RENDER_CORRECTIONS_2026_11_17.md](HD_RENDER_CORRECTIONS_2026_11_17.md). Il presente rapporto mantiene intatte le evidenze del test iniziale.

## Risultato installato

Avvio: **C:\Giochi\Sviluppo\Emerald HD\EmeraldHD.exe**.
I pulsanti Gioca HD avviano ora il renderer geografico 480×320 in fullscreen proporzionale.
Esc chiude il gioco; F11 alterna finestra e fullscreen. ROM, salvataggi e core di gioco non sono stati modificati per ottenere la nuova visuale.

Sul monitor 3840×2160 sono stati osservati e misurati:
- viewport geografica reale 480×320;
- scala X=6,75 e Y=6,75;
- immagine 3240×2160, con bounds fisici [300, 0, 3540, 2160];
- 300 pixel neri per lato, nessuna banda sopra o sotto;
- nearest-neighbor, senza interpolazione né deformazione.

La PNG consegnata è una cattura lossless della finestra reale, non una ricostruzione.
Il video è una cattura effettiva 4K di 13 secondi, con movimento e cambio mappa in entrambe le direzioni. Il video H.264 è lossy; non è l'autorità per i confronti RGB esatti.

## Scelte architetturali

Confrontate due soluzioni di presentazione:
1. forzare numericamente 6,75×: corretto soltanto per questo display, con ulteriori casi speciali in finestra;
2. mantenere la risoluzione logica 480×320 e lasciare a SDL lo scaling proporzionale al display, disabilitando soltanto il vincolo intero: soluzione adottata.

La seconda produce automaticamente 6,75× sul 4K e conserva il rapporto 3:2 sugli altri display.
La risoluzione geografica non varia con la dimensione della finestra: cambiano soltanto le dimensioni fisiche dei pixel.

Il proprietario delle dimensioni è research/native/hd_viewport.h. Gli strumenti Python leggono lo stesso contratto tramite research/viewport.py. Le dimensioni dei buffer, i crop nativi e i video QA non hanno più un default 960 separato.

Il codice utile del vecchio prototipo è stato separato in hd_framebuffer.h; il vecchio main headless e il frontend SDL iniziale sono stati eliminati. Rimane un solo frontend mantenuto, mgba_sdl_world.c, e una sola pipeline build-local-mgba.sh. L'alias SmeraldoHD_World.exe è identico al binario principale 480, necessario ai controller esistenti: non è un secondo renderer.

Le scene fisse usano i pixel GBA replicati 2× nella viewport logica e ingranditi poi con lo stesso scaling del mondo. Sul 4K corrispondono complessivamente a 13,5× dell'immagine originale, mantenendo la presentazione a tutta altezza.

## Snellimento eseguito

Rimossi complessivamente **531 file/artefatti**, con riduzione netta contabilizzata di **656.037.439 byte**, circa **656 MB / 626 MiB**.

Eliminati:
- HD_prototipo, HD_compilato_locale e il vecchio build cache duplicato;
- frontend SDL iniziale e main headless superati, conservandone soltanto il codice condiviso necessario;
- le molte build di staging 960 e le copie QA superate;
- il launcher separato EmeraldHD_480x320_Test.exe e il suo sorgente;
- i tre script monouso della prova comparativa, sostituiti dagli strumenti QA correnti;
- i video comparativi lossy ormai superati e le copie di build temporanee.

**210 file diagnostici**, 568.573.345 byte complessivi, sono conservati senza perdita in legacy-diagnostics-960.zip, 8.643.068 byte. Il contenuto ZIP è stato verificato prima di rimuovere le copie sparse. I percorsi e gli hash originali sono elencati nel manifest archived-diagnostics.json.

Non rimossi: mGBA stock, sorgenti upstream e build condivisa del core, .venv, ROM, salvataggi, documentazione storica e prove dei sopralluoghi.

## Che cosa resta del 960 e perché

Resta un solo eseguibile **SmeraldoHD_960_Reference.exe**, escluso dall'hub e dai target di compilazione normali.
È fissato dai sorgenti precedenti alla migrazione e supporta la cattura dello stadio terreno: serve a confrontare il difetto dei bordi, ancora aperto.

Il riferimento è stato eseguito realmente: tre frame intorno alla transizione riproducono il problema precedente, senza differenze dei layout confrontabili. Non è una copia conservata senza verificarne l'utilità.

Gli importatori leggono ancora le immagini storiche 960×640 oltre a quelle nuove 480×320. Questo è supporto al formato delle prove, non una modalità di gioco. I test con buffer grandi rimasti proteggono i limiti dei decoder e dei collegamenti.

## Validazione

| Controllo | Risultato |
|---|---|
| Build Windows con -Wall -Wextra -Werror | PASS |
| Ricompilazione canonica dopo la rimozione dei prototipi | PASS |
| Preflight del launcher installato | 8/8 PASS |
| Cattura fisica 4K e bounds 3240×2160 | PASS |
| Video reale, uscita del gioco e decodifica | PASS |
| Intro, 180 frame stock/HD | PASS, zero mismatch RGB |
| Ingresso edificio, 90 frame | PASS, zero mismatch RGB |
| Ritorno dalla Borsa, 180 frame | PASS, zero mismatch RGB |
| Lotta Numel, 180 frame | PASS, zero mismatch RGB |
| NPC reale fuori GBA ad Albanova | PASS circoscritto, 218 pixel extra |
| Build canonica, Albanova frame 7000 | PASS, 0/38.400 differenze RGB |
| Importazione di prove nuove 480 e storiche 960 | PASS |
| Suite finale senza ROM | 196 test: 195 PASS, 1 ERROR preesistente |
| Sintassi Python e probe C modificati | PASS |
| git diff --check | PASS |
| Hash di ROM e salvataggi protetti | 9/9 invariati |

L'errore di suite è test_detect_and_bottom_anchor_real_pixels: il riconoscimento di una palette alternativa del dialogo, già fallito prima della migrazione. Il test non è stato eliminato o indebolito per ottenere un esito verde.

I confronti avvengono prima della compressione, su processi mGBA indipendenti con input e seed uguali. Il centro nativo o la finestra originale ricollocata vengono confrontati secondo la scena; le scene fisse confrontano tutti i 153.600 pixel logici.

Il calcolo geometrico statico è ora parametrizzato dalla viewport 480: 518 mappe e 315.712 centri statici. Non sono 518 sopralluoghi certificati. Il conteggio di celle non risolte dell'inviluppo principale passa a 28.972 perché cambia l'area da esaminare, non perché sia stato inventato terreno.

I file dei workflow e gli hook Linux sono stati allineati ai sorgenti mantenuti, ma non sono stati eseguiti job remoti o una compilazione Linux in questa sessione.

## Limiti ancora aperti

**Alta priorità — continuità periferica.** Il torture test corrente su 180 frame resta FAIL: al passaggio Cuordilava → Percorso 112, 5.440 pixel di bordo diventano UNKNOWN_BLACK. I 105.280 pixel di layout confrontabili rimangono identici; la camera trasformata mantiene lo stesso riferimento geografico.

Il riferimento 960 riproduce lo stesso tipo di problema con 107.520 pixel di bordo persi e 48.384 guadagnati. La causa resta il dominio finito del bordo legato alla mappa attiva, non una deformazione dovuta allo scaling. Non sono stati introdotti riempimenti, cache di vecchi pixel o modifiche della RAM per nasconderlo.

**Bassa priorità — dialogo alternativo.** La relativa ricollocazione non supera ancora il test preesistente.

NPC non istanziati dal gioco, riflessi, meteo, animazioni e coperture periferiche non sono certificati universalmente. Non vengono creati ObjectEvent per riempire la visuale. Non dichiarare questa migrazione una certificazione di fedeltà completa o di tutti i perimetri di Hoenn.

## Evidenze e fonti

Directory completa: local-output/migration-480-main-20261117.
- fullscreen-report.json, PNG e video: misure effettive di presentazione;
- qa-intro, qa-centro, qa-borsa, qa-lotta: report e log stock/HD;
- qa-transition/report.json e qa-reference-960/report.json: confronto geografico;
- canonical-parity-7000.json: prova del binario ricompilato dopo la pulizia;
- cleanup-result.json: elenco delle rimozioni e conteggi;
- archived-diagnostics.json: manifest dei dati compressi;
- protected-hashes-result.json: integrità dei dati originali;
- tests-final.log: esito completo della suite.

Riferimenti primari: [SDL logical size](https://wiki.libsdl.org/SDL2/SDL_RenderSetLogicalSize), [vincolo di scaling intero](https://wiki.libsdl.org/SDL2/SDL_RenderSetIntegerScale), [nearest-neighbor](https://wiki.libsdl.org/SDL2/SDL_HINT_RENDER_SCALE_QUALITY), [FFmpeg gdigrab](https://ffmpeg.org/ffmpeg-devices.html#gdigrab). La fonte di comportamento rimane la ROM personale BPEI in mGBA stock 0.10.5.

README_LOCALE.md e AGENTS.md sono stati aggiornati alla modalità corrente. I report storici non sono stati riscritti. Nessun commit/push, workflow remoto o caricamento di ROM e salvataggi è stato eseguito.
