# Baseline original-first: Sprite animati e ObjectEvent (7 novembre 2026)

## Evidenza nel software originale

Riferimenti: `pret/pokeemerald/include/global.fieldmap.h` e `pret/pokeemerald/include/sprite.h`, branch `master` consultato il 7 novembre 2026; `pret/pokeemerald/src/event_object_movement.c` e `pret/pokeemerald/src/sprite.c`. In `ObjectEvent` (stride `0x24`), `spriteId` e `graphicsId` sono rispettivamente a `+0x04` e `+0x05`. In `Sprite` (stride `0x44`), i campi sono `anims` a `+0x08`, `images` a `+0x0C`, `animNum` a `+0x2A`, `animCmdIndex` a `+0x2B`, `data[0]` a `+0x2E`, `inUse` a `+0x3E`; `subpriority` a `+0x43`. Le funzioni originali `AnimateSprites`, `AnimateSprite`, `BuildOamBuffer` separano lo stato corrente dell'animazione dalla definizione statica in ROM.

Questi **offset sono ipotesi strutturali per la ROM italiana BPEI**, da provare in partita stock tramite correlazione multipla: evento attivo, ID dello sprite, puntatori `anims`/`images` uguali alla tabella grafica nella ROM originale, `data[0]` uguale all'indice evento e flag `inUse`. Una scansione della RAM che non trovi corrispondenze robuste deve restituire `UNVERIFIED`, non un indirizzo presunto.

## Difetto osservato nella build HD

`research/native/hd_npc.h::sm_npc_frame` seleziona sempre il primo fotogramma della tabella di orientamento 1-4; `sm_hd_draw_live_npcs` scarta oggetti non stabilizzati. Pertanto gli NPC extra-view sono una dimostrazione parziale, **non** l'animazione originale. Non ci sono ancora prove sufficienti per introdurre automaticamente nuovi frame di camminata, priorità BG1 o riattivazione di ObjectEvent rimossi dal motore vanilla.

## Verifica falsificabile prima di cambiare il renderer

Aggiungere alla sonda indipendente `object_event_runtime_probe` una ricerca **sola lettura** di `gSprites` sull'EWRAM, ancorata agli ObjectEvent già convalidati e richiedendo almeno due correlazioni incrociate con la ROM. Registrare per ogni evento sprite `animNum`, `animCmdIndex`, `inUse`, `invisible`, `subpriority`. Eseguire sulla ROM BPEI autentica con replay originale Z01 e Z08, confrontando due frame consecutivi o più pose di movimento; non usare questi dati per disegnare nuovi fotogrammi fino alla corrispondenza originale mGBA/HD.

**Gate:** non alterare core/salvataggi/ROM; nessun nuovo pixel NPC HD senza una dimostrazione stock della posa, del posizionamento e della profondità. I test sintetici da soli non sono prova di equivalenza con il gioco.

## Risultati della prima scansione BPEI stock

Sonda locale compilata con `scripts/build-object-event-probe.sh` ed eseguita tramite `research/local_object_event_runtime_probe.py`, con lo stesso replay autentico di Albanova (`_migration/intro_italian_replay.txt`). Nessuna scrittura nel core o nel dump. `gObjectEvents=0x02037350` era già stato isolato tramite replay originale e ora funge da ancora indipendente per i singoli sprite.

| Scena originale | `gSprites` unico | Eventi abbinati | Stato |
|---|---|---:|---|
| Albanova frame 7000 | `0x02020630` | 3/3 | `SPRITE_SCAN status=1` |
| Albanova frame 7300 | `0x02020630` | 4/4 | `SPRITE_SCAN status=1` |

Esempio stock frame 7300: evento slot 2, sprite 3, grafica 9: `animNum=6`, `animCmdIndex=3`, `delay=8`, `invisible=1`, `subpriority=120`; evento slot 3, sprite 4, grafica 215: `animNum=14`, `animCmdIndex=1`, `delay=1`, `invisible=0`, `subpriority=136`. Sono **letture di stato**, non garanzia che la posa restituita dalla sola ROM sia già ricostruita correttamente. Report in `local-output/object-sprite-probe-z01-{7000,7300}-20261107.json`, volutamente non versionati.

Test aggiunto: `tests/test_live_sprite_memory_probe.py`, controlla correlazione valida, record corrotto e due basi indistinguibili con obbligo di stato `-1` (rifiuto). Suite Windows con `C:\\msys64\\mingw64\\bin` nel PATH: **151 test, 151 superati, 0 saltati**. Nessuna modifica visibile al renderer HD in questa fase.

**Da verificare prima della grafica animata:** semantica esatta `animCmdIndex`/frame in più fotogrammi stock, gestione `hFlip`/`vFlip`, posizione di sprite in movimento (`x2`, `y2`), BG1 e mascheramento su priorità/layer, sprite non più allocati e campioni Z08. Gli ObjectEvent ambigui del probe Z08 continuano a essere dichiarati tali; non utilizzare un tie-break senza prove temporali.
