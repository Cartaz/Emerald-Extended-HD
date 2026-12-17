# Scene originali a tutto schermo — intro, titolo, menu, lotte e cinematiche (7 novembre 2026)

## Obiettivo e limite di fedeltà

Non lasciare le scene GBA a inquadratura fissa relegate al piccolo riquadro centrale della finestra HD 960×640. **Tutti i pixel delle scene originali sono ingranditi esattamente 4× con nearest-neighbour**; non si ritagliano UI, animazioni o sprite e non si introducono asset o fondali inventati. Le scene di esplorazione già autenticate continuano invece ad usare la vera geometria ROM estesa, le connessioni dirette e i livelli/NPC verificati.

La ROM italiana BPEI originale dell'utente (SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`) emulata da mGBA stock 0.10.5 rimane l'autorità. Il materiale originale a inquadratura fissa è 240×160. A 4× occupa 960×640, ossia **614.400 pixel di presentazione, ciascuno derivato esattamente da uno dei 38.400 pixel GBA**. Sul monitor 4K, SDL conserva scaling intero e rapporto 3:2: per un monitor 16:9 sono previsti margini esterni per non distorcere o tagliare l'immagine. `F11` commuta il vero fullscreen desktop.

## Design comparato

1. **Inventare estensioni panoramiche di intro, fondali di lotta e cinematiche**: impossibile rivendicare provenienza originale; viola AGENTS.md. Rifiutato.
2. **Scalare 4× ogni volta che la camera HD perde il lock**: tutte le scene fisse riempiono la visuale, ma ingrandisce improvvisamente una mappa ancora visibile durante warp e fade. Rifiutato.
3. **Router di presentazione 4× + salvaguardia delle transizioni originali**: scelto. È una trasformazione grafica deterministica, senza nuovi pixel semantici, e mantiene la visuale world estesa solamente quando camera/map sono autenticate. L'assenza di lock temporanea durante un warp non abilita automaticamente lo zoom dell'overworld.

## Contratto implementato

File: `research/native/hd_scene_presentation.h` e integrazione in `research/mgba_sdl_world.c`. Un solo proprietario decide la rappresentazione del frame dopo `core->runFrame()`, senza cambiare il framebuffer, input, tempo, audio o memoria del gioco:

- `WORLD_HD`: vista mappa ROM autentica estesa, solo quando `SmHdRuntimeView` verifica mappa e camera su pixel originali; le finestre di dialogo restano trattate dal sistema HD già testato.
- `NATIVE_CENTER`: originale GBA 240×160 al centro con nero esterno durante warp non ancora autenticati o con F1 (override manuale); nessuna decorazione sintetica.
- `ORIGINAL_FULLSCREEN`: framebuffer mGBA 240×160 riprodotto come **4×4 pixel identici per ogni pixel nativo**. Vale automaticamente per intro, titolo, menu iniziale e tutte le altre scene fisse che non forniscono camera/world HD verificata (incluse le lotte quando il callback originale sostituisce la vista di esplorazione). Non richiede il riconoscimento di sprite o fondali specifici.

Transizioni: la prima scena prima del mondo usa subito lo schermo intero. Dopo una mappa registrata, quando il lock cade, si mantiene il centro originale finché arriva un **frame uniforme autentico** (nero/bianco/tinta piena di una dissolvenza) oppure dopo 45 frame senza mondo verificato per menu/lotti senza fade. Se cambia `MapHeader` prima del nuovo lock, il contenuto resta `NATIVE_CENTER` fino al ripristino della mappa o a timeout prudenziale di 120 frame. La mappa HD riprende soltanto quando il bridge autentica i pixel della nuova camera. Il routing non aggiunge frame, zoom interpolati o animazioni di transizione non originali.

Il codice di copia fissa esplicitamente alpha 255, replica RGB alla stessa posizione 4× in entrambi gli assi e non usa filtri antialias o interpolazione: è indipendente dal backend SDL. Il comando `F1` resta un override di verifica della visuale originale senza estensione.

## Test e prove già eseguite sulla build stage

