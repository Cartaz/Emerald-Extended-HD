# Lotta Allenatore autentica — Palestra di Cuordilava (11 novembre 2026)

## Requisito e fonte di verità

Certificare almeno un avvio di lotta **contro Allenatore**, distinto dalla lotta selvatica Numel, senza modificare ROM, RAM, flag o salvataggio. Autorità: ROM italiana BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, mGBA stock 0.10.5 indipendente e replay joypad originale. Per logica di riferimento: `pret/pokeemerald/src/battle_setup.c` e `src/field_control_avatar.c`. Nessun contenuto commerciale è stato aggiunto ai sorgenti.

## Diagnosi e scelta

I sei template Allenatore sul Percorso 112 risultano tutti già sconfitti nel save Z08; sul Percorso 111 otto flag non sono impostati, ma alcune zone sono bloccate dall'evento originale di tempesta di sabbia. Un confronto stock/HD autentico dell'evento, frame 5860–6038, passa 90/90, differenze RGB zero (`local-output/qa-video/route111-sandstorm-20261107-verified/report.json`).

L'audit read-only trova **4** trainer template non sconfitti al piano terra Palestra Cuordilava (mappa 4:1) e **4** al seminterrato (4:2). È stato scelto un replay giochabile in palestra, invece di alterare i flag o simulare una lotta via RAM. La presenza dei template non prova da sola la possibilità di lottare.

## Navigazione reale e inizio battaglia

Il replay deriva **da un'unica fonte privata** `Salvataggi_privati/zone-seeds/Z08.numel-battle.txt`, limitata agli input fino al frame 4200. Il generatore semantico `lavaridge_trainer_replay` aggiunge soltanto pressioni joypad GBA verificate.

- Cuordilava esterna (0:12) → Palestra 1F (4:1): **frame 4510**, ingresso ordinario su warp originale a (5,15).
- Palestra 1F → B1F (4:2): **frame 4660**, senza teletrasporto forzato.
- Al piano B1F il giocatore arriva a (13,18), davanti a un Allenatore emerso da sabbia a (13,17); visualizzato dialogo originale «Vedi come divampano le fiamme? Attendo con ardore la mia vittoria!».
- Con A del controller la callback originale cambia dal mondo `0x08085E71` a transizione battaglia `0x08085E65` (campione frame 5420); il bit originale `inBattle` diventa **1 al frame 5580**. Screenshot originali privati in `local-output/route111-authentic-probes/`.
- Mostrato Slugma L.22 contro il Pokémon del salvataggio L.25. Il replay è stato poi proseguito fino al termine effettivo della lotta, come documentato sotto.

## Test originale / HD e copertura

Preset `--preset allenatore-cuordilava` nel registratore `research/qa_capture_video.py`; disponibile anche in `EmeraldHD.exe` (menu **Registra video QA**, voce **Lotta Allenatore: Cuordilava**). Nessun nuovo BAT e nessun replay privato duplicato come file sorgente obbligatorio.

- Report finale `local-output/qa-video/allenatore-cuordilava-integrated-20261111/report.json`; video locale nella stessa cartella.
- **180/180 frame PASS** (5380–5738, passo 2); **87** campioni con battaglia originale attiva; **180** fullscreen GBA nearest-neighbour 4x.
- **Zero** mismatch RGB pre-compressione su 614.400 pixel di ciascun frame FULL; **zero** rientri illeciti in WORLD durante la battaglia; sorgente save non modificata.
- Camera interna non registrata nei 180 campioni; questo test **non certifica** che tutta la periferia estesa della Palestra sia renderizzabile in HD. Lo zoom 4× fallback è fedele ai pixel originali e non va scambiato per mappa estesa.
- Confronto autonomo iniziale `local-output/qa-video/lavaridge-trainer-battle-first-20261111/report.json`; nuovo preset deterministico verificato come identico per gli input del gioco.

## Conclusione autentica della battaglia e ritorno

Il replay completo privato `local-output/route111-authentic-probes/b1_trainer13_fight_finished.txt` prosegue con normali input GBA, senza alterazioni di save o RAM. Il primo Slugma va KO; appare un secondo Slugma L.22. La squadra originale consente il cambio a KFC (Combusken L.25), che conclude la seconda fase con DOPPIOCALCIO. Sono stati verificati screenshot stock del KO di entrambi gli avversari e del dialogo post-partita.

- Lo stato originale `inBattle` torna **0** e `callback2` torna all'overworld `0x08085E71` al **frame 19440**; mappa invariata `4:2`, quindi rientro autentico nella Palestra e non whiteout.
- Video indipendente di chiusura: `local-output/qa-video/lavaridge-trainer-battle-return-20261111/report.json`, **180/180 PASS**, frame 19280–19638, **54 campioni di battaglia** e **zero mismatch RGB**. Rieseguito anche con il nuovo gate `--expect-battle-return` in `local-output/qa-video/lavaridge-trainer-battle-return-gated-20261111/report.json`: **PASS, `battle_return_errors=[]`**, callback e flag verificati. Salvataggio privato invariato.
- Le modalità dei 180 frame di chiusura sono tutte **ORIGINAL_FULLSCREEN** e la camera interna resta **UNVERIFIED**: il rientro nella mappa del gioco è certificato, **non** l'estensione geografica HD del seminterrato. Non interpretare il fallback 4× come WORLD_HD.
- Sono stati inoltre riprodotti due ulteriori allenatori nascosti B1F: in originale appaiono «LAVRAGO, AVVENTURIERO!» presso (4,16) e «UBALDO, BRACIAPELO!» presso (4,18). Video di ingresso stock/HD indipendenti, entrambi **180/180 PASS**, zero mismatch RGB: `local-output/qa-video/lavaridge-trainer-hiker-20261111/report.json` e `local-output/qa-video/lavaridge-trainer-kindler-20261111/report.json`. Entrambi sono **singoli**, non una doppia.

