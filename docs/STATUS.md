# Stato del progetto — archivio storico 2026-11-01

> **Stato corrente al 17 dicembre 2026:** questo file resta un archivio storico. Lo stato operativo è in [`README_LOCALE.md`](../README_LOCALE.md); gli interventi dell'ultimo audit (salvataggi del launcher, test nativi obbligatori, `bpei_ram.h`, binario di gioco senza autopilota, cache NPC legata ai template di SaveBlock1) sono in [`AUDIT_2026_12_17.md`](AUDIT_2026_12_17.md). Suite 201/201, parità stock/HD PASS su 5 campioni.

> **Aggiornamento verificato all'11 novembre 2026:** la ROM BPEI su mGBA stock ha consentito **tre ingressi autentici in lotta contro Allenatori nella Palestra di Cuordilava**, con confronti HD indipendenti (180 frame ciascuno, zero mismatch RGB). Il primo incontro è stato anche completato con due Slugma sconfitti e **ritorno all'overworld al frame 19440**; il video di ritorno passa 180/180 campioni. Hub GUI con **14 preset QA**, suite **186 test totali, nessuno saltato e nessun fallimento**, preflight 8/8. **La camera della Palestra resta UNVERIFIED**: l'immagine FULL 4× è fedele ma non equivale all'estensione della mappa. Lotte doppie e perimetri completi restano aperti. [Rapporto aggiornato](HD_TRAINER_BATTLE_QA_2026_11_11.md).

> **Stato operativo aggiornato al 7 novembre 2026:** questo file conserva le evidenze storiche di novembre, non descrive l'attuale build. La baseline locale corrente è in [`README_LOCALE.md`](../README_LOCALE.md) e l'ultimo controllo originale-first audio/salvataggi/ROM è in [`HD_AUDIO_SAVE_SHA1_GATE_2026_11_07.md`](HD_AUDIO_SAVE_SHA1_GATE_2026_11_07.md). Suite attuale **183/183 test PASS**, oltre alle 360 verifiche frame original-first per Borsa, 360 per Squadra e **360 per PokéNav** [rapporto PokéNav](HD_POKENAV_AND_TRAINER_QA_2026_11_07.md) [rapporto Squadra e seed trainer](HD_SCENE_PARTY_TRAINER_SEED_AUDIT_2026_11_07.md) e [rapporto Borsa](HD_SCENE_BAG_MENU_QA_2026_11_07.md); lotta autentica Numel e fuga con ritorno al mondo HD verificati tramite callback BPEI, zero riattivazioni premature della mappa [rapporto scene fisse](HD_FULLSCREEN_FIXED_SCENES_2026_11_07.md); avvio dal menu alla prima stanza ora verificato anche con ObjectEvent autentico e fallback solo sul fade [rapporto scene fisse](HD_FULLSCREEN_FIXED_SCENES_2026_11_07.md); intro/titolo/menu originali ora riempiono la vista 960×640 con ingrandimento 4× esatto [rapporto scene fisse](HD_FULLSCREEN_FIXED_SCENES_2026_11_07.md); bridge runtime mappa/camera centralizzato e dissolvenze verificate senza anticipare la grafica HD: [rapporto F03/F05](HD_RUNTIME_BRIDGE_F03_F05_2026_11_07.md); audio originale mGBA ora emesso tramite SDL (non ancora ascoltato su hardware fisico); salvataggio Flash128+16 RTC realmente effettuato in gioco e ricaricato da stock con 38.400/38.400 pixel originali identici. Inventario 518/518 statico, **0/518 perimetri fisici completi certificati**, 20 zone, non 16. Il renderer HD fuori dal centro originale resta parzialmente non verificato.


## Cosa è effettivamente verificato

