# Analisi dei collegamenti — ROM italiana BPEI

## Riproduzione

\`\`\`bash
python research/rom_audit.py --rom "/percorso/privato/Pokemon - Versione Smeraldo (Italy).gba" --output ./local-output
\`\`\`

Accetta anche un archivio ZIP che contenga una sola ROM .gba. Il programma è di **sola lettura** e controlla SHA-1 prima di utilizzare gli offset italiani predefiniti. Produce \`map_inventory.csv\` e \`map_report.json\`. I due output non vengono pubblicati automaticamente.

## Risultato sulla ROM BPEI verificata

| Metrica | Valore |
| --- | ---: |
| Mappe valide | 518 |
| Gruppi di mappe | 34 |
| Collegamenti cardinali direzionali | 134 |
| Componenti connessi con connessioni cardinali | 4 |
| Dimensione componenti | 49 / 6 / 4 / 2 |
| Raccordi senza corrispettivo inverso | 0 |
| Segnalazioni di posizionamento ciclico | 8 (4 coppie) |

Le 8 segnalazioni non costituiscono 8 guasti indipendenti: ogni incompatibilità viene ritrovata nei due sensi. Sono **quattro coppie**, tutte con differenza verticale di **2 metatile = 32 px**.

| Coppia di mappe | Riferimenti (gruppo:mappa) | Delta osservato |
| --- | --- | --- |
| Ciclamipoli ↔ Percorso 117 | (0,2) ↔ (0,32) | +/−2 metatile in Y |
| Percorso 108 ↔ Percorso 109 | (0,23) ↔ (0,24) | +/−2 metatile in Y |
| Percorso 111 ↔ Percorso 112 | (0,26) ↔ (0,27) | +/−2 metatile in Y |
| Percorso 111 ↔ Percorso 113 | (0,26) ↔ (0,28) | +/−2 metatile in Y |

## Interpretazione

Queste discrepanze sono risultati del **modello di posizionamento globale**, non prove di bug nel gioco originale. La decompilazione impiega un buffer locale e riempie solo le connessioni attive attorno alla mappa corrente (\`InitBackupMapLayoutConnections\`). Non richiede che l'intero mondo sia un unico atlante euclideo perfettamente consistente.

**Non modificare le coordinate della ROM per nascondere la discrepanza.** Invece:
1. conservare gli offset originali per ogni transizione e usare la mappa attiva come ancoraggio;
2. costruire un assemblaggio locale delle mappe visibili nella camera estesa;
3. quando un ciclo produce due posizionamenti incompatibili della stessa mappa, documentare il caso e scegliere in base al collegamento che il gioco sta realmente attraversando;
4. verificare la composizione con sequenze di movimento reali e screenshot mGBA;
5. limitare le superfici extra a decorazione non interagibile, lasciando invariati warp, collisioni e script.

Nessuna di queste contromisure è ancora stata implementata nel renderer runtime.

## Codice e test

- \`research/rom_audit.py\`: parser read-only e verifica delle connessioni.
- \`tests/test_rom_audit.py\`: sei test su ROM GBA sintetiche, senza dati Nintendo.
- \`.github/workflows/research.yml\`: CI sui test sintetici e controllo dei CSV.
- \`research/validate_catalog.py\`: validazione dei 518 record, 307 interni e 12 eccezioni.

## Fonti

- https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c
- https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h
- https://github.com/pret/pokeemerald/blob/master/data/maps/map_groups.json
