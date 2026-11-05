# Prova originale-first: accesso a nuove zone tramite il menu Volo

**Ambito e stato** — diagnostica protetta del normale menu Volo di Pokémon Smeraldo italiano BPEI; NON modifica il gioco, non realizza teleport, non scrive salvataggi e non dimostra nuove visite finché mGBA stock non registra il cambio reale `group:number`. Prima di cambiare qualunque replay, acquisire immagini originali temporanee della schermata del menu da una sequenza già confermata.

## Evidenza riproducibile precedente

- ROM autenticata BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, mGBA originale versione `0.10.5`, avvio via ROM in memoria nel workflow privato. Non esistono permessi per pubblicare ROM, save, chiavi o stato di mGBA.
- Il replay originale versionato `research/replays/2026-11-02_albanova_ci_perimeter.txt` raggiunge prima `26:31` al frame circa 1950, `26:4` al frame circa 6690, e `0:9` Albanova al frame circa 12570, utilizzando normali pressioni dei pulsanti dal salvataggio avanzato sigillato. Questo è stato osservato in run autenticati precedenti, inclusa `41987338458` (https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41987338458). La sequenza già eseguita *potrebbe* usare il menu Volo, ma la posizione esatta del cursore e i frame non sono ancora stati verificati visualmente.
- Sorgenti ufficiali di comportamento: `pret/pokeemerald` upstream (interazione con le mosse e viaggio standard, NON indice di patch per BPEI) e `research/mgba_sdl_world.c` del progetto. Quest'ultimo accetta `--snapshot/--snapshot-frame`: salva uno stato visuale HD RGBA, con l'originale 240×160 in crop centrale. Solo PNG originali crop 240×160, accompagnati da frame e hash, possono essere conservati in **artifact temporanei privati**, non in cartelle di sopralluogo dei perimetri.
- Distinzione obbligatoria: screenshot di un menu = diagnostica d'interazione; NON screenshot perimetrale, NON spunta della checklist, NON nuova mappa verificata.

## Protocollo diagnostico e consenso

1. Eseguire esclusivamente nel workflow GitHub Actions di repository privata con `EMERALD_ROM_AES256_KEY_B64`, la busta cifrata già autorizzata e il salvataggio sigillato esistente. AES-GCM e SHA1 verificati con `verified_rom`; decrypt Save solo in directory privata del runner; ROM passata su stdin anonimo. Never print ROM, key, private save or emulator raw logs.
2. Ricompilare il core mGBA 0.10.5 e `research/mgba_sdl_world.c` senza modifiche ai meccanismi di gioco.
3. Caricare sempre lo **stesso salvataggio** e gli **stessi input originali**. Acquisire crop autentici nei frame selezionati durante i menu (`7800`–`12000`), convertendoli da buffer RGBA originale 960×640 con Pillow, validando dimensioni, hash e identità di sequenza. Non effettuare scouting automatico o fotografie fuori perimetro negli artifact di ricerca ordinari.
4. Successivamente, e solo dopo aver localizzato il menu sulla base delle schermate stock, costruire **nuovi replay di soli normali tasti joypad** per una diversa città già sbloccata nel salvataggio. Confrontare frame, identificativo mappa e vista stock in un secondo processo; rifiutare qualsiasi risultato senza mappa effettivamente raggiunta. Non usare accessi Fly verso luoghi non ancora visitati in partita.
5. Per ogni nuova zona raggiunta, salvare solo replay riproducibile e prova numerica originale, così da attivare i rispettivi worker. Un replay di partenza non equivale a una mappa completamente esplorata. Le zone con accesso negato restano `BLOCKED_ACCESS`.

## Requisiti dei test

- Lo script di diagnostica Python deve essere importabile e testabile senza file Pokémon, AES secrets e stato di gioco.
- Un crop originale deve essere 240×160; hash e frame espliciti; nessun ROM/save o file RGBA grezzo nell'artifact caricato.
- Il workflow deve avere soltanto l'attivazione manuale **oppure** il push esplicito del solo `fieldwork-control/fly-menu-probe.json` validato con schema e modalità consentita (`scan` o `variants`), senza trigger su modifiche al codice; non avviare 20 job e non modificare `fieldwork-control/launch.json`. Il controllo non esiste nel branch di proposta: va creato su `main` solo dopo test e merge riusciti.
- Se l'azione non supera l'original-core boot/CI, terminare senza alcuna asserzione di progresso.

## Risultato original-first della scansione (5 novembre 2026)

Run protetto riuscito: https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/42032897642, artifact privato `bpei-original-fly-menu-seven-frames`. Sette PNG 240×160 prodotti da autentico mGBA 0.10.5 in frame 8600, 9400, 9900, 10300, 10800, 11400, 11900; tutti corrispondono agli SHA-256 del manifest e al medesimo replay `2026-11-02_albanova_ci_perimeter.txt`. Lo screen frame **10800** mostra **VOLO per dove?** e **PARCO LOTTA** sulla mappa di Hoenn; il frame **11400** mostra il cursore spostato verso il sudovest, coerentemente con l'input originale `11050 32` (`LEFT` tenuto fino al release `11150 0`).

