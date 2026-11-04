# QA — sblocco legittimo degli avvii Z18/Z19 e generazione dei seed BPEI

**Data:** 4 novembre 2026. **Stato:** implementazione e test sintetici su branch; le nuove esplorazioni live necessitano di conferma da run GitHub Actions. **Nessuna delle 518 mappe viene dichiarata completa.**

## Baseline verificata prima delle modifiche

- Run fallito (crash import Python, 0 movimenti): https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41873194342
- Run live successivo: https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41873953037
- In quel run Z01 ha 271 movimenti tracciati, 76 coppie original/HD, 2 mappe con movimenti, 12/12 frame campionati con parità stock **nel metodo precedente**; rimane `IN_PROGRESS` e non `COMPLETE_VERIFIED`. Z18 è `BLOCKED_START_OR_NO_ACCESS` (partenza senza replay) e Z19 `NO_CONFIRMED_MOVEMENT` (in 26:31 ma nessuno spostamento dopo input).
- L'autentico replay BPEI `research/replays/2026-11-02_albanova_ci_perimeter.txt` precedentemente registrato nel run Z01 attraversa **26:31 (Battle Factory Lobby) al frame 1950** e **26:4 (Battle Frontier OutsideWest) al frame 6690**, come attestato dai marcatori `world-map-change` del runner originale. Questa è prova di ingresso nel core, NON di ricognizione dei loro perimetri.
- I job privi di seed devono poter chiudere `BLOCKED_START_OR_NO_ACCESS`; non dedurre collisioni fisiche dai soli input che non muovono il personaggio.

## Correzioni applicate

1. Aggiunti replay Z19 (primi 10 input, sino al frame **3870**) e Z18 (primi 22 input, sino al frame **6820**). Sono **prefissi identici**, senza eventi inventati, della traccia originale Z01. Questi replay tentano l'accesso normale, non usano teleport, cheat, riscritture RAM o ROM. **La capacità del controller di muoversi dopo l'attivazione va verificata su un nuovo run live prima di registrare visite.**
2. Aggiunto `SM_ZONE_VERIFY_ONLY=1`: il controller controlla soltanto 16 letture stabili di gruppo/mappa/coordinate nel core originale e termina, senza generare movimenti automatici.
3. Il wrapper mGBA 0.10.5 ora espone `--export-save` **solo con start verificato in modalità passiva**. Usa l'API *read-only* `core->savedataClone` di mGBA 0.10.5, valida 128 KiB, scrive solo un file privato nuovo `0600` in `$RUNNER_TEMP` (mai su Git). Esporta il Flash emulato; **non** attribuisce autenticità di un salvataggio di gioco al solo dump.
4. `research/zone_seed_authenticator.py` accetta un replay autenticato e salva il risultato solo se: il gioco risulta nella zona assegnata, il Flash128 contiene una **generazione completa e con checksum validi successiva** al salvataggio di partenza (richiede una normale azione *Salva* nel gioco), e un secondo boot indipendente da quel Flash torna su **stessa mappa e coordinate**, senza replay o savestate. Soltanto allora esegue la cifratura X25519/AES-GCM esistente usando il ricevitore autorizzato.
5. Il workflow `.github/workflows/zone-seed-authenticate.yml`, avviabile esplicitamente via **workflow_dispatch**, compila mGBA 0.10.5 e produce un artifact con **solo** `transported_save.enc.b64` e `seed_provenance.json`. In assenza di Save autentico, nessun artifact viene pubblicato. Il workflow è separato dal coordinatore: **non rilancia i 20 job** e non scrive su `main` automaticamente.

**Avvertenza:** i due replay Z18/Z19 si limitano a raggiungere aree già osservate, non includono un nuovo comando Salva. Sono adatti a testare l'accesso ai worker, **non** a ottenere automaticamente un nuovo seed con il workflow di sigillatura. Per produrre un seed occorre un replay di input che esegua anche il normale comando di salvataggio in quella destinazione, senza abbreviazioni o scritture di memoria. In particolare una copia dello stato emulatore `GBASTATE` non sostituisce un Flash128 legittimo.

## Verifiche e limiti

- ROM-free: test per prefissi di replay, verifica start-only e generazioni Flash sintetiche prima/dopo un salvataggio; non includono dati di Nintendo.
- C compile: verificare build mGBA pinned 0.10.5, con `-Werror`; non equiparare compilazione a test di emulazione.
- Runtime: eseguire una volta il coordinatore live autorizzato dopo la CI, controllare che Z18 inizi su `26:4` e Z19 su `26:31`, la presenza di passi autentici e screenshot realmente catturati; mantenere gli artifact per zona.
- Per tutte le altre zone, serve raggiungerle con il gioco originale e fornire replay o salvataggi per zona; non esiste un equivalente legittimo di un teletrasporto automatico a tutti i 518 ID. ROM-static e inventario non sono visite.
- L'audit totale richiede ancora: frontiere fisicamente percorribili, collisioni, warp, stati dinamici, fotografie perimetrali original/HD e replay stock indipendente verificato.

## Fonti eseguibili

- Sorgente mGBA 0.10.5, `include/mgba/core/core.h`, puntatore funzione `savedataClone`: https://github.com/mgba-emu/mgba/blob/0.10.5/include/mgba/core/core.h
- Sorgente mGBA 0.10.5, `src/gba/core.c`, `_GBACoreSavedataClone` e `_GBACoreLoadTemporarySave`: https://github.com/mgba-emu/mgba/blob/0.10.5/src/gba/core.c
- `AGENTS.md`, `docs/ROM_BOOTSTRAP_BPEI.md`, `docs/HOENN_20_JOB_COORDINATOR.md` e `docs/fieldwork-zones/PROTOCOLLO.md`.
