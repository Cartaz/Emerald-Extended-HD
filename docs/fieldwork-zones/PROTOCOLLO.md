# Protocollo unico dei 20 sopralluoghi paralleli — Hoenn BPEI

**Regola fondamentale:** verificare sul gioco originale **prima** di qualsiasi interpretazione HD. 20 incarichi indipendenti, 518 `group:number` distinti; la divisione include anche prototipi, mappe di link, eventi e mappe non raggiungibili nella normale partita.

## Assegnazione, proprietà e avvio

1. Il coordinatore assegna esattamente **un** `Zxx` a ogni agente. Fonte canonica dell'ownership: [manifest.json](manifest.json). Tutti gli ID in una zona sono esclusivi; passaggi confinanti sono osservazioni di raccordo, **non** nuova ownership né certificazione della zona vicina.
2. Ogni agente apre `AGENTS.md`, `docs/ROM_BOOTSTRAP_BPEI.md` e il proprio `Zxx.md`; legge i manifest/dati originali. **Non confondere** l'inventario statico 518/518 col sopralluogo runtime.
3. Il nuovo `hoenn-fieldwork-coordinator.yml` usa `research/zone_fieldwork_runner.py` per la matrix isolata, senza modificare l'antico workflow Albanova/101. Leggere `docs/HOENN_20_JOB_COORDINATOR.md`; avvio e compilazione devono essere verificati. Non poter raggiungere una zona dal salvataggio comune è uno stato di blocco, non un invito a teletrasportare.
4. Ogni job produce un artifact temporaneo `hoenn-zone-Zxx`, senza push su `main`. Dopo l'audit, un agente può creare il branch `fieldwork/Zxx-slug`, importare in `osservazioni sul campo/zone-Zxx/` solamente screenshot e tracce autentici, e aprire una PR distinta; non importare ROM, chiavi o salvataggi.
5. Non cambiare collisioni/warp/script, logica del gioco, RAM o ROM per raggiungere il bordo. Volo, MN, porte, scale e salvataggio avanzato sono ammessi soltanto come input normali al gioco originale. Niente teleport/noclip/scrittura coordinate; i Pokémon usati per le MN devono essere già nella copia di ricerca autorizzata.
6. Per evitare sovraccarico di Actions, il coordinatore stabilisce limiti di job e risorse. Le 20 zone sono **unità di lavoro**, non una promessa che 20 job potranno partire simultaneamente senza limiti di runner, segreti o hardware.

## Procedura in ciascuna mappa

1. Verificare `group:number`, titolo ROM, dimensioni, mappa attiva, condizioni temporali/evento e percorso di accesso effettivo. Usare `data/Classificazione_518_mappe.csv`, `data/Inventario_518_mappe_ROM_italiana.csv`, la checklist e `pret/pokeemerald` come riferimenti, ma confermare sul dump **BPEI**; gli identificatori inglesi sono tecnici.
2. Entrare normalmente nell'ambiente con ROM italiana verificata, mGBA stock 0.10.5 e salvataggio autorizzato; avviare una sessione con `run_id` univoco e seed/stato osservato. Tracciare ogni reale variazione di posizione `frame,group,number,x,y,input,session` e i tentativi di movimento bloccati. Documentare ingressi, uscite, scale, interni multipiano, porte, raccordi, stagioni/maree/eventi e ogni tile non accessibile.
3. Raggiungere sistematicamente il **perimetro fisico accessibile** e tutti i suoi rientri/ostacoli, anche dove il rettangolo layout ROM include muri o alberi. Non identificare l'ultimo bordo di coordinate con il margine calpestabile. Per mappe liquide/sommerse verificare condizioni di MN e cambi di stato; per zone dinamiche le condizioni pertinenti separatamente.
4. Conservare immagini **solo** dei punti perimetrali autentici: una coppia originale/HD per coordinata unica realmente visitata sul rettangolo del layout, oppure sull'effettiva frontiera fisica **solo quando la policy per quella mappa è supportata da prove di collisione originali** (come la parete interna di Albanova y=2); registrare questa motivazione. Non creare screenshot per i normali passi interni né riutilizzare vecchi frame per posizione diversa. Tracciati completi anche quando nessuna foto è necessaria.
5. In ciascuna coppia, `originale` 240×160, `hd` 960×640 dal medesimo frame; il crop centrale del secondo deve essere **identico pixel per pixel** al primo. Verificare dimensioni e SHA-256; poi **seconda istanza stock indipendente** con identici input/stato/frame per la parità. Il crop identico nel compositore non sostituisce un confronto indipendente.
6. Documentare pixel periferici: `LIVE_GBA`, `ROM_LAYOUT`, `DIRECT_CONNECTION`, `ACTIVE_MAP_BORDER`, `UNKNOWN_BLACK`; se non validabili, periferia nera. Non comporre un atlante globale inventato né asserire 100% fedeltà da un solo frame.
7. Salvare log e resoconto per mappa con `visited_unique`, `perimeter_reached`, `blocked_edges`, `warp_edges`, `unreached_frontier`, `captured_pairs`, `original_stock_parity`, `hd_offscreen_verified`, `original_rom_fingerprint`, `evidence_refs`, `status`. Nessun contenuto privato sensibile in log, artifact o PR.

## Criterio di completamento — tassativo, per mappa

`COMPLETE_VERIFIED` **solo se**:
- [ ] Mappa caricata nel core ROM originale e ID / dimensioni verificati;
- [ ] Circuito di **tutte le frontiere fisicamente raggiungibili** e rientri completato, con prove per ostacoli, collisioni, angoli e warp;
- [ ] Input e posizioni reali, checksum, sessioni e ogni requisito speciale riproducibili;
- [ ] Coppie perimetrali richieste genuine e senza duplicati, audit dei PNG/hash e pixel del crop 240×160 superato;
- [ ] Replay stock indipendente del medesimo stato/frame superato; eventuali anomalie pixel periferici segnalate e non spacciate per originali;
- [ ] Tutte le celle/frontiere non percorse spiegate con evidenza, nessun `UNKNOWN` materiale sul perimetro.

Stati alternativi: `IN_PROGRESS`, `BLOCKED_ACCESS`, `STATIC_ONLY`, `UNUSED_OR_UNREACHABLE_VERIFIED`, `HD_UNVERIFIED`, `MISMATCH`. **Non spuntare `[x]` sulla checklist 518 per una mappa in stato alternativo**. Le mappe prototipo, link, evento o inutilizzate possono richiedere una categoria distinta: classificare l'assenza di accesso mediante codice e ROM, non forzare l'ingresso e non fabbricare screenshot.

**Zona completata** solo quando ogni mappa dell'allowlist ha `COMPLETE_VERIFIED` e QA; se alcune sono inutilizzate/non raggiungibili, la zona avrà invece `AUDIT_ACCOUNTED_NOT_ALL_PLAYABLE` con elenco documentato; nessuna zona si considera `COMPLETE` soltanto perché è stata visitata una parte delle mappe.

## Consegna dell'agente

Una PR che contiene: report di zona con tabella di tutte le mappe, tracce e foto perimetrali **solo reali**, motivazione dei blocchi e mappe inaccessibili, metodo avvio e hash BPEI (mai file o chiave), test invocati e risultato, confronto stock, problemi HD e coordinate da riprendere. Se il runner per-zona non è ancora pronto, aprire una **PR di predisposizione** senza affermare di aver eseguito il gioco.
