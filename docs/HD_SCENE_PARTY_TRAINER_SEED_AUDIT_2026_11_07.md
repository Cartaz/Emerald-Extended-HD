# Scene Squadra e audit dei salvataggi per Allenatori — 7 novembre 2026

## Metodo

Tutti i test usano la ROM originale italiana Pokémon Smeraldo `BPEI` con SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, due processi indipendenti di mGBA stock e HD con input GBA identici e confronto RGB *prima* della codifica MP4. Non vengono scritti ROM, RAM emulata o salvataggi sorgente.

## Menu Squadra Pokémon — prove autentiche

La vista **POKÉMON** selezionata dal menu START è una scena originale distinta dalla Borsa. Il callback originale BPEI `0x081AFCB9` è stato osservato sul replay senza modificarlo. La visuale viene ingrandita esattamente quattro volte (240×160 → 960×640) quando il gioco lascia la camera overworld; i singoli sprite, i nomi e i pannelli della squadra provengono unicamente dalla schermata GBA originale.

- `--preset squadra-apertura`: **180/180 frame PASS**, **171 FULL**, 0 differenze RGB, callback originale osservato. Passaggio dalla mappa alla fase NATIVE al frame 4802 e a FULL al frame 4818. Report `local-output/qa-video/squadra-apertura-20261107-190805-479335/report.json`, screenshot privato `local-output/launcher/route112-party-screenshot.png`.
- `--preset squadra-ritorno`: **180/180 frame PASS**, 12 FULL + 168 WORLD, 0 differenze RGB, ritorno alla camera HD al frame **5574** dopo la chiusura della Squadra e del menu START. Report `local-output/qa-video/squadra-ritorno-20261107-190846-007068/report.json`.

I due preset sono stati rieseguiti dopo l'integrazione del generatore comune e superano anche il controllo *della scena richiesta*, non soltanto la parità RGB nel rettangolo centrale.

La funzione `route112_startmenu_replay(original, scene, close_menu)` è **unica** per Borsa e Squadra, con input originali riprodotti fino al frame 4700 e successivamente menu a una o due pressioni GIÙ, A, B. Non esistono file replay duplicati come dipendenze operative: entrambe le varianti derivano da `Salvataggi_privati/zone-seeds/Z08.numel-battle.txt` (privato) e dal seed Flash128 in sola lettura `Z08.sav`. Il controllo `validate_scene_preset` riconosce `borsa-apertura/ritorno` e `squadra-apertura/ritorno`, verifica la callback fissa BPEI specifica per l'apertura, la presenza della camera overworld, e la modalità finale prevista. Il motore HD continua a usare un **router generico di scena**, senza hardcode degli indirizzi di Borsa/Squadra nel renderer.

Il menu **Registra video QA** di `EmeraldHD.exe` ora offre **11 scenari**. Il preflight dell'eseguibile candidato è 8/8; la versione precedente è conservata in `local-output/launcher/history/EmeraldHD-before-party-QA-20261107.exe`.

## Salvataggi e lotte contro Allenatori: distinguere candidati da prove

Un nuovo audit read-only (`research/qa_trainer_seed_audit.py`) ricostruisce il più recente `SaveBlock1` dai settori Flash128 validati e firmati; non presume che l'ordine fisico dei settori corrisponda al loro ID. Verifica la ROM originale SHA-1, legge i template oggetti della mappa dal puntatore originale `MapHeader.events`, richiede uno script con opcode `trainerbattle` (0x5C) e ottiene il `trainerId`. Il flag sconfitto viene letto in sola lettura al bit `TRAINER_FLAGS_START + trainerId` (`TRAINER_FLAGS_START=0x500`) dai `flags` di `SaveBlock1` (offset originale +0x1270).

Risultati per Percorso 112, mappa BPEI 0:27 (6 template Allenatori):

| Sorgente | Flag già impostati | Candidati non sconfitti | Avvio della partita verificato? |
|---|---:|---:|---|
| `Salvataggi_privati/zone-seeds/Z08.sav` | 6/6 | 0 | Sì, usato nei replay mGBA stock/HD |
| `Salvataggi_privati/recuperati/user_complete_flash128.sav` | 4/6 | 2 (ID Allenatore 213 e 746) | **No, non certificato**: nel replay di avvio stock fino al frame 1600 appare soltanto `NUOVO GIOCO / OPZIONI`, non una partita attiva |

**Non confondere flag non impostati con lotta giocabile:** la checksum valida non garantisce che il gioco mostri `CONTINUA`, né che il singolo trainer sia effettivamente presente e capace di avviare una lotta. Non modificare flag nel salvataggio e non forzare callback, RAM, eventi o sprite per produrre un falso caso positivo. L'audit restituisce `runtime_loadability: UNVERIFIED` e `actual_battles_observed: 0` finché una battaglia non è osservata autenticamente.

Report privati: `local-output/launcher/trainer-seed-z08-candidates.json`, `trainer-seed-user-complete-candidates.json`. Prova di caricamento separata `local-output/launcher/trainer-seed-user-boot1600.json`, immagine stock `local-output/launcher/trainer-seed-user-boot1600/originale.png`. Test puri ROM-free `tests/test_qa_trainer_seed_audit.py` (5/5) verificano selezione dei settori, supporto RTC, checksum, bit flag e script testimoniato.

Fonti per la struttura, non prove sostitutive del runtime:
- https://github.com/pret/pokeemerald/blob/master/include/global.h (`SaveBlock1.flags`).
- https://github.com/pret/pokeemerald/blob/master/include/constants/flags.h (`TRAINER_FLAGS_START`).
- https://github.com/pret/pokeemerald/blob/master/src/battle_setup.c (`GetTrainerFlagFromScriptPointer`).
- https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h (`ObjectEventTemplate`).
- https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_112 (Allenatori reali del percorso).

## Gate finale e regressioni

- Suite ROM-free complessiva `python -m unittest discover -s tests -v`: **183/183 PASS**, ultimo log `local-output/launcher/release-party-trainer-final-suite.log` (include i 5 test sul Flash/flag/script).
- Borsa dopo il riordino dell'unico generatore: **180/180 frame PASS**, callback originale atteso e 0 differenze RGB, `local-output/qa-video/borsa-apertura-20261107-191654-234363/report.json`.
- Lotta Numel dopo il riordino: **180/180 frame PASS**, 0 differenze RGB, nessuna riattivazione illegale della mappa, `local-output/qa-video/lotta-numel-20261107-191701-471168/report.json`.
- Launcher `EmeraldHD.exe` compilato con `-Wall -Wextra -Werror`, preflight 8/8 PASS; voce GUI «Squadra Pokémon: ritorno alla mappa» selezionata realmente tramite Computer Use, risultato `video-party-return terminato: PASS (exit 0)`.

## Limiti ancora aperti

Non è stata ancora riprodotta una lotta contro un Allenatore non sconfitto e non si può dichiarare verificata la lotta doppia Bryant/Shayla. Serve un save realmente caricabile con due allenatori ancora sfidabili, oppure un replay autentico dalla nuova partita. Le scene precedentemente certificate (intro, Borsa, Numel, ritorno, dialoghi e titolo) non vengono modificate dal nuovo audit; tutte le modifiche restano locali, senza commit/push o pubblicazione dei dati di gioco.
