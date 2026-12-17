# Video QA stock/HD a frame sincronizzati — 7 novembre 2026

## Scopo e principio originale-first

Il registratore `research/qa_capture_video.py` serve ai **test dinamici di transizioni, camera, mappa, UI e rendering**. È un'alternativa riproducibile ai soli screenshot: acquisisce per alcuni secondi due sequenze indipendenti di frame, usando la **ROM BPEI originale** e lo **stesso salvataggio e input GBA** su mGBA stock e sul frontend HD. Il riferimento è la ROM italiana verificata SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, emulata con mGBA 0.10.5.

Le clip MP4 sono destinate a **ispezione umana**, non a confronti esatti dei pixel: l'encoder H.264 è con perdita. Il report confronta **prima della codifica** ogni fotogramma stock 240×160 con la regione centrale HD corrispondente. Quando la UI originale viene ricollocata in basso, confronta separatamente i pixel sopra la finestra e i pixel della finestra nella nuova posizione. I pixel esterni alla viewport GBA stock non hanno un confronto stock diretto; un `PASS` di parità centrale **non certifica** la fedeltà della periferia.

## Design e proprietà

Alternative considerate:
1. Riavviare il gioco per una serie di screenshot singoli: lento, aumenta il numero di processi e non offre evidenza temporale contigua. Respinta.
2. Acquisire lo schermo tramite OBS/desktop: rischia di registrare UI esterne, scaling, input indesiderati e frame persi; non garantisce sincronia esatta. Respinta per QA automatica.
3. **Cattura dai framebuffer dei due emulatori**, con un unico contratto di frame/periodicità e confronto prima di FFmpeg: scelta. Il piccolo `research/qa_frame_capture.h` è riutilizzato dai due frontend, non modifica stato mGBA e scrive esclusivamente file temporanei esclusivi.

Contratto:
- `--qa-record path --qa-start n --qa-every 1..4 --qa-count 1..180` presente sul runner `mgba_local_scout` (240×160 RGBA) e sul viewer HD (960×640 RGBA). Le registrazioni iniziano dopo `core->runFrame`; il viewer HD registra dopo il compositing e prima di SDL.
- La cattura C usa `O_CREAT|O_EXCL`: **non sovrascrive file esistenti**, rifiuta finestre invalide e richiede esattamente il numero di frame richiesto. Non invia input diversi, non edita ROM, eventi, RAM o salvataggi.
- Il Python orchestra in due processi mGBA indipendenti. I buffer temporanei sono eliminati dopo la codifica. Ogni nuova cartella `local-output/qa-video/<preset>-timestamp/` include solo `confronto-stock-HD.mp4`, `report.json`, `stock.log`, `hd.log`. Non caricare questi file in Git/public.
- Video: stock 240×160 ×4 nearest a sinistra, HD 960×640 a destra, testo con numero frame, mappa, stato camera e modalità HD. Circa 3 secondi @29,864 fps (1 frame su 2), H.264 MP4; verificato anche con decodifica FFmpeg. La frequenza deriva dai cicli GBA, non da un generico 30 Hz.
- Nel `report.json`: mismatch RGB per frame, hash SHA-256 dei due frame grezzi, formato UI, periodi di camera non autenticata, cambi di mappa e vista, hash input e seed, controllo che il save non sia mutato, `is_perimeter_fieldwork=false`.
- Encoder: `imageio-ffmpeg==0.8.1` presente nella venv locale, binario FFmpeg incluso. Versione con provenienza PyPI. Pillow usa nearest-neighbour.

## Esecuzione

Da `EmeraldHD.exe`: **Registra video QA** apre un menu nativo con sei scene originali (intro, titolo/menu, primo ingresso, ingresso Centro Pokémon, uscita Centro Pokémon, dialogo Albanova); **Apri ultimo video QA** apre il confronto MP4 recente. Tutti i preset invocano lo stesso orchestratore Python, senza BAT; i replay per le scene di boot e per Albanova sono generati nel buffer temporaneo tramite `research/intro_input.py` oppure un comando START GBA, non riutilizzano un file nascosto potenzialmente obsoleto. Dal terminale locale:

```powershell
.\.venv\Scripts\python.exe research\qa_capture_video.py --preset centro-entrata
.\.venv\Scripts\python.exe research\qa_capture_video.py --preset centro-uscita
.\.venv\Scripts\python.exe research\qa_capture_video.py --preset albanova-dialogo
# Altre scene originali:
.\.venv\Scripts\python.exe research\qa_capture_video.py --start-frame 3400 --seconds 3 --every 2 --script local-output\evidence-113211\replay.txt --save Salvataggi_privati\zone-seeds\Z08.sav
```

Nessun BAT necessario; CLI e GUI non modificano il gioco o il save. Video non sono prove perimetro: sopralluoghi delle 518 mappe richiedono tuttora il protocollo originale.

## Prime prove autentiche eseguite (build QA isolata)

I replay storici sono stati acquisiti da sessione/ROM originali, non ricreati a memoria.

