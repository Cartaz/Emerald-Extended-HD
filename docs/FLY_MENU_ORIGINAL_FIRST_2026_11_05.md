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
- Il workflow deve avere soltanto l'attivazione manuale **oppure** il push esplicito del solo `fieldwork-control/fly-menu-probe.json` validato con schema `scan`, senza trigger su modifiche al codice; non avviare 20 job e non modificare `fieldwork-control/launch.json`. Il controllo non esiste nel branch di proposta: va creato su `main` solo dopo test e merge riusciti.
- Se l'azione non supera l'original-core boot/CI, terminare senza alcuna asserzione di progresso.
