# Validazione dei renderer e del compositor offline — 2026-11-01

## Risultato principale

**518/518 mappe della ROM italiana BPEI verificate:** i framebuffer RGBA8888 generati dal decoder Python `research/emerald_render.py` sono **identici byte per byte** a quelli del renderer C `research/native/emerald_map.c`.

- Input: dump italiano fornito privatamente dall'utente, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`.
- Viewport: **240×160 px**; centro di ogni layout spostato di **(+3,+7) pixel**.
- Esito: 518 uguaglianze, 0 errori C, 0 differenze, 0 errori Python.
- Verifica indipendente: quattro ulteriori casi su mappe diverse e risoluzioni 240×160, 480×320 e 960×640, tutti pixel-identici.
- È stato provato che il PNG salvato dalla sola libreria standard di Python decodifica esattamente nello stesso RGBA.

Per ripetere localmente:
```bash
python research/compare_native.py --rom "/percorso/privato/Pokemon - Versione Smeraldo (Italy).gba" --width 240 --height 160 --output local-output/compare.json
```

`--rom` accetta anche un archivio ZIP con una sola ROM GBA. Il programma richiede un compilatore C (GCC) e **non esporta alcun asset grafico o binario del gioco**: salva solo dati numerici del test.

## Compositing di mappe collegate

Il nuovo `research/connected_render.py` assembla le mappe sovrapposte al viewport usando gli **offset originali** e la **mappa attiva come origine locale**.

- Visita solo layout connessi che intersecano realmente la visuale corrente.
- Non impone un unico atlante globale, potenzialmente inconsistente a causa dei 4 cicli segnalati.
- Disegna la mappa attiva per ultima per preservarne i pixel.
- Segnala le posizioni alternative in conflitto: non sposta i layout né corregge la ROM.
- In un test con ROM italiana, vista 960×640 centrata su Petalburgo (`0:0`), sono state incluse **quattro mappe originali** e non sono stati individuati conflitti locali nella viewport campionata.
- I render statici delle rotte `0:26` e `0:28` sono stati generati separatamente.

Comando:
```bash
python research/connected_render.py --rom "/percorso/privato/Pokemon - Versione Smeraldo (Italy).gba" --group 0 --map 0 --width 960 --height 640 --output local-output/petalburgo.png
```

L'immagine PNG ottenuta è un'anteprima offline dal dump dell'utente e **non deve essere committata**.

## Regole sui bordi

- `border=black`: lascia nero fuori dal layout; parità con il renderer C verificata.
- `border=rom`: usa i quattro metatile del bordo di `MapLayout.border` (2×2), pensato per conservare i limiti originali degli interni.
- **La fase del pattern 2×2 e la resa definitiva dei bordi richiedono confronto in mGBA in esecuzione**; non sono ancora validate per tutte le scene.
- Non si aggiungono stanze, pavimenti o regioni giocabili.

## Test e ciò che NON è dimostrato

- **17 test automatizzati sintetici**: parser, LZ77, palette, layer, trasparenza, ROM border, PNG, uguaglianza C/Python, mosaico di mappe e rilevamento di conflitti.
- GitHub Actions non riceve la ROM commerciale, quindi verifica soltanto le fixture sintetiche e i cataloghi.
- Le 518 uguaglianze C/Python provano la coerenza interna dei **decoder statici**, NON una corrispondenza col rendering mGBA in esecuzione, le animazioni, gli NPC, i salvataggi o l'intera avventura.
- L'anchoring locale è un prototipo offline: non acquisisce ancora lo stato della telecamera dalla RAM emulata.
- Alcune mappe cambiano metatile durante il gameplay e la ROM statica non rappresenta quello stato.

## Cosa resta

1. Acquisire il gruppo/mappa e la posizione della telecamera dal runtime mGBA senza offset inventati.
2. Dimostrare pixel equivalence del viewport centrale rispetto a screenshot reali mGBA.
3. Comporre effetti, NPC, sprite con priorità e palette animate; aggiornare tileset dinamici.
4. Calcolare la maschera del campo visivo raggiungibile e applicare estensioni naturali fuori dalla mappa originale.
5. Testare mappe interne, dungeon, fondali e transizioni a 240/480/960.

Vedi [roadmap](ROADMAP.md), [audit dei raccordi](CONNECTION_AUDIT.md), [politica degli interni](INTERNALS_POLICY.md).
