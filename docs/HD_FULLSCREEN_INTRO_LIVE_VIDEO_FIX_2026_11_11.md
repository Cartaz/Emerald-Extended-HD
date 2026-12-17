# Intro e titolo rimpiccioliti nella sessione reale — correzione 11/11/2026

## Evidenza e riproduzione originale

Segnalazione: registrazione privata su PC `Registrazione dello schermo 2026-11-11 213639.mp4` (21,33 s, 1450×1022, H.264, 30 fps), riproduzione locale read-only. Il viewer Smeraldo HD mostra il copyright, il logo Game Freak, la schermata iniziale e la prima apertura della partita in un piccolo centro 240×160 con gran parte del 960×640 nera, invece dell'originale esteso 4×.

**Causa osservata nel log autentico**, `local-output/last-live-session.log` (sessione Windows `--save-session Ricerca.sav`): al frame **214** `HD_PRESENTATION_CHANGE from=2 to=0 map=78`. Il witness originale dichiara `callback2=0x0816c859`, `field_cb=0`, `field_player=1`. La RAM può conservare un ObjectEvent dall'ultimo mondo anche durante l'introduzione. Il selettore entrava in `SM_SCENE_NATIVE` solo in base a quel player e a un frame uniforme, nonostante il callback NON appartenesse al mondo di gioco. I pixel centrali rimanevano corretti, quindi il QA precedente segnalava falsamente PASS.

Riproduzione indipendente: ROM BPEI SHA-1 verificata, salvataggio read-only `Salvataggi_privati/zone-seeds/Z08.sav`, mGBA stock separato. Nel periodo **190–548**, la vecchia build produce **168 campioni NATIVE** e 12 FULL, zero mismatch del solo centro. Report: `local-output/video-review-20261111/baseline-intro/report.json`.

## Design

Alternative confrontate:

1. Forzare la scalatura SDL o ridisegnare in 4× qualunque frame: risolverebbe solo il sintomo e altererebbe le transizioni genuine `WORLD`/fade, accoppiando SDL alla semantica del gameplay.
2. Correggere nel proprietario `SmScenePresentation` la condizione per il **primo** passaggio a `NATIVE`: richiedere **sia** ObjectEvent autentico **sia** callback originale `overworld`, prima di usare un fade uniforme. Nessuna nuova modalità, stato o configurazione; la decisione rimane nel selettore scene.

Scelta: **2**. Patch mirata in `research/native/hd_scene_presentation.h`: `original_overworld_cb && authenticated_player_object`. Il mondo viene mostrato come `WORLD` solo se la camera è autenticata; le scene fisse mantengono il nearest-neighbour 4× da framebuffer stock.

## Test e risultati

- `tests/test_hd_scene_presentation.c`: regressione sintetica con `field_player=1`, `field_cb=0`, fade uniforme: **la versione originale falliva**, quella corretta passa. Verificato anche fade autentico con `field_cb=1` → `NATIVE`.
- `research/qa_capture_video.py`: il preset **intro** usa il vero Flash128 Z08 read-only ed esige ora `SM_SCENE_FULL` per tutti i campioni; un confronto del solo centro non è più sufficiente.
- Versione vecchia: `local-output/video-review-20261111/old-intro-with-save-gated/report.json`, **QA_VIDEO_MISMATCH** (codice 1).
- Versione nuova: `local-output/video-review-20261111/fixed-intro-with-save-gated/report.json`, **90/90 PASS**, mismatch RGB=0, fullscreen 4×.
- Intervallo più ampio: `fixed-intro-190` **180/180 FULL**, mentre il riferimento precedente ne aveva solo 12. `fixed-title-to-world-900` **180/180 PASS**, `FULL → NATIVE` al frame 952 (fade autentico) e `NATIVE → WORLD` al frame 1002 (camera autentica).
- Regressioni: `fixed-regression-trainer` **180/180 PASS**; `fixed-regression-bag-return` **180/180 PASS**, zero mismatch RGB.
- Suite ROM-free: **186 test eseguiti, OK** (registrazione `local-output/video-review-20261111/unittest-full.log`).
- `git diff --check`: PASS; ROM originale e seed di ricerca utilizzati esclusivamente in lettura.

## Installazione e transizione del processo

