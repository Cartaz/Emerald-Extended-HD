# Milestone: Pokémon Smeraldo realmente emulato con viewport 960×640

Data: **2026-11-01**. Stato: **primo prototipo SDL2/ROM-connected verificato**. Non è una build widescreen completa dell'intero gioco.

## Risultato raggiunto

- Versione italiana BPEI, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`.
- Emulatore originale mGBA **0.10.5** caricato tramite libmGBA, ROM originale in sola lettura passata attraverso stdin. Il dump non è nel repository né nei binari distribuiti.
- **Gioco realmente avviato** da una sequenza input automatica: menu principale, introduzione del Prof. Birch, camion dei traslochi ed esterno di **Albanova**.
- Identificazione automatica della telecamera tramite uguaglianza dei pixel di sfondo fra `mGBA` e ROM: frame **7000**, mappa **gruppo 0 / mappa 9**, centro `(72,168)` pixel, origine `(-48,88)`.
- Renderer **960×640**: tile autentici di Albanova e Percorso 101 (collegamento nord), senza upscale degli sprite o delle texture.
- Il riquadro centrale **240×160**, composto di 38.400 pixel, viene copiato direttamente dal framebuffer mGBA. Uguaglianza **38.400/38.400 pixel** rispetto alla cattura diretta di mGBA sul medesimo frame.
- Il renderer headless e l'interfaccia SDL2 producono **lo stesso frame 960×640 identico byte per byte** durante il test deterministico. SHA-256 del buffer RGBA di quel frame: `3ef015b3867f0872ca029bf83d6cf9c4a0fe38624bc305bd7d9e91cbbdd1d59b`.
- Il compositor SDL2 è stato eseguito con driver video fittizio (`SDL_VIDEODRIVER=dummy`) per **7.100 frame**; ha registrato la telecamera al frame 6894 e salvato il frame 7000 correttamente.
- Compilazione GitHub Actions verde: [Build headless research scout](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41298715031).

I pixel fuori dalla mappa collegata restano **neri volutamente**. Non abbiamo ancora completato l'estensione geografica né il trattamento di NPC esterni.

## Sorgenti

| File | Funzione |
| --- | --- |
| `research/mgba_local_scout.c` | Navigazione controllata/diagnostica, cattura dei frame originali 240×160 |
| `research/mgba_live_extended.c` | Compositor 960×640 live, rileva la posizione della camera dall'immagine emulata e include i metatile della ROM |
| `research/mgba_sdl_extended.c` | Finestra SDL2 960×640, input tastiera, rendering sincronizzato con ogni frame mGBA |
| `research/intro_input.py` | Sequenza deterministica di pulsanti per arrivare ad Albanova da una nuova partita |
| `research/native/emerald_map.c/.h` | Decoder grafico statico originale del dump BPEI |
| `.github/workflows/build-local-scout.yml` | Build Linux riproducibile senza ROM |
| `tests/test_intro_input.py` | Test unitari della sequenza di input senza contenuti commerciali |

## Uso locale Linux (quando il computer sarà disponibile)

Scaricare l'artefatto `bpei-local-headless-scout-linux-x64` dalla [build CI](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41298715031), estrarlo in una cartella. Servono Linux x86-64, librerie SDL2 e le altre dipendenze elencate nel pacchetto.

Il dump deve essere il proprio file personale, non incluso. Esempio in shell:

```bash
python3 research/intro_input.py --output input-albanova.txt
unzip -p '/percorso/privato/Pokemon - Versione Smeraldo (Italy).zip' '*.gba' \
  | LD_LIBRARY_PATH=. ./mgba_sdl_extended --script input-albanova.txt
```

La finestra resta aperta finché non premi `Esc`. `F1` disabilita/abilita i contorni 960×640 (il centro originale resta intatto). Pulsanti: frecce direzionali, `Z` A, `X` B, `Invio` Start, `Backspace` Select. Il programma non scrive salvataggi.

Il test privato automatizzato di screenshot (file RGBA solo in locale) usa:

```bash
unzip -p '/percorso/privato/Pokemon - Versione Smeraldo (Italy).zip' '*.gba' \
  | SDL_VIDEODRIVER=dummy LD_LIBRARY_PATH=. ./mgba_sdl_extended \
       --frames 7100 --script input-albanova.txt \
       --snapshot /tmp/smeraldo-live --snapshot-frame 7000
```

Questo genera il file raw `/tmp/smeraldo-live_007000.rgba` da 960×640×4 byte, contenente la grafica del gioco; **non committarlo su GitHub**.

## Limiti del prototipo (fondamentali)

1. **Solo Albanova/Percorso 101**, con layout e raccordo fissi. Non rileva ancora autonomamente la *mappa corrente* in RAM. Fuori zona, fallback a finestra originale 240×160 con sfondo nero.
2. Il compositor rileva la camera per somiglianza di pixel, non da un indirizzo RAM affidabile. Fades, script e interni possono nascondere o impedire l'aggancio.
3. Sprite, NPC, ombre, effetti, animazioni e variazioni di palette/metatile **fuori dal riquadro 240×160 non sono ancora renderizzati**. Al centro sono invece quelli reali di mGBA.
4. L'estensione dei tile neri ai bordi geografici è ancora da fare e non va sostituita con riempimenti automatici arbitrari.
5. Il prototipo SDL2 è stato provato in modalità **video dummy**, non in una finestra fisica su hardware reale; audio non implementato, supporto Windows ancora non validato.
6. Non gestisce ancora collisioni/warp nelle mappe non supportate né la visualizzazione completa di interni e fondali.
7. Non è una release di gioco finale. Il core GBA, i comandi e la ROM restano originali.

## Prossima milestone

Integrare rilevamento affidabile di gruppo/mappa e camera dalla RAM italiana, un atlante locale di tutte le connessioni, renderer degli sprite extra-viewport, cache di stato modificato e validazione continua in runtime anche su Windows.

La prova attuale è però concreta: **un frame realmente giocato e mostrato a 960×640 mediante il core mGBA**, con centro totalmente fedele all'originale.
