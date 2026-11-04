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

## Seconda modifica separata: tentativo runtime opt-in, mai accesso presunto

Dopo la generazione statica, un controller a parte può essere attivato **soltanto** con `--follow-warps` o `follow_warps: true` nella richiesta validata. Non parte con il normale coordinatore 20-zone. Per ogni sorgente BPEI e destinazione assegnata, usa BFS unicamente su tile di approccio staticamente libere, poi invia la pressione joypad originale verso il tile del `WarpEvent`. La priorità è avvicinarsi da sud premendo NORD, come richiesto da molte porte originali; le altre direzioni restano tentativi espliciti e non dimostrati.

L'autopilota attende **180 frame senza nuovi input** dopo l'azione; solo un cambio `group:number` letto dal core mGBA al destinatario ROM dichiarato produce `WARP_VERIFIED`. Altrimenti emette `WARP_NOT_CONFIRMED` e non riutilizza quella stessa ipotesi di ingresso nella sessione. Se incontra un EWRAM temporaneamente invalido, attende con i tasti rilasciati e si arresta senza inventare visite se la destinazione non viene verificata. Lo script completo dei tasti alimenta il confronto stock indipendente sui frame effettivamente fotografati. Lo stato di mappa resta sempre `IN_PROGRESS`, mai `COMPLETE_VERIFIED` automaticamente.

**Gate di rilascio**: prima test numerici ROM-free di parser e BFS, test C original-core per `WARP_VERIFIED` e timeout, compilazione mGBA upstream 0.10.5; poi **esattamente un** esperimento live Z01 e audit dei PNG. Non attivare su 20 zone in parallelo finché la prova Z01 non documenta un nuovo ingresso autentico. La nuova navigazione non cambia il mondo di gioco: gli eventi vincolati, i puzzle, le MN e i trigger dinamici possono restare inaccessibili.

## Conferma BPEI prima del pilot porte/scale

La prova autenticata [Z01 #41932849994](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41932849994), senza tentativi warp, ha **successo**: 313 cambi di coordinate effettivi, 84 coppie di screenshot autentiche (coincidenti negli hash con il run precedente), un collegamento cardinale `0:9 → 0:16` confermato nel core originale, stock 12/12 frame campionati PASS. La ROM ha restituito **27 eventi warp pertinenti** con **59 approcci numerici possibili** all'interno di Z01. Questo convalida la lettura statica su BPEI ma NON dimostra l'accesso ai relativi interni.

Il precedente `exited_assigned_zone` era un falso arresto: al frame 28482 l'osservatore ha visto l'ID temporaneo `0:0, (0,0)`, e già al frame 28483 ha osservato nuovamente `0:16, (3,17)`. L'ID transitorio **non** costituisce una visita a Petalburgo, tanto meno prova di teletrasporto. Il controller attuale termina `frontier_exhausted_or_unreachable` solo dopo aver gestito questa oscillazione con input fermo.

Il nuovo opt-in porte/scale sarà sottoposto alla prova Z01 prima di autorizzare altri job.
