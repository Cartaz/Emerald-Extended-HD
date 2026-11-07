# Coordinatore Hoenn — 20 lavori locali Windows

**Ambiente:** `C:\Giochi\Sviluppo\Emerald HD`. Il PC locale è la fonte primaria del progetto; GitHub Actions non vengono più avviate.

## Cosa funziona

- `research/local_hoenn_20_runner.py` assegna i 518 ID ROM univoci alle 20 zone canoniche (`docs/fieldwork-zones/manifest.json`).
- Ogni zona usa una directory di sessione nuova in `local-output/local-fieldwork/<run_id>/Zxx`, con `result.json`, eventuali CSV di navigazione/tracciati e un `summary.json` centrale.
- Max **4 lavori contemporanei** per impostazione predefinita (configurabili: 1, 2, 4, 8). I job live usano processi mGBA separati, compilati in Windows, non `LD_PRELOAD` Linux.
- `dry-run`: controllo di proprietà/avvio, **non apre il gioco**, non inventa visite e restituisce `PREPARED_NOT_EXECUTED`.
- `live`: apre solamente zone con vera partenza. La ROM privata viene letta localmente e confrontata con SHA-1 BPEI; non viene trasmessa all'esterno. Gli input del controller sono normali pulsanti del gioco, non modifiche RAM.
- Se non esiste una partenza genuina per una zona, ritorna `BLOCKED_NO_AUTHENTIC_START`; non simula mappe o posizioni.
- I soli `MOVED` con `START` originale stabile e spostamento **di esattamente un metatile** vengono conteggiati come movimenti autentici. Tutti i contatori di perimetri completi e nuove coppie di screenshot restano **zero** in assenza delle prove richieste.
- Per un reale movimento Z01 senza salvataggio, ricostruisce un replay joypad indipendente e confronta il frame 240×160 stock contro il crop del 960×640 HD mediante due processi mGBA, senza attribuire la verifica ai pixel periferici non osservati.
- Le variabili d'ambiente trasmesse agli emulatori sono limitate ai percorsi Windows e a quelle esplicite del controller; non si trasferiscono chiavi, token GitHub o credenziali cloud.

## Come usare

Aprire con doppio clic `Avvia_20_Zone_Locale.bat`: per sicurezza esegue il preflight di tutte e 20 le zone.

Per la ricognizione reale da PowerShell o CMD nella cartella del progetto:

```bat
Avvia_20_Zone_Locale.bat --mode live --parallel 4 --frames 40000 --follow-connections --follow-warps
```

Per una sola zona:

```bat
Avvia_20_Zone_Locale.bat --mode live --zones Z01 --parallel 1 --frames 40000 --follow-connections --follow-warps
```

Lo stato `OBSERVED_MOVEMENTS_UNCERTIFIED` indica semplicemente che ci sono movimenti reali; **non** significa che il perimetro o la mappa siano completati.

## Salvataggi e veri punti di partenza

La sessione Z01 può partire dal reset con `research/intro_to_house.py`; la partita si trova però **all'inizio della storia** e non consente l'accesso a tutta Hoenn. Lo screenshot originale al frame 12635 documenta un dialogo della madre ancora aperto; gli input B legittimi 12700–13426 lo chiudono. Lo screenshot originale al frame 14296 documenta un *secondo* dialogo quando il protagonista cerca di superare la porta, perciò il controller non può certificare il percorso senza completare la trama normalmente.

Per una zona diversa da Z01, mettere sotto `Salvataggi_privati/zone-seeds/` **sia** `Zxx.sav` (Flash128 BPEI genuino, da 131.072 byte, con firme e checksum validi) **sia** `Zxx.boot.txt` (eventi `frame mask` di input joypad normale per caricare la partita e arrivare alla zona). Un file con nome corretto non prova da solo la provenienza: il controller deve verificare nel core originale un `START` con ID mappa della zona e posizione stabile per 16 frame; il replay stock resta obbligatorio per ogni prova da certificare. **Non fabbricare seed, usare teleport o scambiare un file cifrato per un .sav.**

Il salvataggio cifrato originariamente caricato su GitHub non viene aperto automaticamente: serve la chiave separata privata oppure la vecchia copia personale autentica. Le directory `Salvataggi_privati/`, `local-output/`, `_migration/` sono escluse da Git. Nessun processo esegue push o Actions.

## Prova effettuata

- 7 novembre 2026: 20/20 zone `dry-run` pronte, assegnazione **518/518**; 0 perimetri reali certificati.
- Prima esecuzione live: Z02–Z20 `BLOCKED_NO_AUTHENTIC_START`; Z01 inizialmente arrestata dopo collisioni provocate dal dialogo della madre.
- Corretto il replay con normali pulsanti B; Z01 ha mostrato un movimento adiacente reale nella casa del protagonista `1:0` al **frame 13777**, da `(8,7)` a `(8,8)`.
- Replay stock indipendente sullo stesso movimento: **38.400/38.400 RGB centrali identici**, 0 divergenze; **576.000/576.000 periferici neri** per l'interno. La storia blocca ulteriori movimenti verso l'uscita; 0 perimetri completi.
- Nuovo controller e preflight Windows sono separati dai report storici. Gli screenshot di diagnostica non certificano l'autenticità di un circuito perimetrale.

## Fonti di verifica nel progetto

`docs/fieldwork-zones/PROTOCOLLO.md`,
`docs/LOCAL_HOENN_518_AUDIT_2026_11_06.md`,
`research/fieldwork_zone_autopilot.h`,
`research/local_zone_stock_replay.py`,
`research/local_sdl_parity.py`,
`docs/LOCAL_PARITY_AUDIT_2026_11_06.md`.

La regola resta original-first: ciò che non è dimostrato dalla ROM originale o da gameplay genuino mantiene stato `UNVERIFIED`, e lo sfondo HD non verificato resta nero.
