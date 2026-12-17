# QA delle schermate a inquadratura fissa — Borsa e menu START (7 novembre 2026)

## Obiettivo e comportamento originale

Sono state verificate autenticamente le transizioni *mappa HD → menu START → Borsa → menu START → mappa HD* usando esclusivamente input del controller GBA e il salvataggio Flash128 di ricerca privato, senza scrivere nella RAM emulata, alterare la ROM, i salvataggi o introdurre grafica.

Il menu START di Pokémon Smeraldo è una **sovrapposizione sulla mappa**: `ShowStartMenu` sospende gli ObjectEvent e blocca i controlli del giocatore, ma non sostituisce il callback `CB2_Overworld`. Perciò resta al suo posto nella schermata originale, sovrapposto al terreno ROM autentico esteso. Non viene allargato forzatamente, cosa che provocherebbe un salto di scala senza dissolvenza. La **Borsa** passa invece a un callback dedicato mediante `CB2_BagMenuFromStartMenu` e si mostra come vera scena fissa a tutto schermo (960×640, nearest-neighbour 4×).

Fonti: codice GBA originale decompilato [`pret/pokeemerald/src/start_menu.c`](https://github.com/pret/pokeemerald/blob/master/src/start_menu.c), funzioni `ShowStartMenu` e `StartMenuBagCallback`; mGBA stock 0.10.5 con ROM italiana BPEI (SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`). Non applicare queste regole a tutte le cinematiche, in cui possono intervenire altri callback o VRAM.

## Prove reali

Replay unico iniziale: `Salvataggi_privati/zone-seeds/Z08.numel-battle.txt`, già certificato, ritagliato deterministamente fino al frame 4700 (origine Cuordilava / Percorso 112). Il generatore `route112_bag_replay` aggiunge a quell'unico prefisso le pressioni START, GIÙ, GIÙ, A, e per il ritorno B, B. Non esistono copie autorevoli alternative del percorso. I file temporanei vengono distrutti dopo le acquisizioni.

| Evento | Frame GBA effettivo | Prova |
| --- | ---: | --- |
| START sul Percorso 112 | 4701 | Overlay del menu senza cambiare callback del mondo |
| Apertura Borsa | 4818 | Inizia la modalità FULL originale 4×, non prima della dissolvenza |
| Borsa, scena STRUMENTI | 5080 circa | Screenshot privato `local-output/launcher/route112-bag-full-4x.png` |
| Uscita Borsa | dopo 5210 | Torna prima al menu START originale, senza inventare una camera |
| Chiusura menu START | 5574 | WORLD HD riattivato solo quando il matcher della camera è verificato |

Confronti stock/HD prima della codifica H.264, con effettivi pixel RGB nativi provenienti da due processi mGBA indipendenti:

- **Apertura Borsa**, frame 4800–5158: **180/180 campioni PASS**, 171 FULL, nessun mismatch; report `local-output/qa-video/borsa-apertura-20261107-180131-128725/report.json`.
- **Ritorno alla mappa**, frame 5550–5908: **180/180 campioni PASS**, 12 FULL e 168 WORLD, nessun mismatch; report `local-output/qa-video/borsa-ritorno-20261107-180137-916275/report.json`.
- Il menu START originale in sovrapposizione è verificato separatamente: `local-output/qa-video/custom-20261107-174941-952064/report.json`, 90 campioni WORLD, 0 differenze RGB centrali.

Questi controlli **non** costituiscono una certificazione della provenienza pixel per pixel di tutta la periferia world: solo la regione GBA ha un confronto stock diretto; FULL verifica invece 614.400 RGB da input originale per ogni frame. La Borsa non produce nuova arte.

## Controlli automatici e interfaccia

`research/qa_capture_video.py` dispone dei preset `--preset borsa-apertura` e `--preset borsa-ritorno` (6 secondi ciascuno) e usa `validate_scene_preset` per evitare falsi PASS quando non compare effettivamente una scena non-overworld FULL o non viene ripristinato WORLD. Ogni preset usa lo stesso seed read-only `Z08.sav` e input generati da un unico replay originale privato.

In `EmeraldHD.exe` il menu **Registra video QA** comprende ora nove voci; sono state aggiunte **Borsa: apertura** e **Borsa: ritorno alla mappa**, senza nuovi file BAT. La GUI è stata compilata con `-Wall -Wextra -Werror` e preflight 8/8; il vecchio hub è conservato in `local-output/launcher/history/EmeraldHD-before-bag-QA-20261107.exe`.

Due test ROM-free verificano l'identità e i limiti del generatore di input e che il rapporto non possa passare senza la prova di Borsa o senza il ritorno alla camera world. Suite complessiva **176/176 PASS**, log `local-output/launcher/bag-final-suite.log`.

## Limiti e prossima verifica

Resta da provare con salvataggi autentici **non ancora sconfitti** una lotta contro Allenatore e una lotta doppia, per poi estendere la matrice a missioni/cinematiche scriptate in mappa. Il Percorso 112 (parte nord) ospita nell'originale Emerald Bryant e Shayla, potenzialmente in lotta doppia, ma un template nella ROM o una descrizione su Bulbapedia **non** dimostrano che siano sfidabili dal salvataggio già avanzato: occorre osservare runtime, flag e lotta effettiva. Fonte [Bulbapedia — Hoenn Route 112](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_112).

Nessun commit/push e nessuna pubblicazione dei dump, save o media.
