# Emerald HD — Estensione ObjectEvent nella viewport 480×320

Data: 17 novembre 2026. Stato: **diagnosi e design**, non implementazione di NPC mobili dopo la rimozione da parte della ROM.

## Evidenza originale

Fonte upstream: https://github.com/pret/pokeemerald/blob/master/src/event_object_movement.c

- `TrySpawnObjectEvents` crea eventi soltanto nella finestra calcolata dalle coordinate del giocatore e dai template della mappa.
- `RemoveObjectEventIfOutsideView` rimuove l'evento quando sia la posizione attuale sia quella iniziale escono dalla finestra.
- `UpdateObjectEventsForCameraUpdate` esegue aggiornamento coordinate, spawning e rimozione.
- `include/constants/global.h` definisce `OBJECT_EVENTS_COUNT 16` (compreso il protagonista).

ROM BPEI italiana del progetto (SHA-1 in AGENTS.md):
`local-output/npc-route117/capacity_audit.py` legge esclusivamente il catalogo originale e calcola:
- Percorso 117 (0:32), 24 template;
- finestra HD larga 30 metatile e alta 20: fino a 18 template nello stesso rettangolo;
- in quel rettangolo 16 template hanno flagId=0; gli altri due hanno flag 1022 e 17.
Questi sono **potenziali**, non 16 NPC attivi verificati: altri vincoli (eventi, collisioni, risorse, flag) possono ridurre il numero effettivo.

## Due design e decisione

**A: allargare la finestra nel core principale.**
Richiede patch dei confronti di spawn/despawn, aumento sicuro della capacità di `gObjectEvents`, gestione `gSprites`, dei record e di tutti gli utenti della dimensione originale.
Svantaggio decisivo: NPC attivi in più consumano RNG, modificano collisioni, script e incontri allenatori. Si perde la garanzia originale-first sul gameplay. Non applicare alla partita principale.

**B: esecuzione ombra isolata, solo presentazione (scelta di riferimento).**
Mantenere il core mGBA principale inalterato; avere una simulazione separata degli eventi del campo esteso, alimentata solo da template, geometria e condizioni originali, con movimenti elaborati dalle regole autentiche dell'engine in una seconda esecuzione/sandbox. La simulazione esterna non deve scrivere RAM, RNG, save, core o input del gioco principale. I pixel nella viewport nativa devono provenire solo dal core principale; all'ingresso/uscita della zona stock serve una regola di handoff che privilegi lo stato reale e non duplichi NPC.

Non confondere una simulazione controfattuale di NPC mai caricati dal core originale con una *registrazione* del gioco originale: i movimenti casuali di quegli NPC non esistono nella timeline stock e non possono essere verificati frame per frame contro una controparte inesistente.

## Contratto per eventuale prototipo

1. Prima registrare su Percorso 117, Ciclamipoli e Cuordilava il numero di NPC attivi, i flag, la posizione dell'avatar e il valore RNG stock.
2. Riprodurre almeno 180 frame con identità RGB **esatta** nell'area 240×160 e confronto dell'intero stato di gioco importante (RAM/RNG/flag, non soltanto pixel).
3. Calcolare il numero di oggetti attivi richiesti per ogni finestra HD e testare i casi superiori a 16, senza scrivere nel pool originale.
4. Separare NPC originari da eventi speciali, allenatori, link player e personaggi con script; mai generare un evento da un template senza validare il relativo flag.
5. In caso di ambiguità (cross-map, scripts, handshake, mappe dinamiche), non proiettare lo sprite: nessun pixel inventato.
6. Testare camminata, inversione, rientro nella visuale nativa, warp, menu, lotta, salvataggio/caricamento e reset; mantenere invariato lo stock.
7. Solo dopo test indipendenti e riproducibili installare una build, conservando il binario precedente.

## Stato della build corrente

Il renderer corrente mostra e anima correttamente gli `ObjectEvent` caricati, compresi gli NPC mobili del Percorso 117, e può recuperare pose autentiche degli NPC fermi già osservati. **Non** amplia l'esecuzione dell'engine per gli NPC mobili rimossi dal culling. Non dichiarare completata questa funzione.

Riferimenti locali: `local-output/npc-route117/npc-motion-exact-report.json`, `independent-probe-shared.log`, `route117-deployment.json`.
