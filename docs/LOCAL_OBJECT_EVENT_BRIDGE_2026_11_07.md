# Ponte originale ObjectEvent → NPC HD (ricerca locale 7 novembre 2026)

## Principio

Nessuna aggiunta di NPC basata su sole coordinate nella ROM. La sorgente
di verità è **mGBA 0.10.5 che esegue la ROM italiana originale BPEI**.
Il salvataggio, la ROM e la RAM non vengono alterati dagli strumenti di questa
ricerca. I risultati restano nel disco locale sotto `local-output/`.

Riferimenti strutturali originali:
- https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h
  (MapHeader.events +4, MapEvents.objectEvents +4, ObjectEventTemplate
  stride 0x18 e ObjectEvent attivo stride 0x24).
- https://github.com/pret/pokeemerald/blob/master/src/event_object_movement.c
  (RemoveObjectEventIfOutsideView, UpdateObjectEventOffscreen,
  UpdateObjectEventSpriteVisibility): il gioco rimuove o nasconde oggetti
  anche quando una visuale 960×640 li includerebbe. Un renderer HD non deve
  inventarne lo stato.

## 1. Definizioni ROM: complete e prive di asserzioni di visibilità

`research/bpei_object_event_catalog.py` ha indicizzato **518 mappe su 518**:
- **2.941 definizioni ObjectEventTemplate** in **439 mappe**;
- **0 errori di lettura**;
- Albanova `0:9`: 8 definizioni, con flag di visibilità variabili;
- Percorso 101 `0:16`: 6 definizioni.

Catalogo privato: `local-output/bpei-object-event-catalog-20261107.json`.
Le voci sono `UNKNOWN_UNTIL_EMULATOR_RUNTIME` e non sono screenshot,
entità spawnate o prove di presenza. Test sintetici
`tests/test_bpei_object_event_catalog.py`: 6 casi, inclusi puntatori invalidi,
duplicati, limiti di count e mismatch hash ROM.

## 2. Sorgente eventi vive: due copie RAM non equivalenti

`research/object_event_runtime_probe.c`, eseguito dal wrapper locale
`research/local_object_event_runtime_probe.py`, confronta eventi in RAM
con localId, graphicsId, map group/number, coordinate e stride
originali, senza scrivere nel core.

- **Albanova, frame 7000**, senza save: unica array consistente a
  **EWRAM 0x02037350**, con protagonista localId 255 e due ObjectEvent
  localId 5/3; graphicsId coincidente con i template ROM.
- **Cuordilava, frame 1600**, con save pubblico autentico:
  rilevate **due copie di 16 record** a `0x02026488` e `0x02037350`.
  Presentano 9 byte diversi all'interno dei 576 byte di struttura;
  non sono equivalenti.
- **Cuordilava, frame 1900**, dopo replay autentico di 15 movimenti
  dal controller Z08: la prima copia mantiene il giocatore a
  **(17,14)**; la seconda segue il giocatore a **(8,13)**,
  con 20 byte di differenza fra copie. Sono coordinate interne
  `ObjectEvent.currentCoords`, inclusivo di MAP_OFFSET 7.
  La seconda struttura è pertanto la **fonte viva verificata**;
  usare la prima in HD introdurrebbe posizioni fantasma.

Report in `local-output/object-probe-z01-7000-v2.json`,
`local-output/object-probe-z08-1600-v6.json` e
`local-output/object-probe-z08-1900.json`.
L'individuazione automatica generica è volutamente
`status=-1` in Cuordilava quando vede entrambe le copie:
l'analisi temporale del replay originale, non un tie-break
arbitrario, prova quale sia attiva.

## 3. Primo rendering dinamico extra-viewport: verificato ma parziale

Il viewer sperimentale `research/mgba_sdl_world.c` integra
`research/native/hd_npc.h`: legge eventi attivi originali da
`0x02037350` e grafica dalla ROM, disegna solo fuori dal centro
hardware 240×160.

Con il medesimo input in due processi indipendenti del core mGBA:

| Scena | NPC extra | Pixel NPC disegnati | Differenze RGB nel centro |
|---|---:|---:|---:|
| Albanova 0:9 frame 7000 | 1 | 218 | 0 / 38.400 |
| Cuordilava 4:5 frame 1600 | 2 | 324 | 0 / 38.400 |

Coppie locali diagnostiche: `local-output/npc-hd/albanova-7000/`,
`local-output/npc-hd/z08-1600/`. Non sono sopralluoghi
perimetrali completi e non vanno committate.

La riproduzione del singolo **idle frame** dalla ROM
non equivale a un'animazione fedele: sono da validare frame di
camminata, orientamento, riflessi, sprite dinamici e BG1/occlusioni.
ObjectEvent cullati e non più presenti in RAM restano sconosciuti,
quindi **NON** è ancora una correzione completa degli NPC HD.

## Come riprodurre

Compilare l'app con `Compila_Smeraldo_HD_Locale.bat`, il probe
indipendente con `scripts/build-object-event-probe.sh` attraverso
MSYS2 MinGW64. Comandi in PowerShell dal root:

```powershell
.\.venv\Scripts\python.exe research\bpei_object_event_catalog.py --rom "Pokemon - Versione Smeraldo.gba"
.\.venv\Scripts\python.exe research\local_object_event_runtime_probe.py --frames 7000 --script "_migration\intro_italian_replay.txt" --output "local-output\object-probe-fresh.json"
```

La sessione Z08 richiede `--save Salvataggi_privati/zone-seeds/Z08.sav`
e `--script Salvataggi_privati/zone-seeds/Z08.boot.txt`.
Per audit dinamici solo replay originali generati da
`research/local_zone_stock_replay.py`.

**Gate prima di estendere ad altre mappe:**
ROM hash BPEI, map ID stock, strutture RAM verificate su movimento,
flags e animazione reali, pixel central RGB invariati.
Nessuno screenshot inventato, nessuna generazione artificiale
di sprite o sfondo; pixel mai verificati = sconosciuti.

## 4. Correlazione live con l'array Sprite originale (sonda separata)

Vedi `docs/LIVE_SPRITE_ANIMATION_BASELINE_2026_11_07.md`. La sonda read-only ha trovato `gSprites` a `0x02020630`, **unico candidato** con puntatori ROM, indice evento e `inUse` coerenti in 3/3 eventi Albanova frame 7000 e 4/4 frame 7300. Il renderer HD visibile NON è ancora stato modificato. Animazioni di camminata, subpriority/BG, maschere occlusione e oggetti despawnati restano non verificati.
