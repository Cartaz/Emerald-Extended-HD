# Baseline originale: passaggi tra mappe Hoenn in sopralluogo

**Ambito**: estendere esclusivamente la selezione dei tasti joypad per provare i collegamenti **nella stessa zona** in Pokémon Smeraldo italiano BPEI. Non cambia né ROM né core mGBA, mappe, collisioni, warp, salvataggi o rendering.

## Evidenza originale preesistente

- ROM BPEI verificata SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. `research/rom_audit.py::read_connections` legge dalla ROM originale le `MapConnection` direzionali (codici 1 SUD, 2 NORD, 3 OVEST, 4 EST), destinazioni e offset, non una mappa inventata. L'inventario di 518 mappe e 134 connessioni cardinali è statico, NON dimostra che un personaggio possa attraversarle.
- Il riferimento di implementazione originale `pret/pokeemerald` (master, ispezionato il 4 novembre 2026), `src/fieldmap.c`: `InitBackupMapLayoutConnections` (intorno alla riga 124) usa i collegamenti direzionali reali, `CanCameraMoveInDirection` (intorno alla riga 566) consulta i limiti e `CameraMove` (intorno alla riga 606) gestisce gli attraversamenti. `SetPositionFromConnection` (intorno alla riga 580) applica gli offset secondo la direzione. Sorgente: https://github.com/pret/pokeemerald/blob/731ad5bfd6e6f265508d0efcca0ba42f9dcf5881/src/fieldmap.c (revisione `731ad5bfd6e6f265508d0efcca0ba42f9dcf5881`)
- L'emulatore attuale `fieldwork_zone_autopilot.h` usa `zone_choose()` solo per i candidati `outside_frontier` della mappa corrente, poi termina con `frontier_exhausted_or_unreachable`. L'evento `ZONE_DONE` con quel motivo NON significa che l'intera zona (o il perimetro fisico) sia completa. Questo è un limite dell'agente di osservazione, **non un difetto del gioco originale**.
- Il run autenticato originale `41881375258` ha osservato 1.128 movimenti in Z01, Z18, Z19 e 504 coppie PNG; nelle altre 17 zone non dispone ancora di partenze autenticate. Per Z01 sono già stati osservati durante il replay manuale i passaggi fra `0:9` Albanova e `0:16` Percorso 101, senza però esplorare in modo esaustivo `0:10` (OldaleTown).

## Ipotesi circoscritta da verificare live

Una volta esauriti i punti di frontiera statica raggiungibili **nella mappa corrente**, il controller può usare l'elenco originale di connessioni per tentare normali movimenti di uscita da tile di bordo libere verso una **mappa ancora non osservata, ma appartenente alla stessa zona**. La procedura resta bloccata se il gioco non conferma il cambio reale di `group:number`. Una connessione statica non è una prova di warp raggiungibile. Nessuna uscita viene falsificata e nessuna ricognizione viene dichiarata completata.

## Vincoli di implementazione

1. Ricostruire le candidate da ROM BPEI autenticata in memoria; calcolare l'intersezione delle coordinate e scartare bordi staticamente solidi. Le coordinate sono **indicazioni**, possono essere dinamicamente invalide.
2. Rendere la navigazione tra connessioni **opt-in** (`SM_ZONE_LINK_EXPLORE=1`) ed esclusiva dei job di sopralluogo, non del binario SDL normale.
3. Consentire al controller esclusivamente pressioni dei quattro tasti direzionali già supportati, con gli stessi timeout, verifiche e blocchi di `zone_choose`. La posizione osservata in EWRAM deve appartenere all'inventario della zona.
4. Annotare ogni connessione tentata, ogni blocco e ogni vero cambiamento di mappa. Conservare screenshot solo dei movimenti verificati verso bordi previsti; evitare acquisizioni fantasma durante transizioni.
5. Test ROM-free della matematica di intersezione, dei casi senza collegamenti e dei formati di piano. Compilazione pinned mGBA e poi una **sola zona** live (Z01) prima di abilitare altre.
6. Se la geometria o il cambiamento runtime non è confermato, report `IN_PROGRESS`/`BLOCKED`; non `COMPLETE_VERIFIED`.

**Nessuna nuova osservazione del gioco è dichiarata da questa baseline.**

## Prima prova BPEI e correzione del transitorio (verificato il 4 novembre 2026)

Esecuzione autenticata, **solo Z01**: https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41898989708

Il workflow è terminato correttamente, il core italiano originale mGBA ha prodotto **293 reali cambi di posizione**, **76 coppie PNG perimetrali** in **2 mappe** (`0:9`, `0:16`), e **PASS 12/12** frame per confronto stock campionario. Il controller ha usato `same_zone_link_exploration=true`; il piano ROM ha trovato **24 punti di uscita statici** su **8 connessioni direzionali**. Però il controller ha registrato **0 collegamenti verificati**, **0 bloccati** e terminazione `exited_assigned_zone`: questa esecuzione **NON** prova che il passaggio a una nuova mappa sia riuscito.

**Ipotesi tecnica**: durante un passaggio cardinale la posizione SaveBlock1 può trovarsi temporaneamente oltre la dimensione del layout sorgente, prima che il nuovo ID mappa diventi stabile. L'implementazione precedente terminava immediatamente alla prima coppia `group:number, x:y` apparentemente fuori inventario. L'interpretazione *transitorio durante il cambio mappa* **non è ancora dimostrata**, quindi non va dichiarata come comportamento BPEI accertato.

**Correzione strettamente nell'osservatore/joypad**: solo quando un collegamento cardinale **già selezionato** è pendente, sospendere i tasti e attendere al massimo 180 frame che il **vero** ID di mappa osservato torni valido. Registrare la corrispondente `INPUT_UP` nello script di replay stock, `LINK_TRANSITION_PENDING` e — soltanto al mutamento originale verso la destinazione prevista — `LINK_VERIFIED`. Se la nuova destinazione resta non confermata, chiudere con `link_destination_not_verified`, senza screenshot finti, né completion claim. In assenza di un collegamento pendente, la policy precedente di uscita non verificata resta invariata.

Serve una seconda esecuzione live Z01 con questo fix prima di considerare confermati accesso a `OldaleTown` o nuovi passi in `Route101`.

## Seconda prova: collegamento confermato, successiva uscita non identificata

Run autentico https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41930760462, ROM BPEI stock mGBA 0.10.5: **313** cambi di coordinate, **84** coppie originali/HD dello stesso frame, **PASS** sul confronto indipendente di **12/12** frame campionati. Due mappe osservate, `0:9` e `0:16`. Un unico collegamento verificato tramite cambio `group:number` del processo originale, `0:9` → `0:16` al frame **27643**, dopo un `LINK_TRANSITION_PENDING` al frame **27642**.

Successivamente il controller è uscito con `exited_assigned_zone`, segnalando `0:16` come ultima mappa della zona corrente. **Non conosciamo ancora l'identità o la persistenza della posizione successiva**: l'evento FINISHED storico conserva il nome della mappa *precedente*, e non i campi `group:number` letti nel frame che provoca l'interruzione. Non si può dedurre che un'altra città sia stata raggiunta, né considerare esaurito il perimetro.

Questo giustifica un *audit minimale dell'osservatore*: quando l'ID mappa reale non appartiene alla zona, riportare numericamente quell'ID come candidato e attendere fino a 180 frame **senza premere tasti** per escludere un transitorio. Dopo il timeout rifiutare l'accesso non verificato. Nessuna alterazione del gioco, nessuna scrittura RAM e nessuno screenshot per stati non osservati.
