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

## Navigazione di ritorno senza teletrasporto (proposta separata)

**Limite del controller, non del gioco:** il primo pilot di warp favorisce esclusivamente le destinazioni `ZoneMap.entered == false`. Dopo aver visitato una casa, la porta di ritorno conduce normalmente a una mappa già visitata (l'esterno): la policy corrente esclude tale uscita e può interrompere l'intera ricognizione pur lasciando altri interni inesplorati.

**Comportamento originale:** la destinazione di un `WarpEvent` si realizza soltanto passando attraverso il normale gioco e leggendo la destinazione del nuovo `MapHeader` (riferimento `pret/pokeemerald`, `field_control_avatar.c`, revisione originale indicata sopra). Un presunto "ritorno" dedotto dal solo grafo statico non basta.

**Correzione lato controller (opt-in, nessuna modifica gameplay):** dopo un vero cambio di `group:number`, memorizzare la mappa sorgente come **genitore osservato** solo per il nuovo `ZoneMap`. Esplorare prioritariamente destinazioni ancora non visitate; esaurite quelle, consentire una sola traversata di ritorno al genitore attraverso un evento warp/collegamento **originale realmente presente**, con normali input direzionali e verifica del vero ID di destinazione. Registrare il ritorno solo a seguito di un nuovo cambio di mappa reale. In assenza di uscita, lasciare `IN_PROGRESS` e non modificare salvataggi, eventi, ROM o coordinate.

L'accesso agli altri ambienti resta subordinato alle loro reali condizioni di gioco, a screenshot autentici e alla parità stock.

## Terza prova BPEI: blocco riprodotto nel ritorno di zona

[Run originale Z01 #41933821983](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41933821983): 313 movimenti, 84 coppie PNG già presenti con identici hash, un vero collegamento cardinale `0:9 → 0:16`, parità stock campionaria PASS. **0** eventi warp raggiunti o tentati, nonostante le **59** ipotesi di approccio nella zona. Il controller, ormai in `0:16`, ha terminato `frontier_exhausted_or_unreachable` a `(3,17)`; la Route101 non contiene un warp utilizzabile verso gli interni previsti, mentre il ritorno cardinale a `0:9` veniva escluso dalla policy `dest.entered`.

Questa è una prova del **limite del controller**, non della raggiungibilità degli interni. Il backtracking proposto sopra è motivato da questo run: prima riprodurre un ritorno reale `0:16 → 0:9` (se consentito dal gioco BPEI) usando normali movimenti, poi tentare i warp di Albanova. Il ritorno si considera verificato soltanto al cambio di ID letto nel core originale; le fotografie sono ammesse unicamente sui tile effettivamente raggiunti.