- **Test ROM-free `tests/test_hd_scene_presentation.c` e `.py`**: controllo RGB dei 614.400 pixel, input originale immutato, alpha dei pixel generati, blocco dei mode-switch prima di un fade, cambio MapHeader, ritorno alla camera autenticata, override F1 e fallback per scene fisse senza fade. QA Python esteso: controlla un singolo pixel sbagliato anche sul bordo del 960×640, vieta i dialoghi HD spostati nelle scene fisse.
- **Test QA video `research/qa_capture_video.py`** ora classifica per frame `presentation_mode`, confronta tutte le posizioni della vista 4× con il framebuffer originale prima della compressione MP4 e conserva `original_fullscreen_samples`, `presentation_changes`. Nei warp autenticati tra due mappe, fallisce se la modalità FULL appare su un frame originale non uniforme (`map_warp_scale_leak_frames`).
- **Intro originale frame 240..418:** 90/90 frame fullscreen, **0/614.400 differenze RGB per frame** e nessun frame di periferia colorata sul nero. Video privato `local-output/qa-video/intro-20261107-160325-864769/`.
- **Titolo originale frame 4000..4178 e 5500..5678:** 90/90 frame fullscreen in ciascuna clip, **zero differenze RGB**. Immagine del logo originale verificata con screenshot tecnico privato in `local-output/launcher/fullscene-review/scene4000.png`.
- **Menu iniziale originale (START autentico al frame 5600):** menu italiano `NUOVO GIOCO / OPZIONI`, frame 5700..5878, 90/90 FULL e zero differenze RGB; clip `local-output/qa-video/custom-20261107-155925-313302/`. Screenshot tecnico `local-output/launcher/fullscene-review/main-menu.png`.
- **Ingresso Centro Pokémon** frame 3390..3568: 90/90 frame centrali originali invariati, 9 frame full nel mezzo del fade **tutti uniformi**, 0 anomalie di scala durante warp, mappa HD nuovamente autenticata al frame 3528. Nuovo report QA in `local-output/qa-video/centro-entrata-20261107-160331-542369/`.
- **Uscita Centro Pokémon** frame 3650..3828: 90/90 frame centrali originali invariati; 23 frame FULL nel fade, tutti uniformi, zero nuove rivelazioni di grafica durante nero; `local-output/qa-video/centro-uscita-20261107-155436-570240/`.
- **Confronto standard stock/HD a 5 frame**: 420 intro ora `--expect-fullscreen-original` e tutti i **614.400 RGB uguali**; 7000, 7300, 10700, 1600 continuano a superare le attese della vista ROM e UI spostata. Test `research/local_sdl_parity.py` e launcher `Verifica_Parita_HD_Locale.bat` aggiornati, senza disabilitare controlli.
- Suite completa aggiornata: **172/172 unit test PASS**, log `local-output/launcher/fullscene-updated-suite.log`. Salvataggio autentico Flash128+RTC e ricaricamento stock **PASS** sulla build stage (`local-output/launcher/fullscene-save-e2e.log`).

## Correzione successiva: primo ingresso nel mondo (F03/F05 + scene)

Durante il replay completo **NUOVO GIOCO → fade → prima stanza** è comparso un difetto che i precedenti video del menu e dei normali warp non potevano evidenziare: il primo ambiente cominciava a riemergere dal nero in modalità FULL 4× e il renderer passava direttamente alla vista HD al frame **6012**, con cambio di scala mentre i pixel originali erano già colorati. La verifica della sola parità RGB non lo individuava: entrambe le modalità preservano il centro originale.

Correzione nel `SmScenePresentation`: prima della **prima** camera verificata, il `MapHeader` in RAM da solo non basta, perché può essere presente anche durante intro/titolo. Il router richiede un **ObjectEvent del giocatore effettivamente attivo e riferito alla stessa mappa** (`sm_npc_live_base`, sola lettura RAM), e passa da FULL a NATIVE **solo durante un fotogramma originale uniforme** (nel replay la dissolvenza era completamente nera). Rimane NATIVE mentre il primo ambiente emerge, poi passa alla vista HD solo al frame **6012**, con camera autenticata dai pixel. Quando il giocatore non è attivo, intro e menu rimangono FULL anche se il `MapHeader` contiene dati precedenti.

