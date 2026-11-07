# Correzioni rendering HD – 7 novembre 2026, Windows BPEI

## Segnalazione e criteri original-first

Problemi osservati su screenshot del progetto:
1. In Albanova, il Percorso 101 viene interrotto dalla limitazione del vecchio buffer GBA.
2. Il dialogo è mostrato al centro del viewport HD, anziché in basso.
3. Gli NPC fuori dal riquadro hardware 240×160 non compaiono.
4. Negli interni manca anche la **porzione autentica del layout** oltre il riquadro GBA.

**Fonte autorevole di comportamento:** `pret/pokeemerald/src/fieldmap.c` (backup e connessioni dirette), `src/main_menu.c` / sistema finestre (UI su BG0); ROM italiana BPEI originale; core mGBA upstream 0.10.5. Il gioco GBA **non** possiede nativamente un framebuffer 960×640: l'espansione deve essere descritta come grafica HD ricavata dalla ROM e verificata, non identica ad una inesistente visuale GBA di quelle dimensioni.

## 1. Continuazione Albanova–Percorso 101: implementata

`research/native/emerald_world.c` ora espone `emerald_world_draw_hd`.

- Il vecchio `emerald_world_draw_active` resta intatto per la fedeltà al buffer originale: banda di 7 metatile a nord/sud/ovest, 8 a est.
- OLTRE tale banda, soltanto i layout **direttamente collegati** nel `MapHeader` della ROM originale vengono disegnati, con i loro tileset/palette originali. Non si costruiscono pezzi di percorso artificiali.
- Il campo originale del buffer (inclusa la striscia del vicino decodificata coi tileset attivi GBA) **non è alterato**. Non vengono percorsi automaticamente più di un collegamento, per evitare inferenze di composizione non provate.
- Le parti oltre la ROM disponibile o prive di una connessione diretta verificata restano nere. Sprite, eventi e animazioni dinamiche della zona connessa non sono implicitamente ricreati.
- Test nativo sintetico `tests/test_native_active_border.c`: una mappa vicina larga 20 metatile è disegnata anche oltre la banda originale; i pixel dentro la banda restano identici; la seconda mappa collegata soltanto alla prima non viene visualizzata.

Prova runtime originale: frame 7000, Albanova `0:9`, entrambi gli emulatori con lo stesso replay di partenza: **38.400/38.400 RGB nel riquadro hardware, 0 differenze**, estensione attiva `true`. Coppie diagnostiche (NON coppie perimetrali) in `local-output/hd-render-fix/Albanova-7000`.

## 2. Interni: layout autentico implementato

`research/mgba_sdl_world.c` non disattiva più la registrazione delle mappe `INDOOR` e `SECRET_BASE`. Per le stanze costruisce una reference del layout + **7/8 metatile di bordo ROM** (`MapLayout.border`), quindi verifica l'allineamento della telecamera con il frame vero del core mGBA.

- Le parti reali del layout e i veri bordi originali compaiono fuori dal vecchio riquadro.
- **Non** si estendono pavimenti, muri o arredamenti oltre il rettangolo e il bordo originali; rimangono neri dove richiesto.
- Non si inventano NPC o arredamenti dinamici.
- La tecnica dipende dalla registrazione della telecamera: stanze particolarmente animate, palette temporanee o scene ambigue potrebbero richiedere una lettura più solida della camera originale e verifica puntuale.

Prove:
- Casa protagonista PT `1:0`, frame 10700, `registered=1`, `extended=1`: la geometria originale oltre il centro ora compare. Centro RGB originale identico prima dell'attivazione della trasformazione HUD.
- Centro Pokémon Cuordilava `4:5`, frame 1600 da salvataggio pubblico validato: `registered=1`, `extended=1`, **0/38.400 mismatch RGB**. 19.690 pixel periferici non neri verificati come output del renderer ROM, NON parità stock di un inesistente framebuffer HD. Coppie diagnostiche in `local-output/hd-render-fix/Cuordilava-1600`.

## 3. Dialoghi: portati in basso, pixel originali

`research/field_ui_reflow.h` riconosce in modo conservativo la finestra standard color verde-acqua dal framebuffer **reale** 240×160 (bordo testato alle righe 115 e 155, area interna realmente chiara). Se il dialogo e la camera sono entrambi verificati, `mgba_sdl_world.c`:

- copia tutti i pixel originali della porzione superiore `240×114` al centro del viewport;
- NON ricopia al centro la finestra della parte inferiore `240×46`, mostrando invece lo sfondo autentico del layout ROM;
- copia la finestra GBA dal frame reale nella fascia **inferiore della tela 960×640**, con pixel e colori invariati;
- non sposta altre UI, menu, finestre opzioni, barre o tipi di dialogo non riconosciuti. La parte non riconosciuta mantiene la modalità originale.
- aggiunge **F2** per mostrare/nascondere il riposizionamento, `--classic-ui` per disattivarlo da linea di comando; F1 continua a gestire l'estensione del terreno.

