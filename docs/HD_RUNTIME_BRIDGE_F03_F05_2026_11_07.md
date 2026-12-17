# Runtime map/camera F03-F05 — verify original-first

**Data:** 7 novembre 2026 · **Progetto locale:** Emerald HD · **ROM:** originale italiana BPEI 16 MiB, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4` · **mGBA:** stock 0.10.5.

## Causa e contratto

Prima del refactor il viewer gestiva direttamente `map_index`, `registered`, posizione della camera, bias indoor, dimensioni e buffer della mappa di riferimento, punteggio e contatori; il `MapHeader` veniva sondato ogni 30 frame, con un'altra frequenza per il confronto framebuffer. Una mappa del SaveBlock1 diversa da quella selezionata poteva rimanere visibile fino alla successiva scansione. I log/video non classificavano le dissolvenze separatamente da un mancato riconoscimento.

La responsabilità ora appartiene a `research/hd_runtime_registration.h` (`SmHdRuntimeView`): una sorgente di verità per la mappa, la reference RGB, camera e validità. Il renderer consulta solo la vista autenticata e mantiene separatamente la cache della presentazione, senza scrivere memoria emulata, eventi, ROM o SRAM. La scelta è originale-first:

1. La mappa candidata deve essere compatibile con il `MapHeader` ROM riconosciuto in RAM e con il puntatore SaveBlock1 autenticato (quando valido).
2. Quando SaveBlock1 segnala un'altra mappa, **la vecchia camera è invalidata nello stesso frame**. Per abbreviare il ritardo, la scansione del header accelera da ogni 30 a ogni 3 frame mentre c'è disaccordo; prima del primo riconoscimento si riprova ogni 6 frame; fuori dalle transizioni resta ogni 30 frame.
3. Anche una mappa identificata correttamente non viene mostrata finché `locate` o il fallback SaveBlock1 più screenshot non autenticano la camera sui veri pixel mGBA.
4. **Verifica informativa contro i fade:** `research/hd_camera_witness.h` richiede almeno 24 campioni RGB esattamente uguali e non neri sul riferimento ROM (ogni 8px nella scena GBA) e almeno il 20% dei campioni colorati presenti nella reference. I molti pixel neri di un bordo indoor non possono più autorizzare la comparsa dell'interno HD su un framebuffer originale completamente nero. Una stanza quasi interamente scura potrà rimanere non registrata: è preferibile a inventare grafica.
5. Un riferimento ROM non allocabile o non decodificabile causa fail-closed e terminazione con exit non zero; nessun vecchio buffer viene usato come mappa alternativa.

L'API è limitata a `sm_hd_runtime_init/tick/visible/camera/destroy`; il matcher originale `locate` e la lettura SaveBlock1 vengono riutilizzati. La scelta di mappe, bias indoor, risoluzione della reference e timeout è centralizzata; il rendering conserva i pixel mGBA nativi al centro.

## Difetto reale trovato dai video, corretto prima della release

Prima del controllo cromatico, il nuovo scanner anticipava la mappa indoor (4:5) dal frame **3480 al frame 3468** e mostrava la stanza al frame 3468 mentre stock mGBA era **completamente nero** durante la dissolvenza. Un confronto pixel-perfect limitato al centro GBA continuava a segnare PASS, pur essendo visibile una regressione nella periferia. Un contatto visivo prima/dopo è salvato in `local-output/launcher/runtime-visual-review/camera-transition-before-after.png` (solo locale).

Dopo la correzione:

| Evento | Versione precedente | Prima ottimizzazione ERRATA | Versione corretta |
|---|---:|---:|---:|
| Ingresso Centro Pokémon: nuova mappa riconosciuta | 3480 | 3468 | **3468** |
| Ingresso: estensione HD mostrata | 3528 | 3468 (prematura) | **3528** |
| Ingresso: campioni con camera non registrata (su 90, ogni 2 frame) | 47 | 17 | **47** |
| Uscita Centro Pokémon: estensione HD ripristinata | 3738 | — | **3738** |
| Uscita: inizio fallback durante il fade | 3720 (tardivo) | — | **3631** |
| Uscita: nuova mappa riconosciuta | 3720 | — | **3696** |

Nota: i campioni non registrati includono lo stato originale di fade; non sono errori di rendering per definizione. Il maggior numero di campioni senza camera durante l'uscita è una **correzione della fedeltà**: evita che la stanza rimanga colorata durante la dissolvenza. I video con mappa luminosa prematura non sono stati promossi.

## Nuova condizione obbligatoria per i video automatici

`research/qa_capture_video.py` ora controlla, per ogni frame grezzo prima della codifica, anche `premature_hd_reveal_during_black_frame`: quando lo stock è completamente nero ma la regione esterna HD contiene colori, il test segnala **MISMATCH** anziché falsamente PASS. In `report.json` sono esposti `stock_frame_fully_black` e `black_frame_premature_reveal_frames`. Il test non inventa transizioni o metriche per i pixel offscreen altrimenti non confrontabili.

La protezione viene verificata in `tests/test_hd_camera_witness.c` e `tests/test_hd_camera_witness.py`, con un frame tutto nero e una reference ROM piena di bordi neri: il riconoscimento deve fallire anche se il vecchio matcher conta molte corrispondenze nero/nero. È previsto inoltre il caso positivo quando i colori originali ricompaiono.

## Validazione

- **168/168 test unitari ROM-free PASS** (`local-output/launcher/f03-f05-unit-suite.log`).
- **Cinque replay stock/HD su build QA** (frame 420, 7000, 7300, 10700, 1600) con le medesime garanzie di parità già previste, inclusa la rilocazione esatta del dialogo: `local-output/launcher/runtime-view-stage-stock-*.json`.
- **Video sincronizzati per ingresso/uscita e dialogo di Albanova**: 90 frame ciascuno, zero mismatch RGB nativi, zero `black_frame_premature_reveal_frames`. Report locali in `local-output/qa-video/`, rispettivamente `centro-entrata-20261107-152540-747012`, `centro-uscita-20261107-152633-617593`, `albanova-dialogo-20261107-152934-477459`.
- **Salvataggio autentico Flash128+RTC e riapertura stock indipendente PASS**, `local-output/launcher/runtime-view-save-e2e.log`.
- **900 frame realtime con audio:** 59,728 FPS medi target 59,728; campioni PCM 663.884, di cui 413.781 non silenziosi, drop 0. Evidenza `local-output/launcher/runtime-view-fps-900.log`.
- **Compilazione release completata** dalla pipeline autorevole `build-local-mgba.sh`, log `local-output/launcher/runtime-view-release-build.log`. La build precedente è conservata in `local-output/launcher/history/SmeraldoHD_World_HD-before-runtime-view-20261107.exe`.
- ROM sorgente intatta; nessun file di gioco pubblico, nessun commit/push.

## Verifica red/green sulla dissolvenza (prova reale, non sintetica)

L'ultima versione del QA controlla, prima di codificare l'MP4, che un framebuffer stock 240×160 **interamente nero** non sia accompagnato da pixel colorati **fuori** dal riquadro nativo HD. Ho riprodotto lo stesso replay 3650..3828 dell'uscita sul vecchio eseguibile `SmeraldoHD_Clip_QA.exe` e sulla nuova build di produzione. **Vecchio: 35/90 frame con rivelazione prematura, QA_VIDEO_MISMATCH exit 1 pur con 0 mismatch RGB centrali. Nuovo: 0/90 frame con rivelazione prematura, QA_VIDEO_PASS exit 0.** La prova negativa e il relativo video sono stati spostati in `local-output/launcher/negative-control/centro-uscita-old-runtime-20261107/` per non farli apparire come l'ultimo video valido dal launcher.

## Verifiche sul binario release (distinte dalla build QA)

- Compilazione completa autorevole: **PASS**, `local-output/launcher/runtime-view-release-build.log`, nuovo `SmeraldoHD_World_HD.exe` + alias identico `SmeraldoHD_World.exe`; backup precedente intatto.
- Tre video QA realmente eseguiti sul binario release: **270 frame campionati, 0 mismatch nativi e 0 reveal durante framebuffer nero**, `centro-entrata-20261107-153333-281068`, `centro-uscita-20261107-153338-460635`, `albanova-dialogo-20261107-153511-456991` in `local-output/qa-video/`.
- **Cinque scene stock/HD PASS anche sulla release**: frame 420/7000/7300/10700/1600, log `local-output/launcher/runtime-view-release-stock-*.json`. Nei dialoghi il centro per definizione non è interamente identico perché la finestra viene ricollocata, ma le regioni native sopra il dialogo e la finestra inferiore sono esattamente uguali a stock.
- **Salvataggio autentico Flash128+RTC e ricaricamento con un'istanza indipendente di mGBA stock PASS sulla release**, log `local-output/launcher/runtime-view-release-save-e2e.log`. La ROM e il seed sorgenti non vengono modificati.

## Limiti e prossima priorità

Non si dichiara F03/F05 concluso per tutta Hoenn. Resta da verificare su scene estese: interni molto scuri con pochi campioni informativi, teletrasporti, transizioni in combattimento, overlay speciali, modifica dinamica di metatile/VRAM, callback delle mappe e correttezza dei 518 perimetri non ancora percorsi. Il modello è volutamente fail-closed quando mancano prove. OAM, NPC offscreen e effetti restano F06/F07. Per i prossimi test video registrare clip autentiche mirate all'evento e mantenere il rapporto RGB separato dall'MP4 compresso.

**Fonti di verità:** `research/active_map_probe.h`, `research/fieldwork_autopilot.h` (`sm_auto_pos`), `upstream/mgba` 0.10.5, `pret/pokeemerald/src/fieldmap.c`, `src/overworld.c`, screenshot e video privati indicati sopra.
