# QA — coordinatore Hoenn a 20 job (4 novembre 2026)

## Stato verificato

- **Repository:** privata, `Cartaz/Pokemon-emerald-extended-HD-research`.
- **Commit di integrazione:** `1d784a4f00edccc6e3bba51c1160f86f4f0e2b2b`, PR [#5](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/pull/5).
- **Test di compilazione CI PR:** completato con esito positivo per mGBA 0.10.5, runner di zona e osservatore; suite ROM-free positiva.
- **Primo run coordinatore:** [GitHub Actions #41872817774](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41872817774), evento push su `main`, **conclusione `success`**.
- **Modalità:** `dry-run`, `max_parallel=4`, `frame_budget=65000`.
- **Esecuzione matrix:** **20 job di zona riusciti**, preflight e aggregazione riusciti; job `build` **correttamente saltato** perché in dry-run non è richiesta l'emulazione.
- **Artifact verificati:** 20 `hoenn-zone-Z01`–`hoenn-zone-Z20` e un `hoenn-fieldwork-global-summary`.
- **Report di aggregazione:** `PREPARED_ONLY`, `zone_count=20`, `map_count_assigned=518`, `certified_maps=0`, `actual_movements=0`, `retained_perimeter_pairs=0`, `prepared_only_zones=20`, `errored_zones=0`.

**Questa prova conferma la distribuzione/validazione/raccolta della matrice e la compilazione su CI, non l'esecuzione live della ROM nei 20 ambienti.** Nessun agente AI è eseguito dal workflow: i worker sono controllori di gioco mGBA deterministici.

## Avvio mediante un unico comando

L'agente che riceve l'autorizzazione esplicita dell'utente può modificare **solo** `fieldwork-control/launch.json` su `main`, con `request_id` sempre nuovo. Questo attiva il workflow `.github/workflows/hoenn-fieldwork-coordinator.yml` (20 job indipendenti, parallelismo a scelta 4, 8, 12, 20). Alternativa: `Actions → Hoenn 20-zone private BPEI reconnaissance → Run workflow`.

Usare `mode=live` **soltanto** con l'intento esplicito di avviare l'emulazione privata e consapevoli dell'eventuale consumo di minuti Actions. La ROM è disponibile ai runner autorizzati attraverso AES-GCM e GitHub Secrets, senza esporre chiave o ROM in chiaro.

## Precondizione non ancora soddisfatta per una ricognizione reale di tutte le zone

I venti processi si possono attivare, ma **il salvataggio avanzato condiviso non colloca automaticamente il personaggio in venti regioni diverse**. Il runner può leggere un salvataggio autentico sigillato per zona `fieldwork-inbox/zone-seeds/Zxx/transported_save.enc.b64`, oppure eseguire un replay autorizzato `research/replays/zones/Zxx.txt` che raggiunga la destinazione usando solo input di gioco.

In assenza di accesso reale, il job riporta `BLOCKED_START_OR_NO_ACCESS`, non dichiara la mappa raggiunta. Warp, MN, eventi, interni multipiano, maree, gare e link multiplayer potrebbero richiedere ulteriori ingressi/replay legittimi e verifica manuale. La copertura perimetrale esaustiva e il confronto stock completo rimangono criteri da raggiungere separatamente.

**Nessuna mappa e nessuna zona sono certificate come completate da questo test.**

Fonti interne: `docs/HOENN_20_JOB_COORDINATOR.md`, `docs/fieldwork-zones/PROTOCOLLO.md`, `tests/test_hoenn_parallel.py`, `research/zone_fieldwork_runner.py`, `research/aggregate_hoenn_fieldwork.py`.