| Ambito | Esito | Evidenza |
| --- | --- | --- |
| Identificazione dump | Confermata | ROM italiana `BPEI`, 16 MiB, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4` |
| Parsing struttura mappe | Funzionante nello strumento offline | 34 gruppi, 518 riferimenti |
| Parsing tileset | Sperimentale ma funzionante su campioni | Tile 4bpp, colori 15-bit, compressione LZ77 |
| Render metatile statici | Compilato in C e riprodotto in Python | Confronto C/Python pixel a pixel su campioni |
| Raccordi esterni | Rendering offline dimostrato | Componente principale di 49 mappe |
| Panorama globale Hoenn | Generata mega-immagine offline | 12.800×6.128 px nel riferimento precedente |
| Perimetro 4× | Generato con margine esterno | Canvas espanso 13.760×6.768 px |
| Zonizzazione esterna | Provvisoria | 16 macro-zone di lavoro, 131.280 metatile nell'area di riempimento conservativa |
| Catalogo tutte le mappe | Inventariato | 518 mappe; gruppi, dimensioni, warp, connessioni |
| Bordi INDOOR | Verificati dal dump | 307 `INDOOR`, 295 neri, 12 non neri |
| Regola finale sugli interni | Decisione di prodotto | 302 non estendere, 5 da valutare |
| Parser ROM e grafo (repository) | **Importato e testato** | `research/rom_audit.py` su BPEI: 518 mappe, 134 raccordi, 8 segnalazioni |
| Renderer C metatile (repository) | **Importato, compilato localmente** | `research/native/emerald_map.c/.h`; test di input non validi |
| Decoder Python standalone | **Importato, verificato** | `research/emerald_render.py`; buffer RGBA e PNG con sola stdlib |
| Confronto C/Python ROM BPEI | **518/518 mappe identiche** | 240×160, camera (+3,+7), 0 byte differenti; non è prova mGBA |
| Renderer mappe collegate | **Offline funzionante** | `research/connected_render.py`; offset locali e precedenza mappa attiva |
| CI GitHub (sintetica) | **Attiva** | 6 test Python, validazione CSV, GCC build + C smoke test |
| Emulazione headless con ROM BPEI | **Riuscita** | 420 frame in libmGBA 0.10.5; frame counter e fingerprint: [report](MGBA_HEADLESS_BOOT_VERIFIED.md) |
| Rendering 960×640 in tempo reale dentro mGBA | **Primo prototipo funzionante, limitato** | Albanova + Percorso 101, GUI SDL2 testata con driver dummy, frame 7000 verificato [dettagli](INGAME_960_FIRST_MILESTONE.md) |
| Identità di mappa durante emulazione | **Verificata su 3 ambienti** | RAM MapHeader completo 28 byte; intro 25:40, Albanova 0:9, casa 1:0 |
| Transizione verso interno e cornice nera | **Verificata** | 10.300 frame, test reale, [rapporto QA](QA_AUDIT_2026_11_01.md) |
| Telecamera per-frame e pixel art 4K | **Corretti in codice** | Match su ogni frame agganciato, integer nearest neighbor; 4K fisico non testato |
| Renderer geografico generalizzato su mappe indicizzate | **Completato il motore statico** | 518/518 elaborazioni a 960×640; [milestone](WORLD_RENDERER_MILESTONE.md) |
| Bordi geografici autentici 2×2 | **Pattern ROM decodificato; vecchio atlas globale deprecato** | Il vecchio modello sovrapponeva impropriamente i bordi di più mappe; [correzione](ACTIVE_MAP_BORDER_CORRECTION.md) |
| Bordi solo della mappa attiva + connessioni dirette | **Implementati, compilati, validati in un replay BPEI** | Test sintetici PASS; Albanova 7.100 frame, centro identico 38.400/38.400; [report](ACTIVE_MAP_BORDER_CORRECTION.md) |
| Bordi ROM in-game a 960×640 | **Verificati ad Albanova** | 7.100 frame, 38.400/38.400 centro identico, 576.000/576.000 periferia coerente con renderer statico |
| Sweep 4× di 518 mappe + 16 zone | **Completato e verificato su ROM cifrata** | 315.712 centri geometrici; 41.818 border ROM recuperati; 89.462 lacune residue conservative, [rapporto](HOENN_COMPLETE_4X_POST_BORDER_SWEEP.md). Raggiungibilità da verificare |
| Confronto original-first 518 mappe | **Conformità geometrica ROM verificata** | 727.335 metatile statici, 134 connessioni, 0 differenze di ID; [audit 518](FULL_FIELD_MAP_COMPARISON_518.md) |
| Buffer originale asimmetrico 7O/8E/7N/7S | **Corretto** | Prima mancava l'ottava colonna orientale. Test sintetici e compilazione riusciti |
| Supporto 960×640 generale su tutte le mappe durante il gioco | **NON completato** | Identificazione mappa disponibile; camera/effetti/sprite dinamici e transizioni su tutte le mappe da validare |
| NPC, OAM, animazioni, priorità sprite | **NON completato** | Richiede lettura dello stato GBA in runtime |
| Test di gioco end-to-end | **NON eseguiti** | Mancano build integrata ed esecuzione continua |

## Rischi tecnici aperti

1. **Accuratezza del raccordo globale:** otto incongruenze sui cicli dei collegamenti (differenze nell'ordine di pochi metatile) sono comparse nel prototipo; risolverle prima di fissare le coordinate globali.
2. **Falsa area di riempimento:** la dilatazione di ogni mappa con il rettangolo 960×640 produce una sovrastima: alcuni bordi non possono comparire davvero perché la telecamera non raggiunge quei punti. Introdurre la maschera delle posizioni valide del giocatore/telecamera.
3. **Composizione GBA:** parte centrale deve essere uguale al frame mGBA in condizioni comparabili; in ROM statica mancano OAM, eventi, palette in tempo reale, animazioni e stato degli script.
4. **Mappe dinamiche:** basi segrete, Torre Miraggio, Piramide Lotta, modifiche di metatile e oggetti richiedono cache invalidabile e segnali emulati.
5. **Mappe con confini intenzionali:** per gli interni non è una mancanza di dati da riempire. `mapLayout.border` definisce già cosa mostrare fuori dalla stanza.
6. **Risoluzione e monitor:** 960×640 a 3× riempie 2880×1920 su 3840×2160; scene fisse e battaglie ora usano il framebuffer stock a 4× per coprire 960×640 quando la mappa non è autenticata; QA di una lotta completa ancora da eseguire.

## Distinzione fra prove

- **ROM verificata:** lettura su binario italiano fornito dall'utente; non includere quel binario nella repo.
- **Renderer offline:** immagini ricavate dai metatile originali; non sono screenshot catturati dal gameplay.
- **Filler precedente:** riempimento euristico indiscriminato; produceva artefatti a strisce; non è soluzione approvata.
- **Renderer mGBA:** è l'obiettivo, non va descritto come completato.

## Stato delle prove versionate

- [Audit connessioni e comportamento dei cicli](CONNECTION_AUDIT.md)
- [Confronto dei 518 layout e collegamenti](ALL_MAPS_RENDER_VALIDATION.md)
- [Studio dell'integrazione mGBA 0.10.5](MGBA_RUNTIME_BRIDGE.md)
- [Sorgenti C e Python](../research/README.md)
- [Suite CI](../.github/workflows/research.yml)
- I test di GitHub **non** eseguono la ROM commerciale; il controllo BPEI è stato eseguito in locale.

## Prossimo risultato richiesto

Generare una matrice di decisioni *per singola mappa* basata su:
- `mapType`;
- 2×2 metatile `mapLayout.border`, resi con le palette originali;
- identificativo e nome della mappa;
- raggiungibilità delle posizioni della telecamera;
- geometria visibile quando la finestra passa a 960×640;
- presenza di contenuti dinamici;
- decisione `KEEP_ROM_BORDER` / `EXTEND_DECOR_ONLY` / `REVIEW_MANUALLY`.

**Nessuna modifica alle collisioni, ai trigger e al gameplay.**
