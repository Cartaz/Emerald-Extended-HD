# Stato verificato delle osservazioni sul campo — 2 novembre 2026

**805 movimenti autentici registrati · 88 coppie di screenshot conservate (176 PNG) · 7 layout con tracce · 0/518 perimetri certificati completi.**

Questo rapporto distingue **traversate reali effettuate in mGBA** e importazione di screenshot storici autentici. Le coppie sono sempre: originale 240×160 ricavato dal core mGBA originale e frame HD 960×640 dello **stesso istante**. I 240×160 non sono tuttavia stati verificati contro un secondo processo stock sincronizzato indipendente. L'estensione laterale HD è ancora sperimentale.

## Archivio corrente

| Mappa | Movimenti storici + nuovi | Coppie perimetrali | Stato |
|---|---:|---:|---|
| `0:9` Albanova esterno | 565 | 38 | IN_PROGRESS |
| `0:16` Percorso 101 | 65 | 2 | IN_PROGRESS |
| `1:0` Casa protagonista PT | 99 | 22 | IN_PROGRESS |
| `1:1` Casa protagonista P1 | 20 | 5 | IN_PROGRESS |
| `1:2` Casa rivale PT | 6 | 0 | IN_PROGRESS |
| `1:3` Casa rivale P1 | 25 | 19 | IN_PROGRESS |
| `1:4` Laboratorio Pokémon | 25 | 2 | IN_PROGRESS |
| **Totale** | **805** | **88** | **0 completi** |

## Cronologia verificabile

- **Pulizia iniziale:** 336 movimenti nei CSV, 62 coppie di bordo conservate; 548 PNG interni o duplicati rimossi dal ramo ma recuperabili nella cronologia Git. [Report iniziale](QA_FIELD_PERIMETER_CLEANUP_2026_11_02.md).
- **Traversata nuova #1:** 196 movimenti reali e 3 nuove coppie originali/HD; prima verifica giocata di Percorso 101. [Esecuzione GitHub Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41438437877), [report](QA_NEW_PRIVATE_FIELDWORK_ROUND1_2026_11_02.json).
- **Import storico:** 88 movimenti già avvenuti nella ROM personale, di cui 21 coppie autentiche aggiunte sul bordo della casa del protagonista. Verifica SHA-256 + identità del crop centrale. **Non è una nuova sessione emulata.** [Report](QA_HISTORIC_88_PERIMETER_IMPORT_2026_11_02.json).
- **Traversata nuova #2 (Percorso 101):** 178 movimenti reali, 1 ulteriore coppia sul limite occidentale di Percorso 101. [Esecuzione GitHub Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41439374147), [report](QA_NEW_PRIVATE_FIELDWORK_ROUND2_2026_11_02.json).
- **Traversata nuova #3 (casa protagonista):** 7 movimenti reali, 1 coppia aggiuntiva sul primo margine settentrionale raggiungibile del piano terra, transizione runtime verificata verso il primo piano; nessun nuovo movimento registrato sul primo piano. [Esecuzione GitHub Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41439913375), [report](QA_NEW_PRIVATE_FIELDWORK_ROUND3_2026_11_02.json).

**Delta totale dell'intervento successivo alla pulizia iniziale: +469 movimenti, +26 coppie fotografiche.**

## Sopralluoghi necessari — senza simulazioni

1. **Albanova 0:9:** completare i lati e le connessioni che restano prive di prove; classificare collisori, alberi, porte e transizione nord verso 101. Una fotografia del bordo geometrico non prova che ogni lato fisico sia stato esplorato.
2. **Percorso 101 0:16:** sono state raggiunte alcune posizioni meridionali e occidentali, **non** certificati nord/est o collegamento a Solarosa. La rotta guidata dai flag ROM non garantisce che ogni input sia attraversabile nella partita.
3. **Protagonista casa 1:0 e 1:1:** una vera sessione è arrivata fino alla scala, ma il primo piano non ha prodotto nuovi spostamenti nell'ultima prova; esaminare blocchi/eventi/ingressi e raggiungere gli altri margini. La riga `y=2` del piano terra è un margine interno conservativo, non il bordo rettangolare esterno.
4. **Rivale 1:2 / 1:3 e laboratorio 1:4:** completare i bordi fisicamente raggiungibili con replay reale; in 1:2 mancano ancora coppie di screenshot perimetrali.
5. **Fidelity gate:** eseguire seconda istanza stock mGBA con stesso stato/frame, controllare crop originale pixel-perfect e qualsiasi pixel HD esterno. Non segnare alcuna voce `[x]` fino a conclusione della verifica.

## Provenienza e limiti

- ROM verificata: italiana `BPEI`, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Core: mGBA 0.10.5. Salvataggio personale trasportato cifrato, nessun file di save/ROM decrittato committato.
- Registro delle osservazioni: `osservazioni sul campo/albanova/<id>/tracciato.csv` e `manifest.json`, immagini originali e HD conservate soltanto per coordinate selezionate. Gli screenshot storici provengono da sessioni private dell'utente.
- [Flag collisione estratti direttamente dalla ROM](QA_BPEI_ROUTE101_ROM_COLLISION_HINTS_2026_11_02.json): aiuto statico alla navigazione; non certificano percorribilità né comportamento runtime.
- Comando d'audit: `python research/fieldwork_coverage_audit.py --pixel-check`. Controlla hash delle fotografie e crop 240×160; la copertura del perimetro richiede verifiche aggiuntive.

**Nessuna mappa risulta COMPLETED.** La checklist resta `0/518`.