Build isolata `SmeraldoHD_World_FULLSCREEN_CANDIDATE.exe`, compilata con GCC `-Wall -Wextra -Werror`, verificata su mGBA indipendente. Installato il binario in **entrambi** i percorsi autorevoli:
- `local-build/bin/SmeraldoHD_World_HD.exe`
- `local-build/bin/SmeraldoHD_World.exe`

SHA-256 nuova build (entrambi): `2967631e85a7b4f17c61ad404eac8eec41ecaca649441046fd62dde21ccb06dc`. SHA-256 binario precedente `ca2bdb0a33845cb1b063c744a0cc7c2663c07b795725daba1059c235be2a387d`, copia preservata in `local-output/video-review-20261111/SmeraldoHD_World_HD-before-intro-fix.exe`. Il **binario installato** ha superato il preset intro 90/90 nel report `installed-intro-qa`.

**Importante:** il processo aperto prima dell'installazione (PID 13656) è rimasto in esecuzione per non interrompere né modificare la partita; il codice nella sua memoria rimane quello precedente. La nuova versione entra in uso al prossimo avvio tramite `EmeraldHD.exe`. Non terminare il processo per il solo deploy senza autorizzazione, per evitare perdita di progressi non salvati.

## Estensione della verifica: avvio completo e secondo controllo di sicurezza

Una seconda analisi ha coperto **720 campioni** consecutivi in **24,1 secondi emulati** (frame 190–1628, passo 2), tramite quattro catture indipendenti in mGBA stock e nello stesso renderer HD installato. Replay originale Z08 e salvataggio privato utilizzati in sola lettura. Risultato: **720/720 campioni PASS, zero differenze RGB**. Il confronto visivo continuo, ricomposto senza modificare la grafica del gioco, è in `local-output/video-review-20261111/avvio_fullscreen_verificato_24s.mp4`; hash e audit in `release_startup_timeline.json`. Il video ha due colonne: originale GBA a 4× e output HD reale; non certifica la periferia geografica oltre la visuale GBA.

La timeline verifica **406 frame FULL, 56 NATIVE e 258 WORLD**. L'intro mantiene 381 campioni FULL prima del vero callback campo; transizioni: frame 952 `FULL→NATIVE` durante fade, 1002 `NATIVE→WORLD`, 1268 `WORLD→NATIVE` durante warp, 1282 `NATIVE→FULL` con frame uniformi, 1332 `FULL→NATIVE` nella riemersione, 1380 `NATIVE→WORLD` su camera verificata. Nessun `NATIVE` prematuro durante callback introduttivi.

**Ulteriore difesa strutturale:** `SmScenePresentation` ora impedisce l'entrata nel **primo** WORLD anche quando il camera matcher sembra aver trovato un'immagine, se il callback originale non è ancora quello dell'overworld. Dopo il primo WORLD, rimangono le regole esistenti per cambi di mappa e battaglia; nessun nuovo flag o timer. Contratto protetto in `tests/test_hd_scene_presentation.c`.

**Falso positivo del QA eliminato:** `detect_first_world_scale_leaks` verificava un ObjectEvent attivo ma non il callback originale; sull'intro autentica segnalava erroneamente un frame FULL come errore. Ora richiede entrambi e il preset `primo-ingresso` non può passare se manca un WORLD con callback originale e camera verificata. I test sintetici sono in `tests/test_qa_capture_video.py`. Il preset `intro` ora verifica 180 campioni (frame 190–548) con salvataggio Flash128 autentico, non soltanto 90 campioni.

La seconda build rilasciata è installata nei due binari canonici con SHA-256 `d5e8db510fcc5fab503cc6b5566ed9e262277e536fc637922003a7308d294cec`, backup precedente disponibile in `local-output/video-review-20261111/SmeraldoHD_World_HD-before-firstworld-guard.exe`. La sessione attiva, già avviata, **non è stata terminata**: caricherà il nuovo codice soltanto al prossimo avvio.

## Limiti

Questa correzione è del **passaggio intro/titolo → esplorazione** e del viewport di scene fisse. Non autentica la camera di tutti gli interni (es. Palestra Cuordilava con fog, che conserva fallback FULL 4×), né certifica lo svolgimento completo delle altre cinematiche. Gli asset originali e gli stati di gameplay restano sotto autorità mGBA stock. Nessun contenuto ROM, save o video privato è incluso nel repository.
