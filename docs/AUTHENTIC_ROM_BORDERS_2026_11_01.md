# Ripristino dei border blocks originali — 2026-11-01

> **CORREZIONE SUCCESSIVA (vincolante):** questo documento descrive la prima implementazione, che ricopriva TUTTI i layout collegati con il loro bordo. Le osservazioni dell'utente hanno dimostrato che la composizione globale NON è il comportamento originale del gioco. Il renderer in-game è stato sostituito con la logica della SOLA MAPPA ATTIVA e delle connessioni dirette. La fascia di 7 metatile era un'ipotesi conservativa, non una verifica di ogni camera vanilla. Per il comportamento attuale consultare [ACTIVE_MAP_BORDER_CORRECTION.md](ACTIVE_MAP_BORDER_CORRECTION.md) e [FIDELITY_BASELINE_ACTIVE_MAP_2026_11_01.md](FIDELITY_BASELINE_ACTIVE_MAP_2026_11_01.md). I vecchi conteggi di bordo non certificano visibilità originale.

## Problema osservato

Nei prototipi precedenti, fuori dalle dimensioni delle mappe autentiche e dove non esistevano connessioni, il compositor disegnava immediatamente il nero. In Pokémon Smeraldo originale si usa invece un **pattern 2×2 di metatile definito da `MapLayout.border`**. Questo è importante intorno ad Albanova e Petalipoli.

## Prova sui dati italiani BPEI

ROM personale italiana, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`:

| Mappa | Identificativo | Dimensioni | Quattro ID di bordo |
| --- | --- | --- | --- |
| Petalipoli (Petalburg City) | `0:0` | 30×30 metatile | `468,469,476,477` |
| Albanova (Littleroot Town) | `0:9` | 20×20 metatile | `468,469,476,477` |
| Percorso 101 | `0:16` | 20×20 metatile | `468,469,476,477` |

I valori provengono direttamente dalla ROM fornita dall'utente e sono **ID di metatile**, non nuovi asset.

In `pret/pokeemerald/src/fieldmap.c`, `GetBorderBlockAt(x,y)` usa il pattern `border[((x + 1) & 1) + (((y + 1) & 1) << 1)]` sulle coordinate della mappa di backup. Il layout originale ha offset `MAP_OFFSET=7`; usando coordinate relative al layout, la fase si riduce a `(mx & 1) + 2*(my & 1)`.

Fonti:
- https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c
- https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h

## Implementazione

1. `research/native/emerald_map.c/.h`: nuova `emerald_map_render_with_border` che disegna i quattro metatile autentici nelle posizioni corrette. Il metodo esistente `emerald_map_render` continua a lasciare lo sfondo nero per retrocompatibilità.
2. **Fascia limitata a 7 metatile = 112 pixel per direzione**: scelta progettuale prudente, coerente con il margine `MAP_OFFSET`; oltre, nero intenzionale in attesa di estensione geografica. Non simulare un mondo infinito ripetendo alberi.
3. `research/native/emerald_world.c`: **due passaggi di disegno**: bordi decorativi di tutte le mappe visibili, quindi layout autentici collegati e infine layout attivo. Una connessione reale sovrascrive sempre qualunque border block.
4. `research/emerald_render.py`: comportamento `border='rom'` reso anch'esso finito, anziché ripetuto su tutto il framebuffer. La modalità `black` resta disponibile.
5. `tests/test_native_border.c` e `tests/test_emerald_render.py`: fixture sintetiche per fase 2×2, fascia `-7`/limite `-8`, priorità delle connessioni, input errati. Nessun materiale Nintendo nei test.

**Non sono state modificate le collisioni, le mappe, le connessioni originali o la ROM.**

## Verifiche eseguite

- **GitHub Actions** (ROM-free): controlli C sintetici superati, inclusa verifica che una mappa vera prevalga sul bordo decorativo.
- **Locale su ROM privata italiana**: `emerald_map_render_with_border` compilato GCC con `-Wall -Wextra -Werror`; **518/518 layout** renderizzati in 240×160 con fascia ROM di 7 metatile, **zero errori del decoder**.
- Anteprime offline a **960×640** con mappe collegate e bordo corretto. Albanova: **166.656 pixel** prima neri ora originali; Petalipoli: **102.592 pixel** prima neri ora originali.
- Le anteprime vengono tenute nella conversazione privata, **non in GitHub**. Non sono catture di mGBA in esecuzione.

Dati e anteprime private: `SmeraldoHD_Confronto_Bordi_ROM_Albanova_Petalipoli.zip` consegnato in chat.

## Validazione in-game aggiuntiva (mGBA 0.10.5)

L'eseguibile Linux aggiornato, compilato da GitHub Actions [run 41311338589](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41311338589), è stato eseguito su ROM BPEI personale:

- Replay riproducibile di **7.100 frame**, Albanova a frame **7000**, mappa `0:9`.
- Screenshot reale del **nuovo compositor SDL2 a 960×640** ottenuto con `SDL_VIDEODRIVER=dummy`.
- **0 differenze su 38.400 pixel** nel centro 240×160 rispetto allo screenshot mGBA precedente dello stesso frame.
- **0 differenze su 576.000 pixel** fuori dal centro rispetto alla ricostruzione Python con connessioni autentiche e fascia ROM.
- SHA-256 RGBA dell'intero frame 960×640: `fc324c015b421652e99d9219dfd63003f293e43636c9c2de776b1e0ab3e0a11c`.
- Nessuna modifica al dump della ROM. Immagini in-game non committate a GitHub.

La corrispondenza dei pixel periferici è una prova contro il renderer **statico della stessa ROM**, non ancora una prova che i bordi così estesi corrispondano a tutte le posizioni della camera vanilla; per quest'ultima serve confronto a bordo mappa.

## Limiti ancora da verificare

- Confronto diretto del pattern con una scena **mGBA stock** in prossimità del confine percorribile, incluse animazioni, priorità dei layer e metatile modificati; il test 960×640 in-game è riuscito, ma non sostituisce il confronto con i bordi in stock a ogni direzione.
- Conferma su display reale Linux/Windows: Linux SDL2 con driver dummy verificato, Windows compilato con successo nel [run 41311686166](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41311686166), ma non ancora eseguito su Windows fisico.
- **Acqua/lago a Petalipoli:** il bordo uniforme forestale `468,469,476,477` **non rappresenta automaticamente la prosecuzione del lago**. Quella è una regione di estensione geografica a sé, da trattare in un secondo passaggio fondato sui tile vicini, non spacciando un terreno ipotizzato per un tile previsto dalla ROM.
- Interni artificiali: il frontend attuale mantiene la cornice nera intenzionale. I 12 casi INDOOR con bordo decorativo non sono automaticamente modificati da questo fix del mondo naturale; richiedono revisione separata.
- Fading, NPC/sprite fuori dai 240×160 centrali, metatile dinamici e aree subacquee rimangono oggetto di altre milestone.

## Prossimo passo

Validare in mGBA, durante il movimento verso i limiti di Albanova e Petalipoli, il numero dei metatile di bordo effettivamente visibili e la fase del pattern; poi progettare **continuità d'acqua e di foresta** oltre la fascia autentica senza allargare zone navigabili.