Test ROM-free: `tests/test_native_ui_reflow.c`, invocato da `tests/test_dialogue_reflow_native.py`.

Verifica mGBA indipendente con frame **7300 Albanova**, 10700 casa e 14296 dialogo madre:
- `ui_relocated=true`, `registered=1`;
- primi **27.360** pixel RGB identici, `non_ui_center_mismatches=0`;
- finestra di dialogo dei rimanenti **11.040** pixel copiata in basso con `native_dialogue_bottom_mismatches=0`;
- la finestra non rimane duplicata al centro.
- I **38.400** pixel del riquadro centrale NON possono più essere descritti tutti come identici durante questi dialoghi: la differenza è intenzionale per la nuova UI. Il test `--expect-ui-bottom` certifica perciò due regioni separate.

Report in `_migration/hd-ui-albanova-7300.json`, `_migration/hd-ui-house-10700.json`, `_migration/hd-ui-z01-14296.json`. Screenshot indipendenti stock e HD, non foto perimetrali, in `local-output/hd-render-fix/Albanova-dialogue-7300`, `House-reflow-10700` e `Z01-reflow-14296`. Il frame 7300 conferma la correzione **esattamente ad Albanova**, dove il vecchio screenshot `\_migration/hd_render_audit/world_7300.png` aveva la finestra nella zona centrale. Il nuovo `old_dialogue_border_samples_still_visible=0` esclude la duplicazione della cornice nel punto originale.

## 4. NPC fuori viewport: NON ancora implementato

Questa richiesta **non è risolta** dalla ricostruzione statico-ROM. La mappa può contenere coordinate/eventi NPC, ma il personaggio visibile dipende dallo stato in tempo reale (event flag, movimento, animazione, orientamento, tile sprite, palette, priorità/occlusioni, meteo). Disegnare arbitrariamente la grafica statica degli eventi a coordinate ROM non rispetterebbe il comportamento originale.

Analisi di sola lettura del registro OAM reale, `--diagnose-oam`:
- Albanova al frame 7000: **13 slot OAM nativi visibili, 0 sprite reali supplementari** entro il rettangolo HD. Il primo esame non filtrato contava falsamente molti placeholder (`x=-208,y=-96,tile=0`). Il nuovo diagnostico esclude il pattern originale di OAM vuoto (`x=304,y=160,tile=0` prima della conversione signed).
- Cuordilava frame 1600: **5 slot attivi, 4 visibili e 1 candidato parzialmente fuori viewport** (slot 3, `x=-32,y=-8`, tile 44, palette 4). È un indizio OAM, non prova della disponibilità della grafica e dello stato di tutti gli NPC del layout.
- Il passaggio successivo richiede un **renderer runtime degli ObjectEvent originali**: lettura dello stato in EWRAM (mai scrittura), asset grafici originali in VRAM/ROM, frame animazione e priorità, verifica di ciascuno sui personaggi prima che escano dalla visuale GBA. In mancanza di prova, nessuno sprite viene aggiunto.

Non dichiarare questo bug risolto, né confondere uno screenshot senza NPC nella periferia con una prova della loro inesistenza nella mappa.

## Launcher e test

`Compila_Smeraldo_HD_Locale.bat` produce la build in `local-build/bin/SmeraldoHD_World.exe`.

`Avvia_Smeraldo_HD_Locale.bat` ora punta **sempre** a tale build, anziché alla precedente cartella `HD_compilato_locale`. Per facilitare i test carica, se presente, una copia **privata in memoria** del salvataggio Flash128 pubblico autenticato, che avvia il Centro Pokémon di Cuordilava, lasciando intatti gli originali. `Avvia_Smeraldo_HD_Locale.bat nuovo` consente il reset/partita nuova senza quel save.

`Verifica_Parita_HD_Locale.bat` controlla reset 420 (nessun HUD), Albanova 7000 (centro stock completo), **Albanova 7300 con dialogo ricollocato**, casa 10700 (regione superiore stock + UI originale in basso) e, quando disponibile la copia di ricerca, Cuordilava 1600 con il salvataggio pubblico validato. Il confronto QA del coordinatore Z01 usa `--classic-ui` per conservare il centro originale integrale.

`Verifica_Smeraldo_Locale.bat` esegue le regressioni ROM-free e il controllo di 518 mappe e 134 collegamenti. Nessuna ROM, salvataggio, chiave o immagine estratta dal gioco viene committata.

**Limiti ancora espliciti:** NPC fuori viewport; eventi/stati che alterano il terreno in RAM; animazioni, meteo, fondali speciali; UI diverse da finestra BPEI standard; certificazione perimetrale fisica 0/518. Non dichiarare fedeltà completa del 960×640 senza confronto e osservazione original-first per ciascuna scena.
