# Rapporto consolidato delle ricognizioni — 2 novembre 2026

**937 movimenti tracciati · 88 coppie fotografiche originali/HD (176 PNG) · 7 ambienti registrati · 0/518 mappe certificate complete.**

ROM originale italiana BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, core mGBA 0.10.5. Le immagini riservate rimangono nella repository privata. Il centro 240×160 del frame HD proviene dal core live mGBA dello stesso istante: **non** è un confronto con una seconda istanza stock, e le estensioni HD periferiche non sono ancora certificate.

## Copertura attuale verificata

| Ambiente | Movimenti registrati | Coppie di confine conservate | Stato |
|---|---:|---:|---|
| `0:9` Albanova esterno | 697 | 38 | IN_PROGRESS |
| `0:16` Percorso 101 | 65 | 2 | IN_PROGRESS |
| `1:0` Casa protagonista PT | 99 | 22 | IN_PROGRESS |
| `1:1` Casa protagonista P1 | 20 | 5 | IN_PROGRESS |
| `1:2` Casa rivale PT | 6 | 0 | IN_PROGRESS |
| `1:3` Casa rivale P1 | 25 | 19 | IN_PROGRESS |
| `1:4` Laboratorio Pokémon | 25 | 2 | IN_PROGRESS |
| **Totale** | **937** | **88** | **0 completi** |

I tracciati registrano ogni spostamento effettivo, le immagini soltanto le coordinate di margine autorizzate dai manifest. I movimenti ripetuti non comportano nuovi PNG. Mancano controlli esaustivi di collisioni e warp, geometria dei bordi fisici e replay stock sincronizzato. Non inferire il completamento da una passeggiata sulle sole celle del bordo rettangolare ROM.

## Giornale delle cinque nuove esecuzioni mGBA

| Sessione | Nuovi movimenti reali | Nuove coppie | Conferme e limiti |
|---|---:|---:|---|
| [1](QA_NEW_PRIVATE_FIELDWORK_ROUND1_2026_11_02.json) | 196 | 3 | Albanova esterno e primo ingresso nel Percorso 101 |
| [2](QA_NEW_PRIVATE_FIELDWORK_ROUND2_2026_11_02.json) | 178 | 1 | Nuova cella sul margine ovest del Percorso 101 |
| [3](QA_NEW_PRIVATE_FIELDWORK_ROUND3_2026_11_02.json) | 7 | 1 | Ingresso nella casa protagonista PT e scala caricata verso P1, ma nessun nuovo passo in P1 |
| [4](QA_NEW_PRIVATE_FIELDWORK_ROUND4_2026_11_02.json) | 109 | 0 | Giro addizionale per Albanova; tentativo verso laboratorio non lo raggiunge |
| [5](QA_NEW_PRIVATE_FIELDWORK_ROUND5_2026_11_02.json) | 23 | 0 | **Ingresso al laboratorio 1:4 confermato dal cambio di MapHeader**; non confermati nuovi passi dopo il warp, quindi zero nuove foto lab |

**Totale esecuzioni nuove: 513 movimenti reali e 5 nuove coppie.** A queste si aggiunge un **import storico separato** di 88 movimenti reali precedentemente acquisiti e 21 coppie autentiche filtrate (non una nuova esecuzione): [report](QA_HISTORIC_88_PERIMETER_IMPORT_2026_11_02.json). Inizio intervento: 336 movimenti e 62 coppie dopo la pulizia. Stato attuale: 937 movimenti e 88 coppie.

## Rischi e blocchi accertati

1. **Lab 1:4:** il cambio di mappa verso l'interno è verificato alla sessione 5 (frame 13530); il lettore posizioni EWRAM non ha registrato passi successivi. Potrebbe trattarsi di input bloccati o di rilevazione EWRAM non valida per quell'interno. **Non affermare che il laboratorio sia stato perimetrato.** Prossimo passo: acquisizione diagnostica *privata* di stato e input sul warp, controllo coordinate con una seconda sorgente live indipendente e verifica delle condizioni di gioco, quindi reale camminata lungo i muri con fotografie solo quando servono.
2. **Percorso 101 0:16:** nessun perimetro completo e nessuna transizione a Solarosa verificata. La mappa ha 65 movimenti e due coppie di margine, non una copertura integrale.
3. **Albanova 0:9:** 697 movimenti in totale, 38 coordinate fotografiche sul bordo ROM. Mancano settori e verifiche di collisione/warp.
4. **Case e interni:** ai primi piani serve completare i confini *fisicamente raggiungibili*; i due piani terra rivali hanno rispettivamente ancora zero screenshot. Il bordo nord di edifici interni può essere la fila accessibile `y=2` davanti al muro non attraversabile, non il rettangolo ROM.
5. **Fidelity gate irrinunciabile:** confronto stock mGBA indipendente con identico stato/frame, controllo immagine centrale e pixel offscreen; la fedeltà originale ha priorità sul completamento geografico.

## Esecuzioni e validazioni

- [Sessione 1 e test GH Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41438437877)
- [Sessione 2 e test GH Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41439374147)
- [Sessione 3 e test GH Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41439913375)
- [Sessione 4 e test GH Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41440707738)
- [Sessione 5 e test GH Actions](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41441255377)
- `python research/fieldwork_coverage_audit.py --pixel-check` richiede Pillow e verifica per ogni coppia trattenuta dimensioni, SHA-256 del PNG e crop originale centrato; non certifica i margini HD né le collisioni nel gioco.

**Nessuna casella della checklist 518 mappe è stata spuntata.**
