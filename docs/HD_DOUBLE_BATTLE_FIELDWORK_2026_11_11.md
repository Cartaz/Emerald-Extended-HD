# Ricognizione originale-first delle lotte doppie — 11 novembre 2026

## Perimetro e metodo
Fonte di verità: ROM privata italiana Pokémon Smeraldo BPEI, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, e salvataggio autentico Z08 (`Salvataggi_privati/zone-seeds/Z08.sav`, SHA-256 `9627d6f03b0b77811a7c1d33245c57a2221638132dbfdc21bd15ea010e4f4ace`). Tutti gli spostamenti sono sequenze originali del joypad GBA, riprodotte su mGBA stock. Nessuna iniezione nel core, modifica di flag, memoria, ROM o salvataggio e nessun caricamento a GitHub.

I flag di sconfitta non impostati e le connessioni tra mappe sono **candidati**, non prove di sfide disponibili. Lo script trainerbattle deve essere osservato nel runtime per dichiarare PASS una lotta doppia.

## Due veri script double presenti nel dump

Il valore `TRAINER_BATTLE_DOUBLE=4` è definito nel progetto originale `pret/pokeemerald/include/constants/battle_setup.h` ed è usato dalla macro `trainerbattle_double` in `asm/macros/event.inc`.

| Mappa ROM | ID Allenatore | Coordinate ObjectEvent | Byte script | Flag Z08 |
|---|---:|---|---:|---|
| `0:38` (Percorso 123) | 484 | (38,13) e (37,13) | 4 | Non impostato |
| `0:24` (Percorso 109) | 680 | (8,41) e (9,41) | 4 | Non impostato |

**Precisazione:** le due coppie di coordinate indicano due template ObjectEvent riferiti al medesimo ID Allenatore su ciascuna mappa. Non certificano una sfida simultanea con due Allenatori distinti. Il valore di script 4 indica invece un *incontro doppio* secondo il codice originale. Non è ancora stato avviato alcuno di questi incontri in stock; nessun PASS double dichiarato.

File temporanei di ricognizione (privati e ignorati da Git) in `local-output/camera-gym-diagnostic/`: `double_candidates.py`, `double_candidates.txt`, `paths_double.py`.

## Percorso autentico esplorato partendo da Z08

1. Replay del salvataggio: mappa `0:27` (Percorso 112), passaggio a `0:26` (Percorso 111) osservato al **frame 5400**.
2. Gli ostacoli dinamici del Percorso 111 impediscono di usare un semplice BFS sui soli collision flags. Rilevati i Rock Smash ObjectEvents statici (18,101), (19,100), (19,101) nella ROM. Il gioco originale conferma la richiesta «Vuoi usare SPACCAROCCIA?»; con l'opzione SÌ mostra «SID usa SPACCAROCCIA!». L'oggetto a (18,101) viene superato e il giocatore raggiunge (18,102). Nessuna manipolazione di flag.
3. Dopo deviazioni pedonali e controllo delle coordinate lette in stock, il giocatore raggiunge **Ciclamipoli mappa `0:2` al frame 13040**, entrando da (13,139) sul Percorso 111 a (13,0) in città. Replay `local-output/camera-gym-diagnostic/route111_final_south.txt`.
4. Dal centro città, raggiunge **Percorso 110 mappa `0:25` al frame 14360**, via normale uscita sud. Replay `local-output/camera-gym-diagnostic/mauville_to_route110.txt`.
5. Sul Percorso 110 è arrivato fino a **(12,19)**, confermato da fotogramma stock `local-output/camera-gym-diagnostic/route110_south_probe-15300.png`. Il tragitto diretto verso sud incontra una distesa d'acqua. Il grafo statico dei metatile da solo la considera attraversabile, ma il runtime non avanza senza navigazione valida o MN appropriata. La deviazione pedonale per raggiungere Porto Selcepoli / Percorso 109 resta **aperta**; non dichiarare raggiunta la mappa `0:24`.

**Nuova diagnosi dei tile (stesso replay stock):** sul Percorso 110 il metatile a (12,20) ha `behavior=21` (`0x15 = MB_OCEAN_WATER` nel sorgente originale) **ma il bit statico collision è 0**; a (12,19) il behavior è invece 0, terreno normale. Pertanto il BFS che controllava solo collisioni etichettava erroneamente come percorribile a piedi l'acqua. Il piano corretto deve tenere conto almeno di `metatile behavior + condizioni del giocatore/mezzi + ObjectEvents`, e confermare gli spostamenti con il core originale. La nuova scansione `local-output/camera-gym-diagnostic/route110_water_mask.py` trova un tragitto di terra verso sud ignorando gli oggetti, ma **non** un percorso libero se tutti i template evento vengono trattati come ostacoli permanenti; ciò non è prova di impossibilità, perché gli NPC possono muoversi o essere invisibili. Una variante di walking reale ha raggiunto (3,29) lungo il sentiero occidentale, ma ha avviato una **lotta selvatica contro Gulpin livello 12**, non una doppia (fotogramma `route110_west_footpath-17300.png`). Da (12,19), il semplice tasto A verso l'acqua non ha aperto un'azione Surf confermata; nessun raggiungimento artificiale della costa sud è stato dichiarato.

Per la mappa `0:38`, il grafo collega `0:27 → 0:26 → 0:2 → 0:33 → 0:38`. È un collegamento topologico, non un replay certificato: l'eventuale attraversamento dell'acqua sul Percorso 118 va verificato nel gioco.

## Stato renderer/fog e QA

Nel frattempo, la Palestra Cuordilava `4:1`/ `4:2` resta in `ORIGINAL_FULLSCREEN` 4× per mancata autenticazione camera con `WEATHER_FOG_HORIZONTAL=6`. Il debug PPU con `BLDCNT=0x1E40`, `BLDALPHA=0x080C` e VRAM live dimostra che l'overlay nebbia originale invalida il match RGB diretto; una forzatura camera non è ammissibile. Report fog: `local-output/qa-video/lavaridge-gym-fog-20261111/report.json`, 180/180 RGB PASS, nessuna estensione interna certificata.

Test ROM-free con MinGW GCC disponibile nel PATH: **185/185 superati, zero skipped**. Il test `tests/test_hd_camera_witness.c` tutela sia fade nero sia overlay chiaro che rende impossibile la prova colore della camera. `git diff --check` PASS. La build produttiva e l'hub installato non sono stati sostituiti dalla build diagnostica isolata.

## Attività da completare, senza saltare la verifica originale

- Scegliere un tragitto originale percorribile sul Percorso 110, oppure FLY/SURF autentici dal menu per raggiungere il Percorso 109 o 123 senza iniezioni di stato.
- Avviare almeno una battaglia `TRAINER_BATTLE_DOUBLE` in mGBA stock e controllare sul framebuffer che siano presenti due Pokémon per parte.
- Creare un replay deterministico della transizione e una finestra QA stock-vs-HD; distinguere il fullscreen 4× da un WORLD HD effettivamente autenticato.
- Integrare nello strumento QA solo il replay realmente verificato, non i candidati statici.
