# Politica grafica degli ambienti interni

## Regola principale

**Per gli interni artificiali non estendere la geometria della stanza.** Ripetere il comportamento originale della ROM:
- quando il bordo originale è nero, mantenere il nero;
- quando il bordo è colorato o decorativo, usare l'esatto pattern `mapLayout.border` e i tileset/palette del gioco;
- non creare nuovi pavimenti, pareti, mobili, porte o corridoi;
- non trasformare l'ambiente interno in un prolungamento dell'overworld a cielo aperto;
- conservare le dimensioni native di sprite e tile.

Il gioco contiene un bordo 2×2 di metatile in `MapLayout.border`; l'implementazione originale seleziona i metatile di bordo quando le coordinate escono dal backup del layout. Questo bordo è una **scelta grafica originale**, non necessariamente un «buco».

## Dati di audit sulla ROM italiana `BPEI`

- 518 mappe totali indicizzate.
- 307 con `MapHeader.mapType == MAP_TYPE_INDOOR (8)`.
- 295 con bordo grafico completamente nero (verifica del rendering dei quattro metatile, non solo degli ID).
- 12 con bordo non nero.
- 302 mappe INDOOR con policy **`NON_ESTENDERE`**.
- 5 mappe INDOOR da sottoporre a **revisione naturale**, non da estendere automaticamente.

## Dodici bordi INDOOR non neri

| Gruppo:mappa | Nome nella decompilazione | Decisione |
| --- | --- | --- |
| 6:2 | VerdanturfTown_BattleTentBattleRoom | Preserva bordo ROM |
| 13:2 | LilycoveCity_LilycoveMuseum_1F | Preserva bordo ROM |
| 13:3 | LilycoveCity_LilycoveMuseum_2F | Preserva bordo ROM |
| 13:21 | LilycoveCity_DepartmentStoreRooftop | Preserva bordo ROM |
| 20:1 | Route114_FossilManiacsTunnel | **Rivedere** come area naturale |
| 26:23 | BattleFrontier_BattlePalaceCorridor | Preserva bordo ROM |
| 26:24 | BattleFrontier_BattlePalaceBattleRoom | Preserva bordo ROM |
| 26:50 | BattleFrontier_ReceptionGate | Preserva bordo ROM |
| 26:56 | FarawayIsland_Entrance | **Rivedere** come area naturale |
| 26:57 | FarawayIsland_Interior | **Rivedere** come area naturale |
| 26:58 | BirthIsland_Exterior | **Rivedere** come area naturale |
| 26:66 | NavelRock_Exterior | **Rivedere** come area naturale |

Nota: i 12 casi elencati sono *eccezioni di bordo*, ma solo 5 sono candidati potenziali all'estensione. Gli altri 7 hanno bordi decorativi intenzionali.

## Algoritmo di scelta (proposta)

1. Se `mapType == INDOOR` e l'ambiente è artificialmente delimitato: `KEEP_ROM_BORDER`.
2. Se `mapType == SECRET_BASE`: `KEEP_ROM_BORDER` con grafica di stanza aggiornata dallo stato del gioco.
3. Se è INDOOR ma raffigura un'area **naturalistica** (l'elenco dei 5 casi): `REVIEW_MANUALLY`; non inserire metatile senza prova della continuità del terreno.
4. Se è una caverna di tipo UNDERGROUND: rispettare pareti e buio; distinguere bordi naturali da buio volutamente grafico; non applicare automaticamente la regola «allunga la roccia».
5. Se è un'area UNDERWATER: usare un piano grafico distinto dalla superficie; estendere il fondale solo dopo verifica dei raccordi e delle collisioni.
6. Mappe speciali e dinamiche: tracciare le modifiche in memoria e preservare lo stato corrente.

## Tests obbligatori

- Vista 240×160 e 960×640 sulla stessa scena; solo l'esterno cambia, parte originale identica.
- Le aree fuori dalla stanza riprendono esattamente il bordo 2×2 (incluse palette/animazioni pertinenti).
- Nessuna porta o NPC extra; collisioni, script, warp invariati.
- Transizioni per le scale e tra piani senza mosaici di mappe incompatibili.
- Verifica su ROM italiana, non ipotizzando gli offset della versione inglese.

## Riferimenti

- `pret/pokeemerald/include/constants/map_types.h`
- `pret/pokeemerald/include/global.fieldmap.h`
- `pret/pokeemerald/src/fieldmap.c`
- `pret/pokeemerald/data/maps/map_groups.json`

Le categorie «preservare/revisionare» sono decisioni di progetto ottenute da un audit offline, non prove di gameplay.
