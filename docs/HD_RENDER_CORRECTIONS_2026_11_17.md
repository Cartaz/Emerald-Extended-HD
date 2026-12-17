# Smeraldo HD — correzione continuità geografica e dialogo Gemma

17 novembre 2026 — rapporto del checkpoint locale e della verifica di integrazione.

## Stato della consegna

**Build corretta installata nell'unica pipeline di gioco 480×320.** La cartella di staging `local-build/geography-corrections/bin/` e i due nomi utilizzati dal frontend canonico (`local-build/bin/SmeraldoHD_World_HD.exe`, `local-build/bin/SmeraldoHD_World.exe`) contengono binari con identico SHA-256:

`35d372a492e28102be7f09de59b8dede81bac80339314816188e1af028dfd28e`

Il launcher `EmeraldHD.exe` richiama direttamente `local-build/bin/SmeraldoHD_World_HD.exe`, senza batch. Il controllo di integrazione verifica **percorso nel codice del launcher e identità binaria**; non costituisce un nuovo collaudo manuale del pulsante dell'hub. La build di staging, già identica a quella canonica, non richiede copia o ricompilazione.

Viewport: 480×320 logici; sul display 3840×2160, scala proporzionale 6,75×, bounds osservati [300,0,3540,2160] e bande nere laterali di 300 px. La ROM BPEI e il core di gioco rimangono originali. Il frontend precedente 960×640 non è una modalità di prodotto.

## Difetti osservati prima delle correzioni

1. Cambiando mappa attiva (es. Cuordilava ↔ Percorso 112), il rendering periferico si interrompeva anche quando terreno e bordi provenienti da layout ROM autentici avrebbero dovuto rimanere visibili. La prova della migrazione precedente registrava 5.440 pixel di bordo persi in un replay, non deformazioni dovute alla scala.
2. La limitazione ai soli collegamenti diretti della mappa attiva perdeva geometria alla transizione Ciclamipoli ↔ Percorsi 110/118. Riutilizzare il vecchio frame o dare priorità arbitraria alla mappa corrente avrebbe nascosto il problema senza risolvere la provenienza dei pixel.
3. La finestra alternativa del dialogo di Gemma presentava un caso non riconosciuto: andavano preservati anche i pixel del bordo superiore, mantenendo il confronto con il dialogo stock.

## Progettazione e correzione

Sono state confrontate due strategie: (A) compensare visivamente ogni transizione con cache/patch locali dipendenti dalla mappa attiva; (B) determinare per il viewport un piano **locale e finito** dei layout ROM, percorrendo i collegamenti cardinali reciproci con trasformazioni geometriche coerenti. È adottata (B), perché localizza la responsabilità della geografia in un solo compositore e non introduce falsi pixel persistenti.

Il piano comprende esclusivamente i layout autentici che possono contribuire alla finestra e al margine finito dei bordi. Il terreno del layout prevale sul bordo decorativo; ciascun bordo usa geometria e tileset autentici. Le sovrapposizioni contraddittorie, i cicli incoerenti e l'esaurimento del piano danno `UNKNOWN_BLACK`, non una mappa scelta arbitrariamente. Il centro GBA resta derivato dal core originale, comprese le strisce dirette secondo il suo contesto di tileset. Terreno e maschera davanti agli NPC (BG1) usano lo stesso proprietario geografico; non devono ricostruire separatamente i raccordi.

La UI Gemma è riconosciuta e ricollocata rispettando la baseline stock. Per il dialogo con inizio alla riga 112, sono distinti i **26.880 pixel RGB non-UI** originali e gli **11.520 pixel della finestra** spostata. La verifica dei pixel nativi non certifica tutti i pixel periferici.

Riferimenti nel codice corrente: `research/native/emerald_world.c`, `research/field_ui_reflow.h`, `research/mgba_sdl_world.c`, `research/qa_transition_torture.py`, `tests/test_dialogue_reflow_native.py`.

## Prove e risultati

Le prove original-first impiegano ROM e salvataggio locali, input/replay allineati e mGBA stock indipendente. I report sono circoscritti alle mappe, agli stati e ai frame esaminati: non sono un sopralluogo integrale di Hoenn.

- Suite Python/C senza ROM commerciale: **196/196 PASS**, da `local-output/render-corrections-20261117/final/suite.log`; ripetuta dopo il ripristino della connessione, ancora **196/196 PASS** in `local-output/render-corrections-20261117/verification-rerun.log`.
- Torture test geografici, ritorni e stress sulle transizioni: **17 attraversamenti controllati su 2.159 frame** nel checkpoint di questa correzione, senza anomalie geografiche segnalate nei report relativi. I singoli report annotano mappe, frame, comparabilità e conteggi RGB; i test non coprono ogni combinazione di luogo, stato e tileset.
- Caso `torture-out`: replay 180 frame `PASS`; al frame 4371, **105.280 pixel di mappa confrontabili**, zero differenze RGB e zero transizioni erronee verso `UNKNOWN_BLACK` nella fascia di bordo comparata.
- Caso `torture-stress`: replay 826 frame `PASS`; `anomaly_count=0` nei campioni registrati. Gli NPC fuori area GBA osservati in alcuni frame **non** dimostrano copertura completa degli ObjectEvent.
- Dialogo Gemma: `dialogue-gemma/report.json`, 180 frame, confronto stock/HD `PASS` senza mismatch della regione nativa/UI.
- QA degli altri contesti (intro, menu, Borsa, ingresso/uscita Centro Pokémon, lotta Numel e dialogo Albanova): report individuali con esito `PASS`; l'esito riguarda soltanto gli scenari campionati.
- Presentazione fisica: `fullscreen-report.json` misura 3840×2160 e bounds non neri [300,0,3540,2160], `pass=true`. PNG/video della cattura reale sono nell'output finale; il video H.264 non è usato per confronti RGB lossless.
- `git diff --check`: exit 0, controllato durante la verifica d'integrazione.

## Evidenze locali e riproducibilità

- Binario staging: `local-build/geography-corrections/bin/SmeraldoHD_World_HD.exe`.
- Binario effettivamente lanciato dall'hub: `local-build/bin/SmeraldoHD_World_HD.exe`.
- Report e media: `local-output/render-corrections-20261117/final/`.
- Log suite ripetuta: `local-output/render-corrections-20261117/verification-rerun.log`.
- Stato sorgenti: branch locale `local-dev` con modifiche non committate. Il solo `source-revision.txt` registra l'HEAD di base; **non** identifica da solo l'intero albero di lavoro con modifiche locali.
- Non sono necessari né eseguiti push GitHub o modifiche a ROM e salvataggi per integrare la build.

## Limiti e prossimo lavoro

La continuità dei bordi è **verificata nei replay citati**, non dichiarata universalmente corretta sulle 518 mappe. Restano non certificati NPC non caricati in VRAM/ROM runtime, sprite/animazioni ed effetti periferici particolari (meteo, riflessi, grafica dinamica), interni, grotte, basi segrete, sott'acqua, cinematiche e transizioni non campionate.

Prossimo gate: nuovi replay di veri attraversamenti con fade, alternanza rapida A↔B e condizioni di tileset/meteo differenti; confronti stock/HD per tutti i frame che presentano pixels confrontabili. Mantenere `UNKNOWN_BLACK` per dati non autenticabili e non interpretare il nero conservativo come prova di completezza.