| Clip | Frame originali GBA | Campioni | Parità centro/UI | Camera non registrata | Traccia |
|---|---|---:|---:|---:|---|
| `centro-entrata` | 3390..3568 | 90 | **0 errori** | 47/90 | 3434 fallback; 3480 mappa 4:5; 3528 HD ripristinata |
| `centro-uscita` | 3650..3828 | 90 | **0 errori** | 9/90 | 3720 mappa 0:12/fallback; 3738 HD ripristinata |
| `albanova-dialogo` | 7240..7418 | 90 | **0 errori** | 0/90 | 90/90 con finestra di dialogo originale ricollocata |

Tutte le tre MP4 sono state prodotte con successo (durata ~3 s ciascuna), con `QA_VIDEO_PASS`, decodifica completata; **270 frame** testati in totale senza mismatch nativi nelle rispettive regioni. Le tre cartelle sono dentro `local-output/qa-video/`, con report indipendenti. La prima mostra un fallback prolungato ma corrisponde all'ingresso originale con fade: **47 campioni non registrati non sono 47 bug dimostrati**. Il numero esatto di frame di fallback fra due campioni dipende dalla frequenza di campionamento (ogni 2 frame).

Regressioni senza ROM: `tests/test_qa_capture_header.c`, `tests/test_qa_capture_video.py` verificano allineamento di frame, file esclusivo, rifiuto di opzioni errate, confronto RGB esatto e UI spostata (anche un singolo pixel errato), parsing dei cambi di stato. Dopo l'integrazione del tool, suite totale: **166/166 PASS**.

## Verifica della build di produzione e della GUI

- Build completa con `build-local-mgba.sh`: `BUILD_OK`; `SmeraldoHD_World_HD.exe` e `mgba_local_scout.exe` includono adesso entrambi la cattura QA integrata, senza modificare la normale emulazione se i flag `--qa-*` non sono presenti.
- `EmeraldHD.exe` ricompilato e sostituito dopo backup del precedente; controllo di avvio `--self-test` **8/8 PASS**. I due nuovi pulsanti **Registra video QA** e **Apri ultimo video QA** sono esposti correttamente nell'albero Accessibility della GUI Windows.
- Prova end-to-end **direttamente dalla GUI**: ingresso nel Centro Pokémon, processi stock e HD di produzione, generazione video, report con parità nativa **90/90 frame PASS**; stato visualizzato `video-enter terminato: PASS (exit 0)`.
- Pulsante **Apri ultimo video QA** verificato: apre `confronto-stock-HD.mp4` in MPC-HC su Windows. Visione del filmato confermata: originale ingrandito a sinistra, mappa HD con stanza interna autentica 14×9 metatile e nero fuori mappa a destra; nessun desktop viene registrato.
- Suite ROM-free completa dopo aggiunta dei cinque test QA: **166/166 PASS**. Log `local-output/launcher/video-qa-full-suite.log`. Le evidenze della build e della GUI sono conservate in `local-output/launcher/qa-video-release-build.log` e `video-enter.log`; non è stata avviata alcuna GitHub Action.
- L'originale `EmeraldHD.exe` e il motore HD precedente hanno copie di backup locali in `local-output/launcher/history/`.

## Correzione di validazione successiva (F03/F05)

Il QA ora segnala come fallimento anche `premature_hd_reveal_during_black_frame`: **se il framebuffer mGBA originale è interamente nero e la periferia HD è colorata, il report è `MISMATCH` anche quando i 38.400 pixel del centro coincidono**. Questa condizione non pretende una corrispondenza pixel-per-pixel fuori dalla finestra originale, ma protegge un'invariante di fade reale. Test red/green verificato sul replay d'uscita: vecchio motore **35 frame falliti**, nuovo **0**. Dettagli `docs/HD_RUNTIME_BRIDGE_F03_F05_2026_11_07.md`. La suite automatica complessiva è ora **168/168 PASS**.

## Limiti e attività successive

- Il tool mostra quando la visuale HD si disattiva, ma **non può per sé distinguere un fade originale da un difetto di registrazione della camera**; questa classificazione richiede revisione visiva/semantica dei frame, confronto a livello di stato originale e scenari aggiuntivi.
- Non valida NPC despawnati, VRAM dinamica esterna, weather, palette speciali o frame periferici senza fonte verificata. Mantiene i problemi dell'audit F03/F05/F06/F07 aperti finché la prova non li risolve.
- Non cattura l'audio dei video; l'audio GBA è verificato separatamente. Non acquisisce il desktop, non gira in background/monitoraggio automatico, non pubblica asset commerciali.
- Il limite per clip è 180 frame memorizzati temporaneamente (~6 s a 30 fps) per contenere memoria/archiviazione. Per eventi più lunghi scegliere la finestra rilevante, senza inferire frame non registrati.

## Fonti

- ROM italiana BPEI originale, replay privato 119 input e report `docs/VIDEO_113211_EXACT_LIVE_REPLAY_2026_11_07.md`.
- `pret/pokeemerald` `src/field_camera.c`, `src/overworld.c`, `src/fieldmap.c`; mGBA stock 0.10.5.
- FFmpeg rawvideo: https://ffmpeg.org/ffmpeg-formats.html ; imageio-ffmpeg: https://github.com/imageio/imageio-ffmpeg ; release pinned: https://pypi.org/project/imageio-ffmpeg/ .
