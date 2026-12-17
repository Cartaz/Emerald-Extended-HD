# Smeraldo HD — NPC mobili sul Percorso 117 e save italiano completato

**Checkpoint locale, 17 novembre 2026.** Viewport prodotto: 480×320; rendering 4K proporzionale a 6,75×. ROM personale BPEI non modificata.

## Partenza originale riproducibile

Sorgente esterna: [Pokémon Emerald Five Star Save File (Italian) su Project Pokémon](https://projectpokemon.org/home/files/file/5599-pok%C3%A9mon-emerald-five-star-save-file-italian/), pubblicato il 21 febbraio 2025. Il file, da 131.088 byte (Flash128 + RTC), è conservato in `Salvataggi_privati/zone-seeds/Lega_Completa_ITA.sav` con SHA-256 `1a305ee9ad19f5b75197a67a175352814ab0b0dfa16cbb44ed6451763037f8b3`. Settori Flash validi, flag Lega conclusa e 8 medaglie, 8/8 MN in Borsa; squadra di sei Pokémon con checksum individuali validi. La squadra ha già Volo, Surf e Flash; le altre MN sono da insegnare, se servono, tramite le regole del gioco originale.

Avvio stock mGBA con salvataggio e ROM BPEI: **PASS**, mappa `10:5` (Centro Pokémon Ciclamipoli). Confronto stock/HD ai frame 1450–1629: **180/180 PASS**, zero mismatch RGB nel centro GBA. Questo è un **seed operativo di terze parti**, non una prova che i suoi eventi di storia siano stati ottenuti senza trucchi.

Il replay autonomo `local-output/npc-route117/from-complete-to-route117.txt` usa solo A e frecce, senza save-state, teleport, patch o modifica di RAM. Passaggio Centro Pokémon → Ciclamipoli `0:2` al frame **1518**, quindi Ciclamipoli → Percorso 117 `0:32` al frame **2331**. Il giocatore è realmente in `0:32` al frame 2600 alle coordinate di salvataggio (56,8). Connessioni ROM reciproche: `0:14` Mentania ⇄ `0:32` Percorso 117 ⇄ `0:2` Ciclamipoli. La visita a Mentania non è ancora dimostrata in questo replay.

## Diagnosi: due false condizioni di sicurezza

Il renderer richiedeva `gObjectEvents[0].mapNum/mapGroup == activeMap`. Sulla transizione senza warp il gioco originale mantiene a volte il valore **della mappa precedente** nel solo ObjectEvent del giocatore: al frame 2600 quel campo è `0:2`, mentre il `SaveBlock1` autentico, la mappa corrente e gli ObjectEvent degli NPC indicano `0:32`. La condizione scartava erroneamente tutti gli NPC sul percorso. La verifica indipendente di `local-output/npc-route117/object-event-probe-2600.txt` dimostra tre ObjectEvent attivi con `Sprite` valido, di cui almeno uno con movimento.

La seconda condizione imponeva `abs(OAMscreen - Spriteworld)<=256`. Dopo un passaggio di mappa continuo, l'origine di `Sprite.x/y` può essere ancora riferita al layout precedente pur essendo la loro **distanza relativa** corretta. Quel limite impediva il disegno di sprite autentici. La posizione finale è invece derivata da `OAM_player + (Sprite_NPC - Sprite_player)` e sempre ritagliata alla viewport HD fuori dai 240×160 nativi.

### Soluzione

In `research/native/hd_npc.h`, `sm_npc_live_base` ora controlla il map ID **del SaveBlock1 originale**, acquisito dal puntatore IWRAM/ EWRAM validato, e la corrispondenza `ObjectEvent.playerCoords = SaveBlock1.playerCoords + (7,7)`. Mantiene obbligatori i flag di oggetto attivo, `localId=255`, mappa e coordinate autentiche. Non pretende la coincidenza del campo `mapNum` persistente dell'ObjectEvent del giocatore.

Per la camera è stata rimossa la soglia sull'offset *assoluto* fra OAM e Sprite del giocatore: la posizione viene calcolata dai differenziali relativi tra due Sprite originali, con controllo di range sugli Sprite, collegamento ObjectEvent→Sprite e frame/VRAM/palette verificati. Non crea o muove NPC nello stato del gioco e non altera collisioni/eventi.

Sono state considerate una patch su ogni collegamento ROM e la correzione dell'invariante comune sullo stato vivo; adottata la seconda perché risolve la classe di transizioni senza una tabella di eccezioni.

## Evidenze e regressioni

- **Percorso 117 al frame 2600:** 0 NPC HD extra nella precedente build; 3 NPC HD extra nella candidata. Sono **589 pixel RGB aggiunti**, tutti fuori dal rettangolo originale 240×160 e in bounding box `(88,57)-(135,198)`; nessun altro pixel cambia. `local-output/npc-route117/stage-pixel-regression.json`.
- Gli sprite k1, k2, k3 provengono dai veri ObjectEvent della mappa e da frame OBJ VRAM/palette validati; un NPC non presente nel runtime non viene fabbricato dal suo template ROM.
- **Animazione/movimento**: lo sprite k2 è stato osservato alla posizione HD `(88,168)`, poi `(104,168)` e `(104,152)` nel replay invariato, e il comando di animazione cambia. Evidenza `local-output/npc-route117/npc-motion-witness.json`.
- **Ritaglio originale e animazioni**: ai frame 2500–2679 il QA stock indipendente registra **180/180 PASS**, 0 differenze pixel RGB, 0 frame camera non registrata, 0 cambi scena inattesi. `qa-moving-route117/report.json`.
- **Confine Ciclamipoli/Percorso 117**: ai frame 2290–2469 il QA stock indipendente registra **180/180 PASS**, 0 differenze nel centro GBA e **un cambio mappa autentico**. `qa-seam-route117/report.json`.
- **Geografia durante attraversamento**: `qa_transition_torture`, frame 2250–2730 = **481 frame, 1 cross-map, 0 anomalie**, `geography-test/report.json`.
- **Regressione Cuordilava**: 153.600 pixel di viewport identici fra build precedente e candidata (0 pixel cambiati), stessi 3 NPC extra / 559 pixel elaborati nel checkpoint verificato.
- Suite senza ROM commerciale `python -m unittest discover -s tests -q`: **196/196 PASS**. Aggiunta simulazione C per SaveBlock1 `0:32` con ObjectEvent giocatore ancora `0:2`; riconoscimento invalido se cambiano coordinate, localId, mappa o puntatore non verificato.
- `research/object_event_runtime_probe.c` accetta ora tanto Flash128 quanto Flash128+16 bytes RTC e continua a essere di sola lettura; il logging di sondaggio provvisorio è stato rimosso dai sorgenti.
- Non sono stati modificati ROM, flag, salvataggi canonici, mappe o core; la cache conservativa per NPC fermi già osservati rimane invariata.

## Stato e limiti

Questa correzione recupera **NPC vivi e mobili già caricati dal motore GBA**, quando la viewport HD li include al di fuori dell'area originaria. Non ricostruisce gli NPC mai caricati, non prevede il moto futuro degli NPC rimossi dal core e non certifica tutte le animazioni (meteo/riflessi, script e pose dinamiche speciali). Gli NPC incontrati dal giocatore dentro il centro GBA rimangono pixel originali di mGBA, non ridisegnati dall'HD. Non dichiarare il Percorso 117 completamente esplorato né il ritorno Mentania raggiunto senza replay autenticato.

Questi gate sono **locali e campionari**: la successiva estensione deve testare NPC in attraversamenti adiacenti, ricaricamenti A↔B, visibilità condizionale e range di mappa ampi prima di estendere la stessa politica.
