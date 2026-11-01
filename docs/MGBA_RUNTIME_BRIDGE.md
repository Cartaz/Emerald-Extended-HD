# Integrazione runtime con mGBA — contratto iniziale

**Stato: progettazione verificata sulle API pubbliche di mGBA 0.10.5; non è ancora una modifica funzionante dell'emulatore.**

## Obiettivo immediato

Leggere dal core emulato in modo **sola lettura** lo stato indispensabile per scegliere quali metatile disegnare attorno al framebuffer GBA:

```c
struct EmeraldViewState {
    unsigned map_group, map_number;
    int32_t center_x_px, center_y_px;  // coordinate della telecamera rispetto alla mappa corrente
    uint64_t frame_id;                 // frame sincronizzato del core
    bool valid;                        // soltanto quando il mapping BPEI è verificato
};
```

Questo schema descrive il *contratto previsto* e **non è ancora integrato nel codice mGBA**.

## Punti di estensione realmente presenti in mGBA 0.10.5

In `include/mgba/core/core.h` sono disponibili:
- `mCore::getGameCode` per verificare `BPEI`.
- `mCore::busRead8`, `busRead16`, `busRead32` e `getMemoryBlock`, per leggere memoria del GBA senza modificarla.
- `mCore::setVideoBuffer`, `getPixels` e `putPixels`, per interfacciare il rendering emulato.

Nel frontend software SDL2 (`src/platform/sdl/sw-sdl2.c`) sono visibili:
- creazione della texture GBA normale 240×160 e `SDL_LockTexture`;
- passaggio del framebuffer al core tramite `setVideoBuffer`;
- ciclo di render sincronizzato su `mCoreSyncWaitFrameStart`, con unlock della texture prima della copia nella finestra.

Queste API sono il punto corretto per integrare un renderer aggiuntivo **senza cambiare la risoluzione hardware emulata**.

## Blocchi mancanti

1. **Indirizzi RAM BPEI non ancora verificati.** Non usare indirizzi della versione americana. Bisogna identificare in RAM corrente mappa attiva, coordinate reali, tilemap/palette e stato script dinamico. L'offset statico della ROM non implica l'offset EWRAM.
2. **Scena in tempo reale.** Il renderer offline produce metatile/tileset ROM; NPC, effetti, oggetti, palette animate e metatile modificati in RAM non sono ricostruiti.
3. **Concorrenza.** I dati della mappa e la copia dei 240×160 pixel centrali devono riferirsi allo **stesso frame**, senza leggere memoria mentre il core la aggiorna.
4. **Raccordi ciclici.** L'ancoraggio locale ora esiste in `research/connected_render.py`, ma va alimentato dallo stato runtime del core.
5. **Bordi artificiali.** Le mappe interne devono mantenere `MapLayout.border`, inclusa la correttezza della fase 2×2; richiede screenshot di confronto con mGBA stock.

## Esperimento di integrazione previsto (non eseguito)

1. Compilare un fork pulito di mGBA SDL2 0.10.5 con una modalità `SMERALDO_DEBUG_STATE`.
2. Eseguire la ROM BPEI privata e tracciare con gli hook di sincronizzazione: codice gioco, frame e hash del framebuffer.
3. Individuare gruppo/mappa e camera attraverso osservazioni controllate in almeno cinque scene differenti, tra cui una transizione città→percorso e una stanza `INDOOR`.
4. Registrare solo metadati non sensibili (nessuna ROM o salvataggio) e controllare che i valori coincidano con il mondo visibile.
5. Soltanto dopo implementare il bridge C che alimenta il compositor 960×640.
6. Confrontare la regione centrale pixel per pixel con mGBA stock e mantenere invariato il gameplay.

**Non dedurre gli indirizzi dall'header di una ROM americana né dichiarare riproduzione HD prima di avere un test frame-by-frame.**

## Fonti primarie consultate

- https://github.com/mgba-emu/mgba/blob/0.10.5/include/mgba/core/core.h
- https://github.com/mgba-emu/mgba/blob/0.10.5/src/platform/sdl/sw-sdl2.c
- https://github.com/mgba-emu/mgba/blob/0.10.5/src/platform/sdl/main.c
- https://github.com/mgba-emu/mgba/blob/0.10.5/src/gba/core.c
- https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c

La revisione tecnica evita di vincolarsi a dettagli di implementazioni di mGBA non ancora compilate con il renderer.
