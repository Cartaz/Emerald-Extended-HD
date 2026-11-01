# Fedeltà al gioco originale: bordi e connessioni della sola mappa attiva

Data: 2026-11-01. Stato: **correzione del renderer e test sintetici superati; confronto gameplay ai confini ancora aperto**.

## Baseline originale, verificata prima di cambiare codice

La decompilazione [pret/pokeemerald/src/fieldmap.c](https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c) specifica:

- `InitMapLayoutData` inizializza **un** backup buffer `gBackupMapLayout` di dimensioni della mappa attiva + `MAP_OFFSET`, con celle inizialmente `MAPGRID_UNDEFINED`.
- `InitBackupMapLayoutConnections` copia **soltanto le connessioni dirette** del `MapHeader` attivo, nel loro ordine reale. `FillNorth/South/WestConnection`: fino a sette metatile. `FillEastConnection`: fino a otto colonne.
- `MapGridGetMetatileIdAt` usa `GetBorderBlockAt` della **mappa attiva** per le celle indefinite. Non riunisce i pattern 2×2 di ogni mappa vicina in un atlante globale.
- I metatile delle connessioni vengono letti come **ID** e interpretati attraverso i tileset attivi, non renderizzati ciascuno con la palette dell'altro layout.

Questo comportamento deriva dal sorgente decompilato e dai dati BPEI. Non è ancora una verifica pixel-per-pixel contro ogni stato del gioco originale.

## Errore trovato

Il precedente `emerald_world_draw` disegnava un pattern di 7 metatile attorno **a tutte le mappe connesse**, creando rettangoli di acqua o bosco non corrispondenti al modo in cui l'originale prepara la mappa attiva. I 35.488 metatile di bordo del vecchio HTML e le 5.362 sovrapposizioni erano **misure dell'atlante diagnostico**, mai prove di terreno visibile in gameplay.

Il codice precedente è conservato solo come *strumento diagnostico*, NON come renderer HD predefinito.

## Modifiche implementate

- `AGENTS.md`: procedura obbligatoria **original-first**, con priorità assoluta alla fedeltà BPEI e fall-back nero per ogni situazione sconosciuta.
- `research/native/emerald_map.c/.h`: funzione per disegnare le connessioni con i tileset della mappa attiva.
- `research/native/emerald_world.c/.h`: nuova `emerald_world_draw_active`, che disegna il bordo esclusivo della mappa attiva, poi le connessioni **dirette** nell'ordine definito nel MapHeader. Non segue connessioni ricorsive, non importa bordi dai vicini.
- `research/mgba_sdl_world.c`: la nuova modalità viene usata **di default nel compositor in-game**. La parte centrale 240×160 continua a essere copiata direttamente da mGBA.

La fascia di massimo sette metatile estesa a 960×640 è una **scelta prudente e dichiarata**, non un comportamento originale provato per ogni posizione della telecamera HD. Ogni pixel oltre la superficie certa rimane nero. Nessuna modifica a ROM, collisioni, NPC, script, salvataggi o timing.

## Controlli e limiti

- Test sintetico `tests/test_native_active_border.c`: verifica bordo **solo attivo**, presenza della connessione diretta e assenza della seconda connessione ricorsiva, tileset attivi e mappa principale immutata.
- [GitHub Actions Research checks — PASS](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41333592589).
- Build Linux e Windows senza ROM: [Linux PASS](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41333201022), [Windows PASS](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41333200976). **Windows fisico non ancora provato**.
- Il nuovo HTML di audit privato include 49 visuali 960×640 **statiche** generate dai dati della ROM BPEI, non screenshot di mGBA stock. Permette il confronto tra modalità mappa attiva e atlante globale precedente.

## Perché a ovest mancava il rosso

L'HTML precedente definiva l'atlante come **800×383 metatile** esattamente fino al layout più occidentale. Ferrugipoli e i Percorsi 104, 105, 106 e 115 iniziano a `x=0`, perciò i sette metatile di bordo esterni cadevano in `x=-7..-1` e venivano *tagliati dalla tela*, non assenti dalla ROM.

Il nuovo file HTML usa una **tela 814×397 metatile**, con un margine di sette su tutti e quattro i lati. Nell'**atlante diagnostico globale** il conteggio diventa 41.818 bordi visibili e 6.412 posizioni di sovrapposizione; questi numeri **non vanno presentati come misura del rendering originale in-game**.

Il file HTML autonomo si trova nella conversazione (asset privato generato dalla ROM dell'utente); **non è stato inserito nel repository**, coerentemente con la policy di non distribuire grafica del gioco.

## Test runtime BPEI successivo alla correzione

Un replay riproducibile (`research/intro_input.py`) è stato eseguito su Linux headless con mGBA 0.10.5 e il nuovo `mgba_sdl_world`, caricando la ROM personale italiana tramite stdin (nessun dump o salvataggio aggiunto alla repository).

- **7.100 frame eseguiti**, nessun crash, mappa attiva `0:9` (Albanova).
- **Frame 7000 a 960×640**: SHA256 del buffer RGBA `2f6dbba15620697833a227167f79c327f5b1693ee2985380c5d0fe969497f7b0`.
- **38.400 / 38.400 pixel centrali identici** all'immagine mGBA di riferimento precedente dello stesso frame/replay.
- **162.816 pixel complessivi cambiati** rispetto alla precedente composizione allargata, esclusivamente fuori dal centro originale.

Questa verifica prova l'invarianza della schermata hardware centrale e l'assenza di crash nel test; **non prova ancora** l'esattezza di ogni metatile aggiunto presso i confini in tutte le scene vanilla. Le prove stock mGBA ai confini restano obbligatorie.

La nuova versione privata dell'HTML (non committata perché contiene immagini estratte dalla ROM) ha due modalità: `Original-first · mappa attiva` e `Atlante globale · diagnostico`. La seconda recupera il margine occidentale prima ritagliato, ma **non** rappresenta il buffer della mappa attiva del gioco.

## Prossimi controlli obbligatori

1. Confronto stock mGBA 240×160 su stati reali BPEI ai bordi ovest/est/nord/sud di Albanova, Petalipoli e Percorsi 105/106/118.
2. Verifica dei diversi tileset attivi durante il cambio di mappa e connessione.
3. Transizioni, surf, subacquee, grotte, interni neri intenzionali, tiles dinamici e animazioni: regressioni sullo **stesso identico stato** dell'emulatore originale.
4. Solo in seguito nuova valutazione delle lacune HD; non usare più i conteggi del vecchio atlante come elenco di tile da ricostruire.

**Fedeltà al 100% resta un obiettivo da dimostrare con test, non una dichiarazione già conseguita.**