Nel codice originale `pret/pokeemerald`, revisionato `731ad5bfd6e6f265508d0efcca0ba42f9dcf5881`, `src/region_map.c` contiene `ProcessRegionMapInput_Full` (linee ~648–687: `JOY_HELD(DPAD_LEFT/RIGHT/UP/DOWN)`) e `CB_HandleFlyMapInput` (linee ~1951–1977, `MAP_INPUT_A_BUTTON` solo se `MAPSECTYPE_CITY_CANFLY` oppure Battle Frontier). Fonte originale: https://github.com/pret/pokeemerald/blob/731ad5bfd6e6f265508d0efcca0ba42f9dcf5881/src/region_map.c. Il sorgente inglese indica il contratto comportamentale, mentre l'evidenza runtime italiana è fornita dai frame appena acquisiti.

### Seconda prova mirata (senza teleport)

Ora è legittimo generare variazioni **soltanto del normale intervallo in cui il D-pad è tenuto su SINISTRA**:

- Replay di ingresso originale IMMUTATO fino al frame 11050; sostituire soltanto `11150 0` (rilascio del tasto sinistra) con un release tra `11075` e `11230` incluso, lasciando invariati gli altri eventi fino a `12308 0`; ignorare il resto dei movimenti post-Volo così non alterano l'osservazione.
- Nel processo mGBA originale catturare la mappa di scelta al frame `12280` (prima della conferma A) e osservare **senza ulteriori tasti** il primo identificativo di mappa reale dopo il frame 12300, sino al frame 16000. Un risultato validato numericamente indica al massimo un **accesso potenziale per un futuro replay**, non una visita certificata.
- Le nuove destinazioni non possono essere inventate: se il cursore è su mare o destinazione non abilitata, A non produce alcuna nuova mappa e la variante viene registrata `NOT_CONFIRMED`. Se arriva una mappa diversa, riprodurre nuovamente gli input in mGBA stock e poi compiere sopralluogo di quella zona con le regole originarie.
- Ogni variante parte dalla STESSA copia autenticata Flash128; nessuna scrittura SRAM/ROM/RAM, nessun salvataggio autoprodotto e nessun screenshot diagnostico nella cartella perimetrale.

## Terza fase: selezione delle destinazioni con la griglia ORIGINALE di Hoenn

L'esperimento autenticato https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/42034554146 ha eseguito 10 variazioni dell'input SINISTRA. **Solo il replay originale di 100 frame è arrivato ad Albanova `0:9`; gli altri 9 hanno prodotto `NO_CONFIRMED_MAP_CHANGE`.** Le dieci schermate originali (artifact `13417658064`) mostrano il cursore sopra mare o percorsi, non sulle icone delle città. Nessuna zona aggiuntiva è stata raggiunta e nessun perimetro è certificato. Non ripetere quel sweep alla cieca.

La decompilazione originale `pret/pokeemerald` alla revisione `731ad5bfd6e6f265508d0efcca0ba42f9dcf5881` contiene le posizioni di 16 centri abitati e del Parco Lotta in `src/data/region_map/region_map_sections.json`: https://github.com/pret/pokeemerald/blob/731ad5bfd6e6f265508d0efcca0ba42f9dcf5881/src/data/region_map/region_map_sections.json. Le coordinate sono indicate in **caselle** 8×8 della mappa interna, non pixel del frame. La lettura del menu nei fotogrammi BPEI originali precedenti ha confermato `PARCO LOTTA` selezionato attorno al frame 10800, corrispondente alla casella `(22,12)`.

Il codice di gioco `src/region_map.c`, nella stessa revisione, `ProcessRegionMapInput_Full` linee ~648–687 e `MoveRegionMapCursor_Full` linee ~691–725, effettua un passaggio di **una casella** quando riceve direzione tenuta durante il menu, dopo il proprio timer animazione. Un tasto premuto una volta e rilasciato per tempo sufficiente deve quindi provocare un singolo movimento di casella **nel gioco originale**, senza forzature. Le condizioni di Volo si verificano in `CB_HandleFlyMapInput` righe ~1951–1977: A viene accettato solo in città abilitate o Parco Lotta. I dati inglesi sono un riferimento di **comportamento**, e per ogni target la BPEI italiana va controllata sul frame del suo menu e sull'ID reale di destinazione dopo A.

### Contratto di prova fail-closed

- Copiare **senza modifiche** la sequenza originale autenticata fino al frame 10360 (fine apertura del menu Volo). Nessuna modifica alle istruzioni precedenti, ROM, salvataggio, RAM o coordinate. Confermare tramite una prima prova che il cursore parte da `(22,12)`.
- Da frame 11050, generare soltanto normali eventi `LEFT/RIGHT/UP/DOWN`, una singola pressione per casella e release immediato, distanziati di **almeno 12 frame**, puntando alle caselle di città realmente presenti nella tabella originale. Quando finiti, non inviare tasti fino all'A originale al frame 12300 con release al 12308.
- Fare sempre per **prima** la casella `(4,11)` Albanova e richiedere il vero cambio `0:9`, altrimenti interrompere la matrice senza fidarsi di alcuna destinazione. Le altre città potrebbero non essere abilitate nel salvataggio: registrare `NO_CONFIRMED_MAP_CHANGE` e non inventarne l'accesso.
- Ogni prova proviene dallo stesso Flash128 sigillato e mGBA originale 0.10.5. Uno screenshot autentico **diagnostico** al frame 12280 serve solo a identificare dove sia il cursore; la destinazione è provata **soltanto** dall'ID della mappa originale dopo A, osservato nel nuovo processo.
- I risultati di Fly **non sono screenshot perimetrali** e non costituiscono completamento. Solo un'eventuale destinazione osservata e replicata potrà diventare un normale replay di partenza per il worker della zona assegnata.
