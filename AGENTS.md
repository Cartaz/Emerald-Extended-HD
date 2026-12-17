# AGENTS.md — Pokémon Smeraldo HD
Guida vincolante per qualsiasi agente che analizzi, modifichi, compili o verifichi questo progetto.

## 1. Missione, fonti di verità e priorità

**Missione:** sviluppare un fork di mGBA che mostri la ROM italiana originale di Pokémon Versione Smeraldo (BPEI) in una visuale ampliata 480×320, senza modificare il gioco emulato. Grafica, sprite, palette, animazioni, eventi, collisioni, logica, temporizzazione, audio e compatibilità dei salvataggi devono rispettare l'originale. Su schermo 4K usare nearest-neighbour con scala proporzionale 6,75×: immagine 3240×2160, centrata, solo bande laterali da 300 pixel. La scala può essere frazionaria; mantenere rapporto 3:2 e niente interpolazione.

**Fedeltà all'originale prima di tutto.** La ROM italiana BPEI dell'utente (SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`) eseguita in **mGBA stock 0.10.5** è l'autorità osservabile. Il codice originale `pret/pokeemerald` è un riferimento comportamentale, ma la versione inglese non dimostra indirizzi o costanti della ROM italiana. La visuale HD esterna ai 240×160 pixel GBA è una *presentazione aggiuntiva*, non un inesistente framebuffer originale 480×320.

In ordine di precedenza:
1. Sicurezza dei dati privati, integrità della ROM/salvataggi e fedeltà del gioco originale.
2. Contratti e prove dirette della ROM BPEI in mGBA stock; dati e codice originale verificati.
3. Regole di sviluppo strategico e gate di qualità di questo documento.
4. `README_LOCALE.md` per i percorsi/launcher correnti, protocolli specifici di `docs/` per i rispettivi sottosistemi.
5. Report datati e procedure storiche: evidenze circoscritte, **non** garanzie dello stato attuale.

Non dichiarare mai «100% fedele», «518 mappe validate in gioco» o «bug risolto ovunque» sulla sola base di test sintetici, screenshot isolati o audit statici. Il 100% è l'obiettivo, non uno stato certificato.

### Invarianti non negoziabili

- Non alterare la ROM, il core emulativo per cambiarne la logica, collisioni, warp, script, NPC, RNG, timing, memoria del gioco, SRAM o salvataggi per facilitare rendering o sopralluoghi.
- Non generare, inventare, interpolare o riciclare pixel, mappe, oggetti, NPC, animazioni o screenshot spacciandoli per originali. Pixel periferici senza provenienza verificata: **neri** (`UNKNOWN_BLACK`).
- Mantenere sempre disponibile la riproduzione originale 240×160. Qualsiasi differenza introdotta volontariamente nella sola visualizzazione HD deve essere esplicitata, reversibile e testata.
- Non distribuire, committare, pubblicare o caricare ROM, BIOS, chiavi, salvataggi o altri asset proprietari. Il repository GitHub è **pubblico**: gli screenshot di osservazione acquisiti dalla ROM personale dell'utente, con metadata di autenticità e secondo il protocollo, restano solo in locale (`osservazioni sul campo/`, ignorata da Git) e non vanno mai committati né pubblicati.
- Un fallback conservativo non prova che tutto il rendering sia corretto. Se una scena resta incompleta, descrivere con precisione il limite e conservarne la riproduzione.

## 2. Strategic Programming — metodo obbligatorio

Non ottimizzare per «scrivere codice prima possibile». Ottimizzare nell'ordine per **correttezza, semplicità concettuale, integrità dei dati, chiarezza/manutenibilità, information hiding/testabilità, robustezza, prestazioni misurate, brevità, velocità d'implementazione**.

Per ogni cambiamento non banale seguire l'intero ciclo, senza saltare la diagnosi:

1. **Understand:** leggere il flusso attuale, moduli, API, contratti, stato, dati, ownership, invarianti, dipendenze e test. Identificare chi usa il componente e come il cambiamento potrebbe propagarsi.
2. **Diagnose:** riprodurre il difetto o fissare il requisito osservabile; capire *perché* il design consente il problema. Cercare responsabilità sbagliate, duplicazioni, stato ridondante, assunzioni nascoste e contratti deboli. Non scambiare un sintomo per la causa.
3. **Design:** formulare almeno **due soluzioni sostanziali** per decisioni importanti (es. patch nel compositore vs responsabilità corretta nel bridge runtime). Non generalizzare speculativamente.
4. **Compare:** scegliere confrontando semplicità, accoppiamento, change amplification, carico cognitivo, information hiding, casi speciali, testabilità e costo di manutenzione futuro. Preferire la soluzione che elimina una classe di problemi.
5. **Implement:** realizzare il design strutturalmente più semplice, con interventi mirati e senza modificare parti stabili non coinvolte. Non introdurre «workaround ora, refactor poi» come debito permanente.
6. **Validate:** eseguire test pertinenti, compilazione, lint/type-check dove presenti, replay e confronti stock/HD; verificare i casi limite e l'assenza di regressioni.
7. **Simplify:** eliminare codice morto, configurazioni/flag evitabili, doppie vie equivalenti, wrapper superflui, errori e casi speciali che un contratto migliore rende impossibili. Chiedersi se il prossimo intervento sarà più semplice.

### Regole di progettazione permanenti

- **Responsabilità e informazioni:** ogni decisione ha un solo proprietario; nascondere nel modulo competente formato dati, accesso RAM/ROM, conversioni, algoritmi, caching, retry e peculiarità di mGBA. Non far conoscere al chiamante i dettagli interni per usare correttamente un'API.
- **Moduli profondi, API semplici:** interfacce piccole e semanticamente complete, implementazioni anche complesse ma incapsulate. Evitare shallow modules, metodi pass-through, service locator, dipendenze circolari e layer che inoltrano soltanto chiamate.
- **Una fonte di verità:** non duplicare mappa attiva, coordinate, regole di camera, priorità sprite, palette, logica degli stati o valori derivabili. Preferire invarianti espliciti e calcoli derivati a flag sincronizzati manualmente.
- **Casi normali e casi limite:** progettare il caso comune in modo evidente e difficile da usare male; rappresentare l'assenza di prove come stato valido (`UNVERIFIED` / nero), non come eccezione da occultare con valori inventati.
- **Generalizzazione e configurazione minime:** introdurre astrazioni solo per comunanze reali e soltanto se riducono la complessità totale. Preferire default sicuri e automatici; nessuna configurazione o feature flag ad hoc senza scelta esterna giustificata.
- **Leggibilità:** nomi precisi, flussi lineari, convenzioni coerenti, effetti collaterali minimi, niente clever code o metaprogrammazione non necessaria. Commentare il *perché*, gli invarianti e i vincoli non ovvi, non parafrasare codice confuso.
- **Contratti e test:** definire responsabilità, input/output, ownership, errori e limiti delle nuove API prima dell'implementazione. I test proteggono comportamento pubblico, invarianti, transizioni e edge case; mocking eccessivo segnala possibile accoppiamento.
- **Coerenza:** se una nuova soluzione sostituisce quella precedente, aggiornare chiamanti, test e documentazione pertinenti e rimuovere la via obsoleta. Non rifattorizzare codice sano solo per gusto personale e non allargare il perimetro della modifica.
- **Performance:** misurare → identificare il collo di bottiglia → definire un obiettivo → ottimizzare → misurare di nuovo; nascondere la complessità di performance dietro interfacce semplici. Niente ottimizzazioni speculative.
- **Red flag da indagare:** modifica semplice in molti file, necessità di conoscere troppi dettagli, dipendenze invisibili, classi Manager/Helper/Utils senza responsabilità, proliferazione di flag, eccezioni sparse, conversioni duplicate, coupling tra layer.

Tra una soluzione rapida che crea complessità permanente e una più laboriosa oggi che la riduce, preferire la seconda salvo costo sproporzionato.

## 3. Gate original-first — obbligatorio prima di cambiare rendering o comportamento

1. **Riferimento originale:** descrivere esattamente lo stato e il comportamento nella ROM BPEI stock. Consultare il punto pertinente di `pret/pokeemerald` (funzione e revisione) e, per i casi dinamici, effettuare una prova sul core mGBA stock con stesso save, replay, input e frame. Non sostituire una prova reale con l'intuizione su «come dovrebbe apparire».
2. **Baseline e riproduzione:** registrare in `docs/` o nel report dell'intervento le prove stock, lo stato corrente dell'HD, la differenza verificabile, i limiti e almeno un test che renda osservabile il difetto.
3. **Design comparato:** verificare due soluzioni e scegliere la responsabilità corretta. Non creare patch nel layer grafico per compensare stato del core letto male, camera errata, duplicazione dati o priorità non conosciute.
4. **Implementazione conservativa:** non modificare la logica originale. Per ogni pixel aggiuntivo mantenere la provenienza: `LIVE_GBA`, `ROM_LAYOUT`, `CONNECTED_LAYOUT`, `ROM_BORDER` oppure `UNKNOWN_BLACK`. Qualsiasi `SYNTHETIC_BACKGROUND` è non originale, vietato di default e non può essere descritto come fedele.
5. **Verifica indipendente:** compilare e testare senza ROM con fixture sintetiche; quando pertinente ripetere con ROM locale privata e **istanza stock indipendente** nello stesso stato/frame. Il confronto C-vs-Python o tra due processi HD non è una verifica del gioco stock.
6. **Fail closed e documentazione:** se camera, mappa, tileset, palette, animazione, stato dinamico o connessione non sono dimostrabili, mantenere il centro originale e le periferie dubbie nere. Contrassegnare `UNVERIFIED`, proseguire sugli altri casi verificabili e non occultare il limite.
7. **Regressione e consegna:** verificare comportamento precedente, nuovi casi, log dei test, prove visive e criticità residue. Separare sempre *osservato in stock*, *derivato da codice/ROM*, *test sintetico* e *ipotesi sperimentale*.

### Contratti specifici del renderer HD

- **Mappe e collegamenti:** `pret/pokeemerald/src/fieldmap.c` usa un'unica mappa attiva e un buffer con strisce dei soli collegamenti diretti. `MapGridGetMetatileIdAt` impiega il bordo 2×2 della mappa attiva per valori undefined/fuori buffer. Un atlante globale di confini non rappresenta automaticamente ciò che il gioco mostra.
- **Geometria HD corrente (17 novembre 2026):** usare una composizione locale di layout collegati da record cardinali ROM reciproci con trasformazione inversa esatta. Il limite precedente al solo vicino diretto perdeva terreno già visibile alle transizioni Ciclamipoli–Percorsi 110/118: è superato dal gate riprodotto in `docs/HD_RENDER_CORRECTIONS_2026_11_17.md`. Non assumere un atlante globale. Includere nel piano solo layout che intersecano viewport + margine finito sufficiente ai bordi originali. Un layout autentico prevale sul bordo; ogni bordo appartiene alla propria fascia ROM finita 7/8 metatile. Sovrapposizioni, bordi con metatile/tileset incompatibili, cicli contraddittori o piano troncato sono UNKNOWN_BLACK; niente priorità arbitraria della mappa attiva o cache di vecchi pixel. Terreno e BG1 condividono un solo proprietario. Il centro hardware conserva esattamente la composizione stock, con strisce dirette nei tileset attivi.
- **Interni, basi segrete e subacquea:** mostrare solo layout e `MapLayout.border` autentici, non inventare pavimenti, stanze, arredamento o ripetizioni infinite. Il nero fuori dalla stanza finita può essere corretto; il nero dentro layout autentico no. Confrontare lo stato reale prima di correggere.
- **UI:** F1 gestisce la visuale ampliata, F2 lo spostamento dei dialoghi riconosciuti; `--classic-ui` consente la visuale GBA senza ricomposizione della UI. Se una finestra GBA standard è spostata intenzionalmente in basso, verificare **240×riga_iniziale RGB non-UI invariati** nel centro e **240×(160−riga_iniziale) RGB della finestra originale identici** nella nuova posizione (standard: 114, quindi 27.360 + 11.040; ritratto Gemma: 112, quindi 26.880 + 11.520); **non** affermare che i 38.400 pixel centrali rimangano identici in questo caso. Per frame senza UI spostata, il centro 240×160 deve essere pixel-perfect (**38.400/38.400** RGB).
- **NPC e altri sprite:** un template evento nella ROM non significa NPC attivo. Usare solo `ObjectEvent`/`Sprite` reali e stato grafico verificato (pose, animazione, OBJ VRAM, palette, coordinate, offScreen/invisible, priorità, occlusione). Gli slot OAM vuoti non sono personaggi; non ripopolare NPC inventandoli. Per NPC fermi precedentemente osservati e poi rimossi dal raggio GBA è consentita solo la cache circoscritta di witness autentici, con verifica dell'identità runtime, movimento e posa originale, invalidazione su stato contraddittorio, controllo del raggio e clipping al di fuori del centro GBA; vedi `docs/HD_NPC_CULLING_WITNESS_2026_11_17.md`. NPC mai caricati, mobili e casi dinamici non dimostrati restano UNVERIFIED. Animazioni speciali, riflessi, meteo e sorting non coperti rimangono esplicitamente non verificati.
- **Grafica dinamica:** VRAM BG, palette live e animazioni possono essere sperimentali; non affermarne completezza senza confronto reale. Il percorso `SM_LIVE_BG=1` è **opt-in**: non abilitarlo globalmente finché le prove non giustificano il default.
- **Cambio mappa / fade / warp:** non rivelare periferie quando il mapping camera-frame non è autenticato. Un transitorio native-only durante fade può essere un fallback corretto, non per forza un bug. Usare replay delle vere azioni dell'utente quando disponibili, non frame arbitrari.

Prima di modificare il compositore leggere almeno:
`docs/HD_RUNTIME_RENDER_FIX_2026_11_07.md`, `docs/LIVE_NPC_BG1_WORLD_2026_11_07.md`, `docs/VIDEO_113211_EXACT_LIVE_REPLAY_2026_11_07.md` e gli audit successivi pertinenti.

## 4. Ambiente locale: unica sede operativa corrente

**Decisione corrente — 17 novembre 2026:** mantenere un solo renderer 480×320 e presentazione proporzionale a tutta altezza (6,75× su 4K). La geometria è definita in research/native/hd_viewport.h; Python legge lo stesso contratto. Il vecchio 960×640 è ammesso solo per leggere archivi storici. Non ripristinare frontend/prototipi o pipeline parallele. Un report storico 960 non dimostra la validità della nuova modalità; confrontare sempre frame stock e output logico corrente.


**Root autorevole Windows:** `C:\Giochi\Sviluppo\Emerald HD` (branch locale `local-dev`). Prima di qualsiasi operazione leggere `README_LOCALE.md` e verificare stato Git, launcher e sorgenti presenti; non assumere che i nomi dei binari o i risultati dei report datati rappresentino ancora il runtime attivo.

- Dump personale: `Pokemon - Versione Smeraldo.gba`, solo lettura e SHA-1 verificata; original stock in `mGBA_stock`; sorgente fork/upstream in `research/`, `research/native/` e `upstream/mgba`.
- Launcher stock: `Avvia_Smeraldo_Originale.bat` (sessione separata). Launcher HD principale: hub `EmeraldHD.exe`; `Avvia_Smeraldo_HD_Locale.bat` è l'equivalente da riga di comando con la **stessa politica di salvataggio**: slot persistente `Salvataggi_privati/sessioni/hd/Ricerca.sav` (inizializzato una sola volta dal seed) oppure `NuovaPartita.sav` con argomento `nuovo`, sempre tramite `--save-session`. Il seed `--save` è in sola lettura e si usa solo per QA o per la grafica VRAM non validata (`SM_LIVE_BG=1`, i progressi non vengono salvati). Secondo `README_LOCALE.md` il binario di gioco è `local-build/bin/SmeraldoHD_World_HD.exe`, senza autopilota; i sopralluoghi automatici usano `SmeraldoHD_Fieldwork.exe`. Gli indirizzi RAM BPEI hanno un solo proprietario: `research/native/bpei_ram.h`. Non considerare autorevoli i vecchi artefatti `HD_compilato_locale` o `HD_prototipo`.
- Build: `Compila_Smeraldo_HD_Locale.bat` o il pulsante dell'hub (entrambi eseguono `build-local-mgba.sh`; `Compila_Smeraldo_HD.bat` è solo un alias); hub con `build-hub.sh`; test base `Verifica_Smeraldo_Locale.bat`; parità stock/HD `Verifica_Parita_HD_Locale.bat`.
- Suite senza asset commerciali: `.venv\Scripts\python.exe -m unittest discover -s tests -v`; audit `research/rom_audit.py` e `research/validate_catalog.py`. Eseguire i test che toccano il codice cambiato; la suite integrale e la verifica reale sono necessarie per modifiche al renderer.
- Salvare log, replay, report ed evidenza privata in `local-output/` o cartelle di lavoro locali ignorate, non committare dati sensibili. Prima di riavviare il launcher salvare eventuali tracce volatili che esso può sovrascrivere.
- **Lavoro concorrente:** non riconfigurare due build Ninja/CMake nella stessa directory e non sovrascrivere binari usati da altri agenti. Preferire stage e output isolati (opzione `--hd-bin` dei tool QA dove prevista); non cancellare dati/log/cartelle altrui. Controllare il diff e modificare solo file di propria competenza.
- Nessun push, sincronizzazione GitHub, workflow Actions o import remoto senza richiesta esplicita dell'utente. La copia **locale** prevale sulla vecchia CI, che resta documentata per provenienza. Non eseguire comandi distruttivi per «pulire» il workspace.

## 5. Sopralluoghi Hoenn: prova sul gioco, non inventario

Fonti: `docs/fieldwork-zones/PROTOCOLLO.md`, `docs/fieldwork-zones/manifest.json`, `docs/LOCAL_HOENN_20_RUNNER.md` e `docs/OSSERVAZIONI_SUL_CAMPO_CHECKLIST.md`. Il coordinatore locale è `research/local_hoenn_20_runner.py`, launcher `Avvia_20_Zone_Locale.bat`.

- Le 518 mappe e le 20 zone sono un **inventario/partizionamento**, non 518 visite in gioco; ogni mappa appartiene a una sola zona.
- Movimento solo con ROM autentica, joypad ordinario, MN, porte e warp consentiti dal gioco. Nessun teleport, noclip, patch RAM o modifica salvataggi per raggiungere bordi; uno start impossibile è `BLOCKED_NO_AUTHENTIC_START` / `BLOCKED_ACCESS` e non una visita.
- Registrare **ogni passo reale nel trace** e verificare perimetro fisicamente raggiungibile, ostacoli, angoli, warp, rientri e frontiere sconosciute. Salvare screenshot **solo** per punti di perimetro autentici: una coppia stock 240×160 / HD 480×320 per coordinata unica raggiunta sul rettangolo originale, o frontiera fisica supportata da prova ROM specifica (esempio: y=2 di alcuni interni Albanova). Niente screenshot per passi interni ordinari.
- Ogni coppia richiede stesso stato/frame, metadati, checksum, crop pixel-perfect coerente con la policy UI e replay da **stock indipendente**. Foto diagnostiche non equivalgono a certificazione perimetrale.
- Stato `COMPLETE_VERIFIED` solo quando tutti i criteri del protocollo sono soddisfatti. Usare `STATIC_ONLY`, `IN_PROGRESS`, `HD_UNVERIFIED`, `UNUSED_OR_UNREACHABLE_VERIFIED` o `MISMATCH` quando appropriato, senza spuntare completamenti falsi. Report numerici sempre qualificati per livello di prova.

## 6. Architettura e tracciabilità: proprietari delle decisioni

- **Core stock mGBA:** verità su frame nativo, memoria e timing. Le sonde e i bridge devono leggere, non alterare stato del gioco.
- **Bridge runtime:** singola responsabilità per estrarre e validare mappa attiva, camera, ObjEvents/Sprites, VRAM, palette e validità delle osservazioni; API semplice al compositore. Evitare duplicazioni di indirizzi/offset e interpretazioni incompatibili.
- **Renderer HD:** comporre solo pixel provenienti da fonti verificate, mantenere centro originale / UI intenzionalmente traslata e decidere nero per l'ignoto. Non deve inferire nuove regole del gameplay.
- **Fieldwork / QA:** acquisire prove indipendenti, tracciati, frame e pass/fail riproducibili; non certificare comportamenti sulla sola base della decodifica ROM.
- **Documentazione:** essere precisa su comportamento osservato, copertura, incertezza, revisione, input/replay e risultato dei test; tenere le procedure esistenti aggiornate anziché aggiungere più istruzioni equivalenti.

Se queste responsabilità non riflettono più il codice reale, documentare la discrepanza e correggere il confine appropriato, non creare nuovi layer compensativi.

## 7. Definition of Done e checklist prima della consegna

Una modifica è completa solo quando:
- [ ] Il requisito osservabile e la baseline stock sono documentati; i casi `UNVERIFIED` sono separati.
- [ ] La causa è affrontata, non solo il sintomo; per scelte importanti sono state confrontate almeno due soluzioni.
- [ ] La modifica è minima *come complessità*, non necessariamente come numero di righe; responsabilità/API e fonte di verità sono chiare.
- [ ] Nessun nuovo workaround, stato, flag, caso speciale, layer o dipendenza evitabile.
- [ ] Nessuna alterazione del gameplay originale, ROM, SRAM o segreti; nessuna regressione nota.
- [ ] Test unitari, build, verifiche specifiche e stock/HD quando pertinente **eseguiti davvero** con risultati esatti; test non eseguiti dichiarati come tali.
- [ ] Le eccezioni UI, gli NPC fuori schermo, le connessioni e i pixel periferici sono verificati o falliscono in sicurezza.
- [ ] Codice morto rimosso, documentazione e test aggiornati, nessun percorso di implementazione duplicato.
- [ ] Diff controllato e compatibile con il lavoro degli altri agenti; nessuna sincronizzazione remota non richiesta.
- [ ] Resoconto finale con file cambiati, causa, scelta progettuale, test esatti, pass/fail, limiti e prossima evidenza necessaria.

**Ultima domanda obbligatoria:** «Questa modifica rende anche la prossima modifica più semplice, senza ridurre la fedeltà all'originale?».

## 8. Fonti e infrastruttura storica (non eseguire automaticamente)

- Avvio locale e stato operativo: `README_LOCALE.md`; roadmap e rapporti: `docs/ROADMAP.md`, `docs/STATUS.md`.
- BPEI cifrata della *precedente* CI: `docs/ROM_BOOTSTRAP_BPEI.md`. L'envelope GitHub AES-256-GCM non è un `.gba`. Non chiedere, stampare, recuperare o includere nei log `EMERALD_ROM_AES256_KEY_B64`, dump in chiaro o salvataggi privati.
- Ex coordinatore GitHub 20 zone: `docs/HOENN_20_JOB_COORDINATOR.md` e `docs/fieldwork-zones/INDEX.md`. I workflow storici con ROM cifrata o screenshot non esistono nel repository pubblico: sono conservati, disabilitati, solo nell'archivio privato `Emerald-Extended-HD-archivio`; la CI pubblica è il solo `research.yml`, senza ROM né segreti. Non riattivarli senza esplicita richiesta; nessun job spinge automaticamente su `main`; vecchi worker specializzati Albanova/101 non sono universali.
- Strumenti statici `research/rom_audit.py`, `research/emerald_render.py`, `research/native/emerald_map.c`, `research/connected_render.py` e `research/compare_native.py` dimostrano proprietà di decodifica/consistenza, non per definizione una schermata stock in gioco. Le discrepanze cicliche tra connessioni impediscono di assumere un unico atlante rettilineo di Hoenn.
- Fonti primarie originali pertinenti: `pret/pokeemerald/src/fieldmap.c`, `src/field_camera.c`, `src/sprite.c`, `src/tileset_anims.c` e dati **BPEI verificati**. Citare funzione, revisione e corrispondenza con la ROM italiana; le pagine web o la decompilazione da sole non certificano frame runtime.

**Regola finale:** correttezza e fedeltà verificata precedono estetica, ampiezza della visuale e velocità. Se non esiste prova, mantenere nero/sistema originale e rendere il limite visibile nella documentazione, non mascherarlo nel codice.