Il registratore video accetta `--expect-first-world` per attivare un controllo specifico `first_world_scale_leak_frames`: fallisce se, *nel replay dell'avvio iniziale dichiarato come tale*, il giocatore originale è già attivo e una stanza colorata viene ancora ingrandita 4× prima del primo WORLD. **Non applicare questo controllo ai replay di battaglia o alle cinematiche:** un ritorno da una battaglia a una mappa già attiva è un caso differente e non deve essere erroneamente dichiarato regressione. Il test ROM-free riproduce sia la sequenza errata sia quella corretta.

Evidenza autentica della build definitiva:
- Menu originale con START al frame 5600, campioni 5700..5878: **90 FULL/90**, 0 RGB mismatch in 614.400 pixel per fotogramma.
- Nuovo gioco, fade e inizio della prima mappa, campioni 5920..6098: **0 zoom impropri**, transizione NATIVE→WORLD solo al frame 6012, **0/90 frame con mismatch nativi**, 0 frame di rivelazione HD prematura; `local-output/qa-video/custom-20261107-163041-249517/report.json`.
- Ingresso Centro Pokémon: **90/90 frame PASS**, nessun cambio di scala improprio; `local-output/qa-video/centro-entrata-20261107-163052-764532/report.json`.
- Salvataggio dal menu originale e ricaricamento con processo stock indipendente: **PASS** sulla build finale, `local-output/launcher/first-world-release-save.log`.
- Test unitari aggiornati: **173/173 PASS**, `local-output/launcher/first-world-final-suite.log`.
- Build definitiva aggiornata con `build-local-mgba.sh`, `BUILD_OK`: `local-output/launcher/first-world-continuity-release-build.log`; il vecchio eseguibile è nel backup `local-output/launcher/history/SmeraldoHD_World_HD-before-first-world-continuity-20261107.exe`.
- Benchmark Windows su 900 frame intro: **59,726 FPS medi** contro 59,728 target, audio PCM 663.884 campioni con **0 drop**, `local-output/launcher/first-world-release-fps-900.log`. È una sola scena, non certifica prestazioni in ogni mappa o battaglia.

## Accesso dal launcher centralizzato

`EmeraldHD.exe` comprende ora un **menu popup nativo a undici scelte**, accessibile con **Registra video QA**: intro, titolo/menu, primo ingresso nel mondo, ingresso/uscita dal Centro Pokémon, dialogo di Albanova. La GUI non introduce altri eseguibili né file BAT; avvia lo stesso strumento deterministico `research/qa_capture_video.py`. Le prime sette opzioni sono state verificate tramite Accessibility/GUI Windows (la settima è **Lotta selvatica Numel**, sei secondi di confronto autentico), e il preflight del launcher su build finale è **8/8 PASS**. Anche i preset `menu`, `primo-ingresso` e `albanova-dialogo` hanno video reali riusciti (90 frame per scenario, zero differenze), con replay generati automaticamente dai singoli proprietari dei dati: START GBA per menu e `intro_input.events()` per intro/primo ingresso/Albanova. I report locali sono in `local-output/qa-video/menu-20261107-163728-733500`, `primo-ingresso-20261107-163735-999821`, `albanova-dialogo-20261107-164121-755914`.

Il vecchio hub è conservato in `local-output/launcher/history/EmeraldHD-before-qa-dropdown-20261107.exe`; l'hub aggiornato è `EmeraldHD.exe`. Come per tutti i test, non si invia o esporta la ROM, i seed o i media su servizi remoti.

## Lotta selvatica originale — test completo da esplorazione a FUGA

Il replay autentico con Numel sulla parte orientale del Percorso 112 è stato realizzato tramite movimenti normali del gioco da `Salvataggi_privati/zone-seeds/Z08.sav` e maschere del controller, senza patch, salvataggi alterati, callback forzati o RAM scritta. I soli input riutilizzabili sono conservati in locale in `Salvataggi_privati/zone-seeds/Z08.numel-battle.txt` (131 cambi maschera, SHA-256 `deb0b4aba11985d86654c0d9bf3c0f4d7c453a50d988cb684ceac51ecafc415c`); non è un file da pubblicare. Clip private: `local-output/qa-video/lotta-numel-20261107-172814-717013/` e `local-output/qa-video/custom-20261107-172821-071993/`.

