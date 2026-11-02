# Ripulitura screenshot e lacune del perimetro — 2 novembre 2026

## Risultato verificabile

Prima del filtro: **336 coppie (672 PNG)**, una per ogni movimento confermato, anche negli interni. Dopo il filtro geometrico: **62 coppie (124 PNG)**, con **548 file PNG eliminati dal ramo corrente**. I dati di movimento `tracciato.csv` rimangono integrali; i vecchi PNG restano recuperabili dalla cronologia Git.

**Selezione:** coordinate realmente visitate su un confine del rettangolo layout ROM (`x=0`, `x=w-1`, `y=0`, `y=h-1`), una coppia originale/HD per ogni coordinata distinta, conservando l'ultimo `global_step` per evitare duplicazioni. Non è stata generata alcuna immagine sintetica o nuova cattura del gioco. È un filtro di **bordo geometrico**, non una certificazione del margine *fisicamente accessibile* (muri, alberi e scale possono impedire di raggiungere altri tile).

| Mappa | Dimensioni ROM | Passi nel CSV | Coppie conservate | Coppie rimosse | Copertura bordo geometrico |
|---|---|---:|---:|---:|---:|
| `0-9` | 20×20 | 254 | **36** | 218 | 36/76 |
| `1-0` | 11×9 | 6 | **0** | 6 | 0/36 |
| `1-1` | 9×8 | 20 | **5** | 15 | 5/30 |
| `1-2` | 11×9 | 6 | **0** | 6 | 0/36 |
| `1-3` | 9×8 | 25 | **19** | 6 | 19/30 |
| `1-4` | 13×13 | 25 | **2** | 23 | 2/48 |
| **Totale** | — | **336** | **62** | **274** | non indica percorribilità |

## Lacune note: nessuna mappa completa

- `0:9` Albanova: ovest 14/20, est 12/20, nord 1/20, sud 9/20 coordinate di bordo fotografate; i restanti tratti potrebbero essere bloccati o non ancora esplorati. Serve una vera prova nel gioco e una verifica della transizione nord verso Percorso 101.
- `1:0` e `1:2`, case PT: **zero** posizioni fotografate sul bordo geometrico; erano stati percorsi soltanto corridoi interni.
- `1:1`, casa protagonista P1: cinque coordinate a est, altri lati non provati.
- `1:3`, casa rivale P1: 19 coordinate su est/sud/ovest, nessuna prova sul lato nord.
- `1:4`, laboratorio: due coordinate (est/ovest), altre non verificate.

**Ancora da fare:** percorrere realmente i confini raggiungibili con mGBA e la ROM italiana BPEI verificata, registrare collisioni/warp e schermate di transizione; salvare solo i nuovi frame utili a documentare i margini, uno per punto unico. Non fotografare o dichiarare accessibili zone dietro ostacoli senza movimento verificato. Eseguire un secondo replay stock sincronizzato per confrontare l'immagine originale e l'estensione HD. Nessuno dei perimetri è stato dichiarato terminato durante questa pulizia.

## Regressioni evitate

- I sei `manifest.json` contengono `screenshot_global_steps`, elenco autorizzato dei PNG rimanenti.
- `research/fieldwork_coverage_audit.py` controlla hash, dimensioni e crop centrale per le coppie archiviate; rifiuta foto non previste dal manifesto, senza esigere immagini dei passi interni.
- `AGENTS.md` richiede d'ora in avanti **solo screenshot perimetrali**. Non rieseguire senza modifiche le vecchie workflow `import-*.yml` che ricostruivano l'archivio ad ogni passo.
- I documenti storici con i vecchi contatori si riferiscono alle acquisizioni iniziali e non al numero attuale di PNG.

Fonti primarie interne: `osservazioni sul campo/albanova/*/tracciato.csv`, `data/Inventario_518_mappe_ROM_italiana.csv` e screenshot live originali presenti nella repository privata.
