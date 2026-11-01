# Hoenn 4× — Sweep integrale dopo il ripristino dei bordi ROM

**Data:** 2026-11-01. **Stato:** completato lo sweep *geometrico* di tutte le 518 mappe, non ancora il calcolo delle posizioni realmente raggiungibili o la ricostruzione dei tile mancanti.

## Obiettivo e criterio

La visuale desiderata è **960×640 pixel**, pari a **60×40 metatile** da 16 pixel. Per non falsare la valutazione abbiamo usato tre provenienze distinte:

1. `LAYOUT_ROM`: terreno effettivamente memorizzato nella ROM italiana.
2. `BORDER_ROM`: bordo autentico `MapLayout.border`, ripetuto soltanto entro **7 metatile (112 px)** dai confini del layout.
3. `UNRESOLVED`: area priva di terreno autentico/connessioni/bordo entro l'inviluppo teorico.

Le mappe collegate sono posizionate tramite offset della ROM, con origine **locale alla mappa attiva**. Nessuna ROM o grafica commerciale viene caricata su GitHub.

**ATTENZIONE:** per essere conservativi lo sweep considera *ogni* metatile di ogni mappa come possibile centro della telecamera, compresi muri, mare non navigabile e zone non accessibili. Non tiene ancora conto di collisioni, clamp della telecamera, warp e stato degli script. I risultati sono un **limite superiore**, non una lista di tile da disegnare obbligatoriamente.

## Risultato — atlante esterno principale (49 mappe)

| Metrica | Metatile |
| --- | ---: |
| Inviluppo geometrico conservativo | 253.860 |
| Layout autentici presenti | 122.580 |
| Lacune dell'inviluppo precedente | **131.280** |
| Bordo ROM recuperato (solo grafica originale) | **41.818** |
| Lacune residue dopo il bordo ROM | **89.462** |
| Riduzione ottenuta senza creare tile | **31,85%** |

L'atlante principale dei 49 layout originali misura **12.800×6.128 px**. Per la maschera viene aggiunto il margine esterno della viewport, quindi la griglia di lavoro è **860×423 metatile**. Gli otto rilievi sui cicli del grafo equivalgono a **quattro coppie con posizionamenti globali incompatibili**; non si devono forzare coordinate universali durante il gameplay.

## Risultato — tutte le 518 scene della ROM

- **518/518 mappe** analizzate; **315.712** possibili centri camera a griglia di metatile valutati.
- **68 mappe esterne**: 9 città, 7 paesi, 41 percorsi terrestri, 11 percorsi oceanici.
- **14 mappe subacquee**, **105 sotterranee**, **307 interne**, **24 basi segrete**.
- I centri di camera che presentano geometria non coperta, prima del filtro di accessibilità, sono **264.780 su 315.712**. Questo numero non indica che vi siano 264.780 posizioni effettivamente esplorabili con tile neri.
- **Non estendere automaticamente gli interni**: il nero attorno a case, negozi e sale può essere intenzionale; conservare la policy documentata in [INTERNALS_POLICY.md](INTERNALS_POLICY.md).
- Grotte, fondali e mappe con effetti dinamici richiedono condizioni di rendering specifiche. Le statistiche geometriche non ne dimostrano l'accuratezza visuale durante il gioco.

## Le 16 macro-zone, ordinate per lacune ancora da esaminare

| Zona | Regione | Bordo ROM recuperato | Residuo da valutare |
| --- | --- | ---: | ---: |
| G15 | Mare sud-orientale | 5.033 | **11.048** |
| G08 | Arcipelago di Bluruvia | 4.009 | **9.182** |
| G12 | Costa orientale boscosa | 4.284 | **7.551** |
| G01 | Nord-ovest roccioso | 3.136 | **7.477** |
| G16 | Rotte oceaniche meridionali | 3.584 | **6.486** |
| G11 | Corridoio centro-sud | 2.697 | **6.472** |
| G09 | Sud-ovest terrestre | 2.604 | **5.758** |
| G02 | Ceneri del nord | 2.619 | **5.659** |
| G13 | Mare nord-orientale | 2.002 | **5.011** |
| G05 | Foresta pluviale settentrionale | 2.590 | **4.447** |
| G14 | Mare orientale centrale | 1.687 | **4.232** |
| G06 | Foresta pluviale orientale | 1.729 | **4.176** |
| G07 | Ovest continentale | 1.351 | **3.378** |
| G03 | Deserto settentrionale | 1.678 | **3.120** |
| G10 | Pianure centrali | 1.835 | **3.107** |
| G04 | Pendici vulcaniche | 980 | **2.358** |
| **Totale** | **16 zone** | **41.818** | **89.462** |

Le macro-zone ereditano i 16 identificativi geografici del precedente studio conservativo. I colori della mappa non certificano la natura del suolo: sono aree di **revisione**, non etichette automatiche di acqua/foresta/montagna.

## File riproducibili

- `research/hoenn_4x_sweep.py`: codice **stdlib-only** che legge la ROM BPEI verificata, percorre tutti i 518 MapHeader, ricostruisce le connessioni locali, calcola l'inviluppo 960×640 e produce il report numerico.
- `tests/test_hoenn_4x_sweep.py`: regressioni su fixture inventate, senza dati Nintendo.
- Artefatti privati della conversazione: `all_518_camera_coverage.csv`, `sweep_summary.json`, mega-immagine Hoenn 12.800×6.128 con bordo originale, heatmap, dashboard HTML e maschere 16 zone. **Non committare le immagini derivate dalla ROM.**

Per ripetere l'audit numerico senza grafica:

```bash
python research/hoenn_4x_sweep.py \
  --rom "/privato/Pokemon - Versione Smeraldo (Italy).zip" \
  --output ./local-output
```

Output: `hoenn_518_map_sweep.csv` e `hoenn_4x_sweep_summary.json`. Non includono tileset, ROM, screenshot o salvataggi.

## Prossima fase: ridurre il residuo reale prima di disegnare

1. Integrare collisione/behavior dei metatile, ingressi/warp e limiti reali della telecamera: **non usare l'inviluppo conservativo come lista di riempimento**.
2. Validare le transizioni reali su mGBA in tre classi: terra/costa, percorsi oceanici con Surf, grotte e fondali con immersione.
3. Segmentare le sole lacune **effettivamente renderizzabili**, distinguendo i bordi autentici già riutilizzati e i casi di revisione manuale.
4. Preparare piccoli prototipi di fondo non-interattivo, prima nelle aree a mare uniforme, poi nei boschi; nessuna nuova costa o topologia senza prova.
5. Validare a campioni controllati il lago sud-ovest di Petalipoli, il percorso delle ceneri a nord e le estremità intorno a Bluruvia.
6. Integrare nel compositor lo stato dinamico e gli NPC fuori viewport originale prima di proclamare l'intera avventura giocabile in HD.

## Fonti tecniche

- Decompilazione `pret/pokeemerald`: [src/fieldmap.c](https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c) (gestione `GetBorderBlockAt`, `MAP_OFFSET`, connessioni).
- Sorgenti e strutture: [include/global.fieldmap.h](https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h).
- Rapporto precedente: [AUTHENTIC_ROM_BORDERS_2026_11_01.md](AUTHENTIC_ROM_BORDERS_2026_11_01.md).

**Questa milestone completa lo sweep di coverage a 4×, non la ricostruzione di ogni terreno mancante né il test gameplay su tutte le mappe.**
