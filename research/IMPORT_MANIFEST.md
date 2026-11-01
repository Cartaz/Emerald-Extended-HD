# Inventario degli strumenti sperimentali precedenti

Questa cartella contiene la specifica di importazione per gli strumenti sviluppati durante l'analisi iniziale. **Non considerarli già trasferiti o integrati:** i CSV e i documenti in questa repository sono stati effettivamente pubblicati, ma i vecchi sorgenti dei prototipi e i loro output PNG sono ancora da portare sotto versionamento e testare.

## Sorgenti locali da migrare

| Modulo precedente | Descrizione | Destinazione proposta |
| --- | --- | --- |
| `SmeraldoHD_Connessioni_Reali/src/emerald_maps.py` | Parser ROM BPEI, layout, tileset, render statico | `research/rom_parser.py` |
| `SmeraldoHD_Connessioni_Reali/src/connected_maps.py` | Posizionamento delle mappe tramite connessioni | `research/connected_maps.py` |
| `SmeraldoHD_Fase2/src/emerald_map.c` + `.h` | Renderer C dei metatile | `research/native/` **importato** |
| `SmeraldoHD_Interni_Analisi/classifica_interni.py` | Audit bordo/metatype e decisioni sui 518 riferimenti | `research/indoor_audit.py` |
| `Hoenn_Zone_Geografiche_4x/analizza_zone.py` | Zonizzazione dell'area esterna principale | `research/zoning.py` |
| `SmeraldoHD_Fase1/` | Primo esperimento compositing mGBA/SDL | `prototypes/mgba-sdl/` |

## Avanzamento

- È stato introdotto `research/rom_audit.py`: nuovo parser stdlib verificato sulla ROM BPEI, indipendente dai decoder grafici storici; 6 test sintetici.
- Il renderer C originale è stato copiato in `research/native/emerald_map.c` e `.h`, compilato con GCC `-Wall -Wextra -Werror`.
- Sono disponibili la validazione dei CSV e la CI di base; **il decoder Python grafico e il rendering multi-mappa sono stati portati in `research/emerald_render.py` e `research/connected_render.py`; restano da validare nel runtime mGBA**.

## Precondizioni dell'importazione

1. Rimuovere ogni percorso assoluto sotto `/mnt/data`; CLI con `--rom`, `--output`, `--map-group`, `--map-number`.
2. Nessun download o inserimento automatico di ROM proprietarie. L'utente passa il proprio dump localmente.
3. Mantenere test su fixture create da noi (senza asset Pokémon) per parser e renderer.
4. Non pubblicare screenshot o tile estratti dalla ROM. Conservare i dati di ricerca, gli identificativi e i metadati.
5. Confrontare il nuovo output ai CSV di `data/`; ogni discrepanza va documentata.
6. Individuare e risolvere gli otto conflitti di posizionamento degli anelli di connessione.

## Condizioni per chiudere questa importazione

- Strumenti Python e C presenti effettivamente nella repo, con versioni e licenze verificate.
- `README` di esecuzione su Windows e Linux; installazioni riproducibili.
- Test automatizzati verificati, non soltanto riportati come «passati».
- Suite di regressione sulle 518 mappe e 12 eccezioni `INDOOR`.
- Nessuna ROM, BIOS, salvataggio né altro file proprietario aggiunto ai commit.
