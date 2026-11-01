# Prima emulazione headless verificata — 2026-11-01

**Esito GitHub Actions: SUCCESS.** [Run 41294071011](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41294071011)

mGBA 0.10.5, compilato nel runner Ubuntu, ha avviato la ROM italiana `BPEI` direttamente da dati presenti in RAM, eseguendo 420 frame.

| Frame | Contatore emulatore | FNV64 video nativo |
| ---: | ---: | --- |
| 1 | 1 | `6a7c6786f2131325` |
| 60 | 60 | `522480e240ff69ce` |
| 180 | 180 | `55c92dd613e98325` |
| 420 | 420 | `46e8a86f9525495f` |

Gli hash sono distinti: il framebuffer si modifica durante l'avvio. **Non è ancora una prova di rendering esteso 960×640 né del funzionamento della telecamera in una mappa esplorabile.**

[Artefatto diagnostico](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41294071011/artifacts/13078278087) (solo un JSON, durata prevista tre giorni).

## Architettura verificata

- `research/secure_mgba_boot.py`: autentica la ROM cifrata e la passa al processo di emulazione attraverso stdin, senza creare un file di gioco non cifrato.
- `research/mgba_headless_probe.c`: usa `mCoreCreate`, `VFileFromConstMemory`, `mCoreInitConfig` e `runFrame`.
- Il test registra solo contatori e hash, scartando l'output generico di mGBA.
- `.github/workflows/secure-mgba-boot.yml` è stato ripristinato alla modalità **manuale**.
- La ROM commerciale, le immagini e i salvataggi non vengono inclusi negli artefatti.

## Diagnosi e correzioni

1. Compilazione corretta usando le definizioni POSIX richieste dagli header mGBA.
2. Crash durante reset: risolto inizializzando la configurazione del core.
3. Sovrascrittura del buffer del codice gioco: `getGameCode` emette `AGB-BPEI` (8 byte), non `BPEI`.
4. Rapporto rifiutato a causa di log molto lunghi: risolto inviando una singola riga JSON marcata e filtrata.

## Prossimi passi

1. Controllare la progressione fino a una mappa overworld con input riproducibili o un salvataggio temporaneo autorizzato.
2. Identificare tramite dati italiani, e con verifiche su più scene, mappa attiva e posizione della telecamera in RAM.
3. Confrontare il framebuffer 240×160 di mGBA con uno stato emulato equivalente.
4. Collegare la visuale estesa allo stato vivo e verificare NPC, animazioni, bordi degli interni e aree subacquee.

**Non dichiarare una build widescreen giocabile sulla base di questo risultato.**
