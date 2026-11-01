# Avvio del prototipo Smeraldo HD (Linux e Windows)

**Solo prova tecnica** del rendering 960×640. Non è ancora una versione completa del gioco: l'estensione grafica funziona principalmente ad Albanova e verso Percorso 101, non nelle altre 518 mappe. Audio e salvataggi persistenti non sono disponibili.

## File del gioco

Serve il dump personale **italiano BPEI da 16 MiB in formato `.gba`**, conservato sul proprio dispositivo. Non è incluso negli eseguibili. Se il dump è archiviato in uno ZIP, estrarre prima il file `.gba`. Non copiare la ROM nella repository.

## Windows 11

1. Scaricare da GitHub Actions l'artefatto **`smeraldo-hd-experimental-windows-x64-no-rom`** dell'ultima build verde.
2. Estrarre tutti i file nella stessa cartella (compresi `libmgba.dll` e `SDL2.dll`).
3. Aprire PowerShell in quella cartella e lanciare:

```powershell
.\SmeraldoHD_World.exe --rom "C:\Percorso\Privato\PokemonSmeraldo.gba"
```

Non aprire l'eseguibile con un doppio clic prima dell'aggiunta di un selettore grafico del file ROM: la versione sperimentale richiede ancora un percorso.

La build **è stata compilata su GitHub Actions**, ma l'uso con ROM su un PC Windows reale non è stato ancora validato.

## Linux / CachyOS

Scaricare l'artefatto **`bpei-local-headless-scout-linux-x64`** dell'ultima build verde. Estrarre tutti i file, incluse le librerie.

```bash
LD_LIBRARY_PATH=. ./mgba_sdl_world --rom "/percorso/privato/PokemonSmeraldo.gba"
```

Su CachyOS assicurarsi di avere SDL2 disponibile. La build richiede x86-64 e librerie di sistema compatibili.

## Controlli

| Tasto | Azione |
| --- | --- |
| Frecce | Movimento |
| Z | Pulsante A |
| X | Pulsante B |
| Invio | Start |
| Backspace | Select |
| F1 | Attiva/disattiva lo sfondo esteso |
| F11 | Schermo intero (pixel interi) |
| Esc | Esci |

In modalità 960×640 la parte centrale 240×160 proviene **sempre** da mGBA. Lo sfondo esteso viene mostrato soltanto dove il prototipo riconosce correttamente la scena, altrimenti si torna alla grafica centrale originale circondata dal nero.

Lo scaling 4K resta nearest-neighbor e intero: un framebuffer 960×640 può essere visualizzato a 3× (2880×1920) centrato su 3840×2160, senza deformazioni.

## Limitazioni e diagnosi

- Non caricare salvataggi reali per test: questa versione non garantisce persistenza SRAM.
- Non è ancora un rimpiazzo del frontend mGBA completo.
- Le scene fuori dal rettangolo centrale non contengono ancora NPC/sprite dinamici.
- Controllare i report su [GitHub](../docs/QA_AUDIT_2026_11_01.md) per i test effettivamente riusciti.
- Se la ROM non viene riconosciuta, verificare che sia la versione italiana **BPEI** e che il file sia una ROM 16 MiB non compressa.


## Bordi ROM ripristinati (Albanova e Petalipoli)

Le build `mgba_sdl_world` (Linux) e `SmeraldoHD_World.exe` (Windows) disegnano ora, dove mancano mappe autentiche collegate, i quattro metatile originali di `MapLayout.border`. La fascia decorativa è limitata a **7 metatile (112 pixel)** e non cambia le collisioni. I percorsi realmente connessi prevalgono sempre sul pattern del bordo. Il nuovo rendering è stato verificato in-game ad Albanova con mGBA su Linux headless; la verifica su Windows reale e la continuità del lago a Petalipoli sono ancora aperte.

Dettagli: [AUTHENTIC_ROM_BORDERS_2026_11_01.md](AUTHENTIC_ROM_BORDERS_2026_11_01.md).

## Nuovo motore geografico (518 mappe)

- Linux: eseguire `mgba_sdl_world`; `mgba_sdl_extended` è il vecchio prototipo Albanova.
- Windows: eseguire `SmeraldoHD_World.exe`; `SmeraldoHD_Experimental.exe` è il vecchio prototipo.
- La selezione geografica usa l'header della mappa attiva e le connessioni della ROM. La corrispondenza della telecamera, gli NPC e gli effetti fuori viewport non sono ancora verificati per tutte le mappe.
- Per gli interni artificiali resta il nero originale; i bordi indoor decorativi speciali non sono ancora riprodotti.
- Rapporto: [WORLD_RENDERER_MILESTONE](WORLD_RENDERER_MILESTONE.md).