**Causa documentata sul motore precedente:** l'intro della lotta sembrava ancora una porzione della mappa e il matcher RGB riabilitava temporaneamente WORLD per **16 frame campionati** (frame 5850, 5886–5914 a passi di due). La modalità tornava quindi a una mappa HD nel mezzo dell'effetto originale. Il vecchio QA verificava il centro GBA e dava un falso PASS; in questo caso i pixel centrali restavano identici pur essendo sbagliata la presentazione laterale. **Evidenza red/green derivata dai log reali:** `local-output/launcher/battle-scene-red-green-20261107.json`, con SHA-256 dei log e lista dei 16 frame errati nella vecchia versione, assenti in quella nuova.

**Correzione strutturale:** `research/native/hd_bpei_scene_witness.h` legge senza scrivere `gMain.callback2` da `0x030022C4` e il bit `inBattle` da `0x030026F9`. Gli indirizzi sono verificati per **BPEI italiana SHA-1 1692db322400c3141c5de2db38469913ceb1f4d4**, non dedotti dalla ROM USA; il layout di `struct Main` deriva da `pret/pokeemerald/include/main.h`. L'overworld originale usa callback `0x08085E71` (Thumb), e il replay osserva il cambio a `0x08085E65` al frame **5834**; la flag `inBattle` passa a 1 al frame **5930**, cioè troppo tardi per proteggere da sola l'intera intro. La vista ora resta FULL dopo l'entrata in una scena fissa fino al ritorno del callback di esplorazione, oppure a una mappa diversa verificata; il flag di battaglia rende FULL obbligatorio. Non si introducono timer di ritardo inventati, nuovi sprite o modifiche al motore mGBA.

**Test red/green sui log reali:** prima della correzione il controllo `detect_nonfield_scene_reentry` individua **16/180** campioni con WORLD illecito; dopo la correzione **0/180**. Il registratore ora confronta pixel RGB originali, mostra callback/flag reali quando disponibili, distingue frame FULL e WORLD, e fallisce se la scena fissa rientra nella stessa mappa con callback non-overworld o se il flag di battaglia è attivo mentre non si usa FULL. Il preset `--preset lotta-numel` richiede una battaglia effettivamente rilevata (non può dare PASS su un filmato senza lotta), usa il seed privato in sola lettura e registra sei secondi. Un test ROM-free riproduce la sequenza errata e quella corretta.

**Risultati su build di produzione:**
- Ingresso in lotta, frame **5810–6168**: **180/180** campioni stock/HD PASS; **120** con `inBattle=1`, **164** in modalità FULL, 0 riattivazioni false, 0 mismatch RGB. Video `local-output/qa-video/lotta-numel-20261107-172814-717013`.
- Fasi successive con Numel L.15 contro il Pokémon del giocatore L.25: UI, scritte, sprite e animazioni fullscreen 4× conservano i 614.400 RGB quando in FULL.
- Selezione autentica di **FUGA** e ritorno al Percorso 112, frame **6880–7238**: **180/180** campioni PASS, 0 riattivazioni di mappa non autorizzate; `inBattle` si disattiva e l'HD geografico ricompare soltanto al frame **7188**, quando callback originale e camera sono nuovamente validi.
- Suite ROM-free complessiva aggiornata: **174/174 PASS**, log `local-output/launcher/battle-callback-unit-final.log`.
- Salvataggio originale Flash128+RTC e ricaricamento stock indipendente confermati anche nella release, log `local-output/launcher/battle-release-save-e2e.log`.
- Compilazione release con `build-local-mgba.sh` PASS, log `local-output/launcher/battle-original-callback-release-build.log`. Backup precedente in `local-output/launcher/history/SmeraldoHD_World_HD-before-authenticated-battle-20261107.exe`.
- Cinque checkpoint storici original-first dopo la correzione (420/7000/7300/10700/1600): **5/5 PASS** nella release, log `local-output/launcher/battle-release-parity-*.json`. L'intro verifica 614.400 pixel originali ingranditi; i dialoghi continuano ad essere ricollocati senza perdita.
- GUI `EmeraldHD.exe`: menu popup con 7 scenari in questa fase, estesi poi a 9 [rapporto Borsa](HD_SCENE_BAG_MENU_QA_2026_11_07.md); **Lotta selvatica Numel** selezionata realmente via Computer Use con risultato `video-battle terminato: PASS (exit 0)`. Preflight GUI 8/8 PASS. Vecchio hub conservato in `local-output/launcher/history/EmeraldHD-before-battle-qa-20261107.exe`; il task usa lo stesso registratore video, senza file BAT.

