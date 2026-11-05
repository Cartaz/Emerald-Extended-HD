# Coordinatore unico Hoenn — 20 job GitHub Actions

**Nota di sicurezza:** il vecchio `.github/workflows/private-fieldwork-explore.yml` è ora esclusivamente `workflow_dispatch`: non deve partire automaticamente dopo modifiche ai binari condivisi e non è un worker generalizzato delle 20 zone. I risultati si importano su branch isolati e PR con audit, non con push concorrenti da workflow legacy.

Il workflow `.github/workflows/hoenn-fieldwork-coordinator.yml` lancia una
**matrix di 20 job**, uno per ciascuna delle zone `Z01`–`Z20`. Il
parallelismo configurabile è 4, 8, 12 o 20, entro i limiti del piano
GitHub. I job sono emulatori e script deterministici, **non 20 agenti AI**.

## Lancio con un solo comando in chat

Se l'utente richiede di avviare il sopralluogo, l'agente collegato a GitHub
aggiorna **unicamente** `fieldwork-control/launch.json` sul branch `main`.
Ogni nuova richiesta deve avere un diverso `request_id`. Esempio:

```json
{
  "schema_version": 1,
  "request_id": "hoenn-live-20261104-01",
  "mode": "live",
  "max_parallel": 20,
  "frame_budget": 65000
}
```

Il push di quel file è il **trigger reale del workflow**. Non occorrono
20 chat o 20 prompt manuali. **Non cambiare questo file senza richiesta
esplicita dell'utente**: una modifica può consumare minuti GitHub Actions.

In alternativa: **GitHub Actions → Hoenn 20-zone private BPEI reconnaissance
→ Run workflow**, branch `main`, configurando modalità, parallelismo e
numero di frame.

La modalità iniziale `dry-run` non decifra ROM, non esegue mGBA e non
acquisisce screenshot: è soltanto un controllo della matrice.

## Lavoro dei 20 job live

1. Preflight: convalida inventario 518/518, test sintetici e input del lancio.
2. Un unico job compila **mGBA upstream 0.10.5** e gli strumenti ROM-free.
3. Ogni istanza riceve i binari nel proprio spazio isolato. Usando la ROM
   BPEI autenticata in RAM, genera una maschera numerica di collisione e di
   bordo esterno per **sole mappe assegnate alla propria zona**.
4. Il gioco viene aperto via **stdin anonimo** con copia temporanea del
   salvataggio già sigillato; nessuna ROM in chiaro viene scritta su Git.
   Il controller usa **solo normali input joypad**, mai patch RAM,
   teleport, trucchi, modifica dei confini o alterazione di script/ROM.
5. L'osservatore intercetta movimenti adiacenti REALI in mGBA e conserva
   solo le coordinate che appartengono al bordo esterno derivato dalla ROM
   e che sono state effettivamente raggiunte: originale 240×160 e HD 960×640
   dallo stesso frame. I candidati di collisione sono suggerimenti statici,
   non certificazioni di raggiungibilità.
6. Un secondo processo stock mGBA riproduce gli input e verifica sino a
   12 frame scelti. Un risultato PASS campionario non implica fedeltà
   completa dell'emulazione.
7. Ogni job carica un artifact temporaneo `hoenn-zone-Zxx`; non esegue
   push concorrenti su `main` né committa salvamenti/ROM.
8. Il coordinatore produce un Job Summary con tutte le 20 zone e l'artifact
   `hoenn-fieldwork-global-summary`. Nessuna mappa viene spuntata come
   completata senza l'audit del perimetro fisico, collisioni, warp e HD.

## Il limite che non si deve nascondere: punto di partenza

Il salvataggio avanzato esistente, riutilizzato nella copia autenticata,
si trova in una posizione reale del gioco. **Non può consentire a venti
processi di partire simultaneamente in venti località differenti** senza
prima raggiungerle tramite la normale partita.

Per ogni zona lontana dalla posizione del salvataggio condiviso è previsto:
- un salvataggio di partenza autentico e sigillato sotto
  `fieldwork-inbox/zone-seeds/Zxx/transported_save.enc.b64`, oppure
- una traccia di joypad autentica e revisionata sotto
  `research/replays/zones/Zxx.txt` (righe `frame mask`).

**Regola aggiuntiva per i salvataggi di zona:** aggiungere anche
`fieldwork-inbox/zone-seeds/Zxx/seed_provenance.json` dallo stesso
artifact verificato, non costruito a mano. Il runner controlla zona,
SHA-1 BPEI, stato di verifica e SHA-256 del payload sigillato, altrimenti
rifiuta il seed. Se il salvataggio di zona esiste ed è autenticato,
**non** riprodurre le istruzioni di viaggio del salvataggio condiviso.

