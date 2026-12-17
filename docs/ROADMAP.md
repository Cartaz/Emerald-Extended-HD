# Roadmap di sviluppo — Pokémon Emerald Extended HD

> **Avanzamento dell'11 novembre 2026:** la barriera delle lotte contro Allenatori è stata superata con tre avvii autentici nella Palestra di Cuordilava e un combattimento completato fino al ritorno all'overworld; quattro finestre video da 180 frame ciascuna passano i confronti stock/HD senza mismatch RGB. Il nuovo preset `allenatore-cuordilava` è nell'hub Windows (14 scenari) e i test ROM-free sono 185 totali (12 saltati). Restano prioritari **lotta doppia originale**, **camera degli interni non autenticata** e sopralluoghi di perimetro completi. [Evidenze e limiti](HD_TRAINER_BATTLE_QA_2026_11_11.md).

> **Nota di revisione (7 novembre 2026):** le milestone in questo file sono una roadmap storica, con alcune informazioni precedenti al passaggio Windows locale. Lo stato verificato corrente è in [`README_LOCALE.md`](../README_LOCALE.md) e nel nuovo [gate audio/salvataggi/identità ROM](HD_AUDIO_SAVE_SHA1_GATE_2026_11_07.md). Il core BPEI/mGBA originale resta la fonte di verità; F01 audio e F02 salvataggi sono stati affrontati nel frontend di presentazione, il bridge runtime mappa/camera è stato centralizzato con controllo anti-fade [F03/F05](HD_RUNTIME_BRIDGE_F03_F05_2026_11_07.md) e video QA sincronizzati [rapporto](HD_VIDEO_QA_2026_11_07.md), la modalità scene originali a schermo intero 4× è stata aggiunta con transizioni conservative e QA 614.400 pixel [rapporto](HD_FULLSCREEN_FIXED_SCENES_2026_11_07.md), con una prima lotta autentica Numel con FUGA e ritorno alla mappa verificata in video e QA, oltre alla Borsa, Squadra e PokéNav fullscreen con ritorno alla mappa (**1080 campioni RGB corretti**, [rapporto PokéNav](HD_POKENAV_AND_TRAINER_QA_2026_11_07.md)), e audit dei flag Allenatori ancora in attesa di un salvataggio effettivamente caricabile per una sfida non sconfitta [rapporto Borsa](HD_SCENE_BAG_MENU_QA_2026_11_07.md); restano aperti i test di lotte contro Allenatori, doppie e tutte le cinematiche speciali, la provenienza dei pixel fuori schermo del mondo, la copertura di oggetti dinamici e le ricognizioni reali delle 20 zone.


> Questo repository documenta un progetto di ricerca. Non dichiarare «build pronta» prima di un test completo e ripetibile in mGBA.

## Milestone 0 — Base riproducibile della ROM italiana

**Stato:** studio completato, strumenti locali sperimentali.

- Input locale `BPEI`, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`.
- Parsing dei riferimenti di mappa: 34 gruppi e 518 ID.
- Renderer statico 4bpp / palette / metatile.
- Fonte di verità: dump italiano dell'utente, mai committato.

**Per riprodurre:** la ROM dell'utente va inserita in una cartella ignorata da Git; lo strumento verifica checksum, gruppo/mappa, layout e metatile.

## Milestone 1 — Consolidare gli strumenti di audit

**Stato:** dati CSV presenti in `data/`, codice di audit da consolidare.

1. Portare gli script offline Python/C di parsing delle mappe in `research/`.
2. Eliminare i percorsi assoluti e accettare argomenti da CLI.
3. Creare test su ROM homebrew e su fixture sintetiche; per ROM italiana sono consentiti test locali che non pubblicano binari.
4. Importare/controllare la lista ufficiale delle mappe `map_groups.json` dalla decompilazione.
5. Assert: 518 mappe, 307 `INDOOR`, 295 bordi neri, 12 bordi non neri.

## Milestone 2 — Scegliere la politica di visualizzazione per ogni mappa

**Stato:** prima classificazione disponibile in `data/Classificazione_518_mappe.csv`.

Per ciascuna mappa calcolare:
- posizione/limiti camera in coordinate di mondo emulato, non semplicemente rettangolo del layout;
- gap realmente visibili con viewport 960×640;
- distinzione originale/connessione/bordo ROM/estensione decorativa;
- contesto: esterno, interno artificiale, sotterraneo, sommerso, speciale/dinamico;
- categoria finale: `KEEP_ROM_BORDER`, `EXTEND_DECOR_ONLY`, `REVIEW_MANUALLY`.

**VINCOLO:** applicare prima la regola di preservazione degli interni e dei bordi intenzionali. In caso di dubbio, non estendere.

## Milestone 3 — Esterni e connessioni affidabili

**Stato:** 49 mappe nel principale componente esterno, 16 macro-zone preliminari.

1. Correggere le discrepanze di offset dei raccordi ciclici.
2. Gestire connessioni dirette, inverse e multiple senza duplicare i layout.
3. Ricalcolare il perimetro considerando solo la camera e le posizioni raggiungibili.
4. Segmentare i vuoti per proprietà di terreno e topologia.
5. Aggiungere metatile originali SOLO come decorazioni non interagibili e con etichette di provenienza.
6. Rifiutare riempimenti che generano strisce, nuove coste non motivate o barriere incongruenti.

## Milestone 4 — Grotte, sott'acqua e dinamiche

- Grotte: rispettare occlusioni, oscurità, pareti, puzzle, elevazioni, cadute e livelli di profondità.
- Subacqueo: distinguere scena di superficie/fondale, preservare trigger di immersione/emersione.
- Palestre e interni: mantenere il nero originale e i bordi decorativi.
- Stato dinamico: aggiornare grafica e sprite osservando RAM, VRAM, OAM, palette, map scripts.

## Milestone 5 — mGBA runtime

1. Fork versionato e verificabile di mGBA, senza manipolare la ROM.
2. Compositor 960×640 vicino al framebuffer originale 240×160.
3. Gioco originale renderizzato nel riquadro centrale con confronto pixel a pixel.
4. Tessitura dei metatile esterni sulla base della posizione della camera e dello stato vivo.
5. Sprite NPC, ombre, riflessi, effetti meteo, metatile animati, priorità dei layer.
6. Cambio modalità senza compromettere save state o SRAM.
7. Upscaling 3× nearest-neighbor su 4K, fallback e letterboxing corretto.
8. Test del gameplay completo su ROM italiana; verificare tutte le mappe visitabili.

## Criteri di accettazione

- Frame centrale identico a mGBA nativo, dove il confronto è definito.
- Transizioni senza glitch, nessun cambio di collisione, interazioni o logica.
- Nessuna mappa artificiale aggiunta negli interni; nero ROM fedele.
- Ogni tile esterno aggiunto documentato per provenienza e motivazione.
- Screenshot e log dei test riproducibili; non spacciare prototipi offline per gameplay.
- Supportare selezione originale 240×160, estesa 480×320, sperimentale 960×640.

## Stato generale

**Ricerca in corso, build completa non disponibile.** I CSV in `data/` sono audit preliminari: prima di integrarli occorre validare le anomalie e le mappe speciali.
