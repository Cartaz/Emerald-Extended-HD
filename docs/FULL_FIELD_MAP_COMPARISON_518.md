# Confronto originale-first di tutte le 518 mappe BPEI — 2026-11-01

## Risultato verificato e livello di prova

**Il test statico dell'intero buffer originale è riuscito.** Il modulo riproducibile [fieldmap_518_reference_audit.py](../research/fieldmap_518_reference_audit.py) legge esclusivamente i dati della ROM italiana BPEI, ricostruisce separatamente due modelli della superficie del gioco e confronta gli ID dei metatile:

- **Riferimento A (originale):** `InitMapLayoutData` / `Fill{South,North,West,East}Connection` / `MapGridGetMetatileIdAt` come descritti in [pret/pokeemerald/src/fieldmap.c](https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c). Un solo MapHeader attivo, connessioni dirette nell'ordine originale, celle `MAPGRID_UNDEFINED` risolte con il bordo 2×2 della mappa attiva.
- **Modello B (HD):** stesse regole geometriche di `emerald_world_draw_active`, con l'estensione originale asimmetrica: **7 metatile verso ovest, nord e sud; 8 verso est**. Solo il contenuto del buffer originale: non più bordi di tutte le mappe impilati.

| Metrica | Risultato |
| --- | ---: |
| Mappe ROM italiane | **518/518** |
| Collegamenti diretti | **134/134** |
| Metatile confrontati tra i due modelli | **727.335** |
| ID metatile diversi | **0** |
| Mappe con incongruenze nel confronto | **0** |
| Regioni di copia connessione fuori limiti | **0** |
| Errori emersi nei test sintetici compilati | **0** |

Questa è una **prova di conformità geometrica statica al sorgente originale**, non una prova di identità dei frame in-game per tutti i luoghi. `fieldmap.c` è una decompilazione comportamentale di Emerald; gli indirizzi e i dati sono verificati sul BPEI italiano.

## Correzione scoperta dal confronto integrale

Il precedente metodo sperimentale applicava sette metatile di bordo in ogni direzione. Il software originale, invece, usa un buffer di **`width+15` per `height+14`**, con l'ottava colonna a est. Prima della correzione mancavano **15.434 posizioni** nella nostra simulazione estesa dei buffer delle 518 mappe; erano lasciate nere per eccesso di prudenza. La correzione è stata applicata a:

- `research/native/emerald_map.c/.h`, funzione `emerald_map_render_active_backup_border`;
- `research/native/emerald_world.c`, usata dalla GUI SDL2;
- `tests/test_native_border.c`, che ora controlla espressamente l'ottava colonna a est ma conserva i sette metatile sugli altri lati;
- anteprime della modalità *mappa attiva* nell'HTML di audit personale.

**Non è stata modificata la ROM**, nessuna collisione, evento, posizione del giocatore, tileset originale, warp o salvataggio.

## Audit su tutte le categorie

| Categoria | Mappe | Tipo di prova eseguita |
| --- | ---: | --- |
| Paesi | 7 | Matrice metatile statica |
| Città | 9 | Matrice metatile statica |
| Percorsi terrestri | 41 | Matrice metatile statica |
| Rotte marine | 11 | Matrice metatile statica |
| Mappe subacquee | 14 | Matrice metatile statica |
| Sotterranei e grotte | 105 | Matrice metatile statica |
| Interni | 307 | Matrice metatile statica, con policy di conservazione del nero |
| Basi segrete | 24 | Matrice metatile statica; forme dinamiche ancora da convalidare |

**Nota:** per interni, grotte, immersioni e basi segrete questa verifica non significa che siano già presenti l'estensione grafica giocabile, l'illuminazione, la rappresentazione dinamica o gli NPC fuori schermo.

## Verifica effettiva con mGBA

Dopo la correzione dell'ottava colonna, il nuovo eseguibile Linux mGBA 0.10.5 ha eseguito un replay privato di **7.100 frame** fino ad **Albanova (0:9)**, identificando la mappa attiva e producendo un buffer 960×640 al frame 7000.

- **38.400 / 38.400 pixel centrali** uguali al riferimento dello stesso replay precedente.
- **0 crash** e mappa attiva identificata.
- **8.704 pixel periferici modificati** rispetto allo snapshot del precedente renderer a 7 metatile (alcuni cambiamenti derivano dalla nuova fascia est, senza toccare il centro).
- SHA-256 del frame nuovo 960×640 RGBA: `79c43c5e186dd74438a9cdaddf4485c5f7f66388e9b0484e533e15b521811971`.

**Limitazione fondamentale:** non abbiamo eseguito una partita completa, né acquisito lo stesso identico stato gameplay in tutte le 518 mappe. Il centro originale è stato verificato nei replay disponibili, non in tutte le zone. Le mappe con oggetti dinamici, palette mutate, acqua animata, Surf, subacqueo, torce e metatile modificabili richiedono ulteriori prove in mGBA stock.

## Interfaccia di analisi

L'HTML privato `Hoenn_Confronto_Originale_518_Mappe.html` contiene:

- visualizzazione delle **49 mappe del principale componente di Hoenn**, selezionabili;
- modalità **mappa attiva** rispetto all'atlante globale **diagnostico** (quest'ultimo è una simulazione non fedele del runtime);
- pannello di confronto **518/518 mappe** con ricerca, filtro categoria, dimensioni, connessioni, ID confrontati e stato delle prove gameplay;
- 16 zone geografiche già presenti nell'audit precedente;
- contorni rossi e provenienza dei tile, con l'ottava colonna orientale corretta.

Le immagini di gioco rimangono nella conversazione privata; in GitHub vengono conservati solo codici, test e numeri senza grafica Nintendo.

## Stato e attività aperte

1. **Completo:** confronto della logica statica delle 518 mappe, incluse tutte le connessioni dirette, sul BPEI.
2. **Aperto:** confronto dello stesso frame stock mGBA sui bordi realmente raggiungibili nelle 49 mappe del componente esterno (prima Albanova, Petalipoli, Percorsi 105–106/118).
3. **Aperto:** determinare come sincronizzare telecamera, connessioni e stato RAM durante ogni warp.
4. **Aperto:** preservare animazioni, acqua, oggetti fuori dalla vecchia viewport, illuminazione, interni, basi segrete, immersione, audio e SRAM.
5. **Aperto:** rivalutare le lacune della mappa solo da posizioni effettivamente visualizzabili. I vecchi conteggi del *global border atlas* non misurano la visibilità vanilla.

## Riproducibilità e sicurezza

```bash
python research/fieldmap_518_reference_audit.py \
  --rom /percorso/privato/PokemonSmeraldo.gba \
  --out /percorso/privato/report-statico
```

L'audit è stato verificato anche tramite [GitHub Actions privato, run 41337458223](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41337458223) sul ciphertext con chiave GitHub Secret; il workflow è stato **ripristinato a manual-only**. Non pubblica né ROM, né immagini, né save state.

**Non dichiarare la fedeltà al 100% dell'intera avventura sulla sola base di questo confronto statico.**
