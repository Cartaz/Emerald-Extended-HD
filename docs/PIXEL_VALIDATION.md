# Validazione pixel del renderer offline — 2026-11-01

## Materiale e metodo

- Input privato: ROM italiana `BPEI`, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`; **file non pubblicato**.
- Renderer C: `research/native/emerald_map.c`, compilato localmente con GCC `-std=c11 -Wall -Wextra -Werror -fPIC -shared`.
- Implementazione di riferimento: decoder Python offline del prototipo precedente (`SmeraldoHD_Connessioni_Reali/src/emerald_maps.py`). Questo script non è ancora migrato in repository.
- Confronto: buffer RGBA8888 `ctypes`, uguaglianza **byte per byte**, stessa mappa, centro e risoluzione.

## Campioni superati

| Indice layout nel catalogo storico | Viewport | Offset telecamera dal centro | Byte confrontati | Esito |
| --- | --- | --- | ---: | --- |
| 0 | 480 × 320 | (0,0) px | 614.400 | Esatto |
| 4 | 480 × 320 | (+3,+7) px | 614.400 | Esatto |
| 1 | 960 × 640 | (+10,+5) px | 2.457.600 | Esatto |

Questi test verificano la coerenza fra **due decoder statici dei dati ROM**, non la conformità del gameplay, delle animazioni o del framebuffer di mGBA. Le immagini RGB/RGBA estratte dal gioco e la ROM restano fuori da GitHub.

## Altri test

- Sei test Python su fixture GBA inventate, senza materiali Nintendo.
- Test nativo C che controlla il rifiuto di ROM non valida, stride errato, dimensioni nulle e puntatori non validi.
- Validatore dei CSV: 518 mappe, 307 interni e 12 eccezioni, con ID univoci.

La CI GitHub testa solo le fixture e la compilazione. I tre confronti reali **non** si riproducono in CI finché non si forniscono localmente la ROM e il decoder Python di riferimento.

## Prossima verifica

Migrare il decoder Python e aggiungere un comando `python -m unittest ...` opzionale che usi `SMERALDO_ROM`; quindi estendere a tutti i layout e ai bordi 2×2. Non introdurre dipendenze da un download pubblico della ROM.
