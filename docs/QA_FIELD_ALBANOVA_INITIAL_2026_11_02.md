# Albanova — primo sopralluogo reale, 2 novembre 2026

**Avanzamento: 0/6 mappe COMPLETATE; 2/6 mappe osservate.** Nessun perimetro esterno o interno dichiarato completato, nessuna checklist spuntata.

## Fonti

- ROM originale italiana `BPEI`, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, letta da archivio AES-256-GCM privato e passata a libmGBA 0.10.5 tramite stdin, senza salvarne il contenuto in chiaro.
- Emulatore `mgba_sdl_world` dal run GitHub Actions [41350690337](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41350690337), eseguito con backend SDL dummy.
- Script di input dalla ricerca: `research/intro_input.py`, più pressione del tasto A per superare alcune scene obbligatorie e comandi controllati nella casa.
- Acquisizione vera via interposizione `SDL_UpdateTexture` (`research/field_capture_hook.c`). L'acquisizione intercetta la texture 960×640 del frame emulato, non ricostruisce screenshot statici dalla ROM.

## Scene riprodotte e identità mappa

| Frame | Identificazione | Prova | Categoria |
|---|---|---|---|
| 6870 | `0:9` LittlerootTown | Cambio `MapHeader` in mGBA | Caricata, non percorsa integralmente |
| 7000 | `0:9` | Vista HD di Albanova e framebuffer GBA centrale | Ricognizione durante intro |
| 7150 | `0:9` | Dialogo introduttivo con la madre | Ricognizione, nessun passo |
| 8000 | `0:9` | Dialogo introduttivo | Ricognizione, nessun passo |
| 8190 | `1:0` LittlerootTown_BrendansHouse_1F | Transizione reale prevista dallo script intro | Caricata, non percorsa integralmente |
| 10700 | `1:0` | Frame casa protagonista PT, periferia nera | Ricognizione |
| 10800–11850 | `1:0` | Comandi direzionali destra, sinistra, su; mobili, pareti e dialoghi osservati | Navigazione parziale, non perimetro |

**Test critico:** il framebuffer originale 240×160 può essere ricavato esattamente dalla regione centrale della texture HD `[360:600,240:400]` nello **stesso frame**. Questo è originale live mGBA, non un nuovo renderer interpretato. NON è ancora una validazione indipendente rispetto a una seconda istanza stock sincronizzata.

Una prova con `mgba_local_scout` e `mgba_sdl_world` usando soltanto lo **stesso numero** di frame sull'avvio della nuova partita ha mostrato fasi intro diverse: a frame 7000 il primo mostrava l'uscita dal camion e il secondo aveva già avviato il dialogo. **Nessun confronto cross-process è considerato PASS** su questi frame; serve riallineamento con uno stato identico prima del confronto pixel. Questo impedisce false dichiarazioni di regressione.

## Archivio

Pacchetto privato fornito nella conversazione: `Osservazioni_sul_campo_Albanova_Prima_Ricognizione.zip`. Contiene **4 coppie reali di PNG** (8 file), una coppia per ciascuno dei frame 7000, 7150, 8000, 10700, con file JSON (hash, stato, origine). Non pubblicare questi PNG in repository e non presentarli come quattro passi fisici.

Le directory dei passaggi numerati rimangono vuote fino alla validazione di coordinate, tile e movimento reale. I dati tecnici e il checkpoint sono in `osservazioni sul campo/albanova/README.md`.

## Prossima operazione (da svolgere, non simulata)

1. Portare il personaggio fuori dalla scena obbligatoria della casa (orologio al piano superiore), oppure raggiungere Albanova tramite Volo nella partita avanzata.
2. Registrare coordinate confermate di ogni passo sulla frontiera di collisione del layout `0:9` e un input replay.
3. Catturare esattamente una coppia `originale/step_NNNNN.png` + `hd/step_NNNNN.png` per ogni passo realmente concluso.
4. Solo allora segnare `0:9` completata; seguire `1:4`, `1:0,1:1,1:2,1:3`, poi `0:16` Percorso 101 in ordine concordato.

**Nessun risultato di perimetro completo è rivendicato.**