## Diagnosi camera interna non autenticata (11 novembre)

A verifica completata, una **build diagnostica separata** (mai installata come renderer di produzione) ha confrontato la reference statica ROM della palestra con il framebuffer stock indipendente. Nessuna scrittura al core o al save. Tracce e immagini locali in `local-output/indoor-camera-diag/`, comprese `reference-20100.png`, `native-20100.png` e `run2.stderr.log`.

| Frame | Mappa | Campioni RGB corrispondenti | Campioni testati |
|---|---|---:|---:|
| 4704 | 4:2 | 2 | 165 |
| 5004 | 4:2 | 1 | 135 |
| 5304 | 4:2 | 1 | 135 |
| 20100 | 4:2 | 1 | 135 |

**Causa identificata per la discrepanza cromatica:** entrambi gli header ROM BPEI delle mappe `4:1` e `4:2` hanno `weather=6` al byte `MapHeader+0x16` (rispettivamente offset ROM `0x47fa14` e `0x47fa30`). Nel codice originale `WEATHER_FOG_HORIZONTAL=6` e `src/field_weather.c` applica una trasformazione di palette e un effetto di nebbia dinamico. La reference ROM statica ha mattoni e colori saturi; il framebuffer reale presenta tinte chiarissime e foschia. La ricerca RGB esatta non può quindi autenticare la camera in quella scena; la differenza visiva non dimostra da sola che geometria o coordinate siano errate.

**Diagnosi GPU approfondita (seconda sonda isolata, 11 novembre):** al frame **5100** del piano terra `4:1`, oltre al valore meteo ROM già identificato, la lettura *read-only* dei registri PPU di mGBA dà `BLDCNT=0x1E40`, `BLDALPHA=0x080C` e **20 voci OAM marcate semitrasparenti** (non necessariamente tutte visibili). Nella stessa sessione il terreno ricostruito dalla VRAM e dalle palette GBA live è **pixel-identico** alla reference statica del layout (`ImageChops.difference(...).getbbox() is None`), mentre il fotogramma finale stock, dopo la composizione PPU, è coperto di nebbia: all'offset camera ancorato (128,312) sono **0/377 corrispondenze colorate** fra **551 campioni**. Il massimo trovato nella ricognizione grossolana del canvas è appena 2 corrispondenze colorate, insufficiente per registrare una camera. Il falso candidato basato principalmente su nero aveva score 486 e viene rifiutato dall'evidenza cromatica. Tracce e reference private, solo su PC: `local-output/camera-gym-diagnostic/`. Il risultato precisa che in questo frame il disallineamento non si risolve sostituendo soltanto la palette ROM con quella corrente: occorre comporre anche il fog/OBJ originale in modo autenticabile.

**Nuovo replay QA effettivo:** `local-output/qa-video/lavaridge-gym-fog-20261111/report.json`, **180/180 frame PASS**, 4900–5258, mismatch RGB **0**, `original_fullscreen_samples=180`, `camera_unregistered_samples=180`, save Z08 invariato. Protezione ROM-free aggiunta al contratto `tests/test_hd_camera_witness.c`: una scena luminosa con overlay che cambia i pixel sorgente resta `UNVERIFIED` senza una prova RGB reale, proprio come una dissolvenza nera.

Design considerati:
1. Forzare camera dai soli player coordinates o abbassare la soglia di matching: **rifiutato**; il vincolo originale-first non permette di certificare coordinate/pixel senza testimonianza.
2. Ricostruire la presentazione usando palette ed effetti live del core mGBA, mantenendo come sorgente la geometria ROM e richiedendo una successiva prova stock indipendente: **direzione strutturalmente corretta, non ancora implementata**. Finché non autenticata, mantenere `ORIGINAL_FULLSCREEN` 4×; non presentarlo come mappa estesa HD.

Fonti comportamentali: https://github.com/pret/pokeemerald/blob/master/src/field_weather.c , https://github.com/pret/pokeemerald/blob/master/include/constants/weather.h e https://github.com/pret/pokeemerald/blob/master/tools/mapjson/mapjson.cpp . Gli indirizzi e il valore weather sono verificati sulla ROM privata italiana, non trasferiti dal progetto inglese.

## Installazione e regressioni

Il menu video dell'hub contiene ora **14** scenari. Compilazione `-Wall -Wextra -Werror` PASS; `EmeraldHD.exe --self-test` eseguito con `Start-Process -Wait -PassThru`: **exit 0, preflight 8/8 PASS**. Backup precedente in `local-output/launcher/history/EmeraldHD-before-trainer-qa-20261111.exe`.

Suite ROM-free completa: **185 test eseguiti, tutti PASS, 0 skipped** con GCC MinGW configurato nel PATH; output privato `local-output/camera-gym-diagnostic/full-unittest-20261111.log`. L'ulteriore contratto `validate_battle_return` richiede flag originale di lotta osservato, disattivazione successiva e callback overworld realmente ripristinato, senza richiedere WORLD_HD quando la camera indoor non è autenticata. `git diff --check`: PASS. Nessun commit/push né trasferimento di ROM, salvataggi o media privati.

## Aperto

Restano da verificare l'eventuale lotta doppia originale nel percorso successivo della Palestra, gli esiti completi delle altre lotte, le altre cinematiche/eventi e l'estensione degli interni (la camera di Palestra rimane `UNVERIFIED`). Cinque degli otto template iniziali di Palestra rimangono **solo candidati**, non battaglie osservate.