Il workflow esplicito `Verify and seal one authentic BPEI zone start`
(`.github/workflows/zone-seed-authenticate.yml`) produce il seed
**soltanto** dopo un replay joypad che esegue il normale comando Salva:
controllo dei settori Gen III, generazione incrementata e un nuovo boot
stock mGBA dallo stesso Flash sulle stesse coordinate. I replay Z18/Z19
sono soltanto prefissi osservati da Z01, **non** includono ancora Salva.
Perciò sono candidati per esplorazione live, non seed già validi.

Per conservare screenshot/tracce autentici prima della scadenza degli
artifact, usare `Preserve verified zone evidence on isolated branch`
(`.github/workflows/hoenn-preserve-zone-evidence.yml`) oppure il
controllo versionato `fieldwork-control/evidence-import.json`. Questo
importatore verifica manifest, hash, originali 240x160 e crop HD,
tracciati e namespace, poi produce un **nuovo branch dedicato** senza
sovrascrivere osservazioni; un PR separata va revisionata prima del merge.
Non riattivare il vecchio importatore indiscriminato.

Se non esiste una partenza valida, il job conclude
`BLOCKED_START_OR_NO_ACCESS`. Non deve dichiarare una ricognizione finta,
né manipolare coordinate in memoria, né ignorare il blocco. Sono inoltre
necessari input autentici per scale, porte, MN, puzzle, multiplayer, eventi,
stati dinamici e ulteriori aree non raggiungibili automaticamente.

La RAM italiana BPEI è letta soltanto entro una finestra empiricamente
verificata; gli altri stati si segnalano come `untrusted` anziché forzare
l'accesso.

## Sicurezza e controllo

La repository deve rimanere privata. Occorrono il file
`encrypted-data/emerald_bpei_romzip_v1.aesgcm`, il repository secret
`EMERALD_ROM_AES256_KEY_B64` e il ricevitore X25519 per i salvataggi
sigillati. La chiave non può essere letta da una normale chat GitHub e non
deve mai essere pubblicata.

Gli artifact delle zone durano tre giorni; il riepilogo 14 giorni. Il
consolidamento successivo avviene mediante audit e PR separate, non con push
automatici dei 20 worker.

Test senza ROM: `python -m unittest
tests.test_fieldwork_zone_partition tests.test_hoenn_parallel -v`.
Il test sintetico non sostituisce una compilazione C o un run originale.

Fonti: `AGENTS.md`, `docs/ROM_BOOTSTRAP_BPEI.md`,
`docs/fieldwork-zones/PROTOCOLLO.md`,
https://docs.github.com/en/actions/how-tos/write-workflows/choose-what-workflows-do/run-job-variations.

## Aggiornamento autenticato 5 novembre 2026: partenze Fly realmente provate

Il run privato originale mGBA 0.10.5 **42036540744** (https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/42036540744) ha verificato un vero cambio di `group:number` al frame **12570** per **tutte le 16 località** del menu Volo selezionate attraverso **normali tasti joypad** sulla griglia ROM originale. La prova numerica, con SHA-256 del replay e di ciascuno screenshot diagnostico 240×160, è in `docs/fieldwork-results/fly-grid-original-run-42036540744.json`; i PNG diagnostici restano nell'artifact temporaneo privato `13420645000`. Queste **NON sono certificazioni di perimetri**, e i PNG del menu **NON** vanno importati come osservazioni perimetrali.

Da tale prova, il repo contiene ora replay originali di accesso alle zone `Z02,Z03,Z04,Z05,Z06,Z07,Z08,Z09,Z11,Z12,Z13,Z15,Z16`, esattamente sotto `research/replays/zones/Zxx.txt`; verificare sempre che il nuovo worker riproduca l'ID mappa nella propria zona tramite la RAM osservata nell'emulatore. La preesistente `Z01` conserva il proprio replay di Albanova e `Z18,Z19` i prefissi originali del Parco Lotta. Totale **16/20 zone con un punto di partenza candidato riprodotto nel core originale**; le zone `Z10,Z14,Z17,Z20` restano senza un replay di accesso diretto e richiedono viaggio normale dagli ambienti vicini o salvataggi nativi autentici.

Altre partenze già confermate ma non impostate di default: `research/replays/zone-alternates/Z01-OldaleTown.txt` (mappa `0:10`) e `research/replays/zone-alternates/Z06-VerdanturfTown.txt` (mappa `0:14`). Non sovrascrivere una partenza preesistente senza controllo dell'effetto sugli screenshot storici. I replay Fly si arrestano al rilascio di A al frame 12308, seguiti dall'attivazione automatica del controller 300 frame dopo; il trasferimento originale avviene al frame 12570. I test sintetici confrontano **byte per byte e SHA-256** tutti i replay con l'artifact originale verificato.

Un unico coordinamento live successivo all'integrazione può ora esplorare più mappe con screenshot autentici, senza teleport, modifiche di ROM/salvataggi o attribuzioni di mappe mai visitate. `COMPLETE_VERIFIED` resta **0** sino a dimostrazione completa delle frontiere fisiche e controllo stock indipendente per ciascuna mappa.