**Fonti verificabili:** <https://github.com/pret/pokeemerald/blob/master/include/main.h> (`struct Main`: `callback2` a +0x004, `inBattle` bit 1 di +0x439); <https://github.com/Wired-Ariel/gen3-poke-multiplayer/blob/main/payload/game_syms_it.h> (gMain + callback2 di overworld per BPEI SHA-1 coincidente); replay privati stock/HD riportati sopra.

## Sottomenu OPZIONI del titolo: ingresso e ritorno

Con comandi originali GBA (`local-output/launcher/title-options-replay.txt` e `title-options-exit-replay.txt`), senza save o RAM modificati, sono state percorse entrambe le direzioni del menu iniziale:

- **Titolo → OPZIONI**, campioni 5780–5958: 90/90 frame in FULL 4×, **0 mismatch RGB** sui 614.400 pixel per campione. L'immagine originale verificata mostra tutte le voci italiane: velocità testo, scena lotta, stile lotta, suono, pulsanti, cornice, ESCI. Report `local-output/qa-video/custom-20261107-180915-950543/report.json`, screenshot locale `local-output/launcher/title-options-screenshot.png`.
- **OPZIONI → menu iniziale**, campioni 5960–6138: 90/90 frame in FULL 4×, **0 mismatch RGB**. Il menu `NUOVO GIOCO / OPZIONI` riappare senza zoom impropri; report `local-output/qa-video/custom-20261107-181026-458142/report.json`, screenshot locale `local-output/launcher/title-options-exit-screenshot.png`.

Non è una prova di tutte le cinematiche, né delle opzioni cambiate e salvate; è un replay autentico dello stato grafico e della transizione fra due scene a inquadratura fissa.

## Limiti non coperti

- **Ambito delle lotte:** è verificato un incontro completo originale con Numel, compresa **FUGA** e ritorno al mondo HD. Restano da provare lotte contro Allenatori, lotte doppie, effetti speciali, menu secondari e tutte le altre animazioni. Non dichiarare "tutte le cinematiche certificate".
- **Cinematiche ancora sulla mappa autentica**, con `MapHeader`/camera verificati, continuano a vedere la vera estensione della mappa: non viene forzata la scala 4× per nascondere terreno originale o inventare una nuova regia.
- La nuova visuale full occupa la **viewport logica 960×640** e conserva rapporto 3:2: su schermi 16:9 non produce uno stretch deformante a 3840×2160. Tutti gli screenshot sono derivati dalla ROM privata dell'utente; non caricare o committare media/log privati.
- Servono nuove clip di lotte contro Allenatori e lotte doppie, menu diversi e cinematiche scriptate per dimostrare la corretta copertura in ogni contesto e possibili effetti BG/OAM non mappati.

## Fonti tecniche

- `pret/pokeemerald/src/intro.c`: sequenze intro Game Freak, bici, Groudon/Kyogre/Rayquaza, e titolo.
- `pret/pokeemerald/src/main_menu.c`: callback originale menu nuovo gioco, opzioni, salvataggi e palette fade.
- `pret/pokeemerald/src/main.c`: callback2 cambia con la scena del gioco.
- Originale mGBA 0.10.5 (`upstream/mgba`) + la ROM italiana BPEI SHA-1 verificata; `AGENTS.md` obblighi di provenienza.
