# Original-first: localizzazione dei warp BPEI per ricognizioni Hoenn

## Fonte e limiti

Revision originale decompilata [pret/pokeemerald `731ad5bfd6e6f265508d0efcca0ba42f9dcf5881`](https://github.com/pret/pokeemerald/blob/731ad5bfd6e6f265508d0efcca0ba42f9dcf5881/include/global.fieldmap.h), `include/global.fieldmap.h`:
- `MapHeader.events` è il secondo puntatore di `MapHeader` (offset +4).
- `MapEvents.warpCount` è un byte all'offset +1, il puntatore `MapEvents.warps` è a +8.
- `WarpEvent` ha 8 byte: `s16 x,y`, `u8 elevation`, `u8 warpId`, `u8 mapNum`, `u8 mapGroup`.

Nel gioco originale [`src/field_control_avatar.c`](https://github.com/pret/pokeemerald/blob/731ad5bfd6e6f265508d0efcca0ba42f9dcf5881/src/field_control_avatar.c), `GetWarpEventAtPosition` confronta coordinate ed elevazione, e `TryDoorWarp` gestisce condizioni ulteriori, inclusa la direzione NORD sulle porte: la presenza di un warp in ROM **non implica** che il giocatore possa entrarvi. Gli script, l'elevazione, gli NPC, la progressione degli eventi e l'interazione restano determinanti.

## Baseline osservata prima della modifica

L'ultimo run Z01 autentico [41930760462](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41930760462) ha percorso 2/15 mappe, effettuato 313 movimenti reali, catturato 84 coppie di screenshot originali/HD e confermato un solo passaggio *cardinale* `0:9 → 0:16`; nessun ingresso in casa, laboratorio o Centro Pokémon risulta verificato in questa fase. Il percorso di ricognizione attuale usa soltanto i collegamenti cardinali, non pianifica gli eventi warp (porte, scale, ingressi).

## Modifica ammessa

Creare un **inventario numerico ROM-statico** dei soli warp diretti tra mappe appartenenti alla stessa zona, includendo coordinate, destinazioni e approcci cardinali da tile libere. Inizialmente usarlo per pianificare i sopralluoghi: **non** segnare un evento warp come percorso, non produrre screenshot e non premere pulsanti automaticamente fino a una distinta implementazione verificata del controller. Non effettuare alcuna scrittura alla ROM, ai salvataggi o alla memoria del gioco.

Il parser deve rifiutare overflow e puntatori errati, saltare le destinazioni dinamiche non risolte, non consultare mappe non assegnate per spacciarne la visita e includere test senza materiale protetto. Il riferimento pret è comportamentale; la corrispondenza degli offset con l'effettiva BPEI dev'essere verificata dalla ROM autenticata in Actions prima dell'uso operativo.
