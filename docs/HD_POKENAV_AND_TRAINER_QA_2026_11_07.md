# QA PokéNav e verifica dei salvataggi Allenatore — 7 novembre 2026

## Scopo e provenienza

La fase verifica la navigazione autentica `Percorso 112 → START → PokéNav → START → Percorso 112` usando il salvataggio originale privato `Salvataggi_privati/zone-seeds/Z08.sav`, comandi GBA e due processi mGBA indipendenti. Nessuna scrittura a ROM, RAM, SRAM, collisioni o script.

Il PokéNav non viene ricostruito: i 240×160 pixel originali vengono ripetuti esattamente 4× nella viewport logica 960×640. Il motore originale della ROM italiana BPEI porta il `callback2` al valore osservato **0x081C6F09** (modalità Thumb) durante il menu PokéNav; il renderer torna a WORLD solo dopo il riconoscimento della camera e il callback di esplorazione **0x08085E71**. L'indirizzo è un **witness osservato nel replay SHA-1 vincolato**, non un'API generale portabile ad altre ROM. Consultare la logica degli start menu originale in [pret/pokeemerald](https://github.com/pret/pokeemerald/blob/master/src/start_menu.c).

## Confronti effettuati

| Scena originale | Frame GBA | Campioni | FULL 4× | WORLD | Differenze RGB |
| --- | --- | ---: | ---: | ---: | ---: |
| Apertura PokéNav | 4850–5208 | 180 | 180 | 0 | **0** |
| Chiusura PokéNav e ritorno | 5570–5928 | 180 | 8 | 172 | **0** |

- Apertura: `local-output/qa-video/pokenav-apertura-20261107-191740-021143/report.json`, confronto video accanto. La schermata osservata è «NAVIGATORE POKÉMON», con Mappa Hoenn, Virtù, Sfidafonino, Speciali. Screenshot locale `local-output/launcher/pokenav-screenshot.png`.
- Ritorno: `local-output/qa-video/pokenav-ritorno-20261107-191746-739509/report.json`. WORLD ritorna al **frame 5586**, nessun rientro improprio nella mappa durante la scena fissa.
- I report confrontano i pixel RGB **prima** della codifica H.264: in FULL tutti i 614.400 pixel derivano dalla ROM originale; nella mappa il confronto con stock copre i 38.400 pixel nativi e non certifica la periferia HD che la GBA non mostra.
- I replay di partenza vengono **derivati da un'unica fonte** `Salvataggi_privati/zone-seeds/Z08.numel-battle.txt` usando `route112_startmenu_replay`: tre pressioni GIÙ aprono il PokéNav; per tornare B e ancora B chiudono il dispositivo e START. I replay generati non vengono distribuiti.

## Schermata interna Sfidafonino

È stato inoltre aperto, tramite due pressioni GIÙ e A nel PokéNav originale, il sottomenu **SFIDAFONINO**. Replay locale `local-output/launcher/pokenav-sfidafonino-replay.txt`; confronto indipendente `local-output/qa-video/custom-20261107-192319-324299/report.json`. **180/180 frame in FULL 4×, 0 differenze RGB, callback BPEI PokéNav 0x081C6F09** osservato in tutti i campioni. Screenshot privato `local-output/launcher/pokenav-sfidafonino-screenshot.png`.

La schermata mostra le statistiche **Registrati 37** e **Lotte 122** del salvataggio. Sono contatori grafici originali: non dimostrano che esista una rivincita attualmente disponibile. Non dichiarare una lotta Allenatore o doppia certificata sulla base di questi soli valori.

## Test, GUI e limiti

`research/qa_capture_video.py` ora offre `--preset pokenav-apertura` e `--preset pokenav-ritorno` senza un secondo proprietario degli input. Il test `validate_scene_preset` non dà PASS sulla mera corrispondenza RGB: l'apertura richiede il reale callback BPEI PokéNav in FULL e il ritorno richiede la ripresa autenticata di WORLD. La clip di apertura comincia **dopo** il cambio callback e non pretende un precedente campione WORLD assente dalla finestra. I due test ROM-free verificano la costruzione degli input e le condizioni di validazione.

Il launcher GUI `EmeraldHD.exe` comprende adesso **13 scenari QA** (gli ultimi due dedicati a PokéNav), senza ulteriori file BAT; compilazione Win32 con `-Wall -Wextra -Werror`, preflight 8/8 PASS; backup precedente `local-output/launcher/history/EmeraldHD-before-pokenav-QA-20261107.exe`. Suite complessiva **183/183 PASS**, log `local-output/launcher/pokenav-full-suite.log`.

### Verifica candidati Allenatore

L'audit read-only `research/qa_trainer_seed_audit.py` mostra che **tutti i sei** trainer template del Percorso 112 risultano sconfitti nei salvataggi funzionanti `Z08.sav` e nel salvataggio pubblico originale recuperato. Il salvataggio `user_complete_flash128.sav` ha due trainer flag ancora non impostati (ID 213, 746), ma lo stock mGBA caricato con lo stesso replay mostra il menu «NUOVO GIOCO» anziché «CONTINUA»: quindi non è certificata la caricabilità di quella partita e non si usa per attestare incontri. I test di autenticità dei flag ROM/Flash non certificano visibilità, percorribilità, rematch o battaglia reale. Le prove di confronto si trovano in `local-output/launcher/trainer-loadability-*-1600.json` e `trainer-*-route112-20261107.json`.

**Non dichiarare certificate** lotte contro Allenatori, doppie o cinematiche scriptate finché non viene riprodotto un incontro autentico stock/HD. I test PokéNav non modificano in alcun modo il percorso di rendering della lotta.

Tutti gli asset, le clip, i salvataggi e il dump rimangono locali. Nessun push o upload.
