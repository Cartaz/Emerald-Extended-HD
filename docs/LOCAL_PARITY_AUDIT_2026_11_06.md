# Local mGBA original-first parity — Windows 11, 6 novembre 2026

## Ambiente

- Workspace: `C:\Giochi\Sviluppo\Emerald HD`, branch Git locale `local-dev`, senza remoti.
- ROM originale privata **BPEI**, 16 MiB, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Nessuna modifica al dump.
- Core **mGBA upstream 0.10.5**, compilato sul PC con MSYS2/MinGW64.
- Runner stock: `local-build/bin/mgba_local_scout.exe`. Viewer HD: `local-build/bin/SmeraldoHD_World.exe`.
- La ROM viene trasferita allo scout come bytes via stdin binario; il viewer legge il medesimo dump originale in sola lettura.
- Differenze di configurazione potrebbero invalidare ulteriori riproduzioni: non generalizzare questi risultati a stati e salvataggi diversi.

## Procedura riproducibile

Doppio clic su **`Verifica_Parita_HD_Locale.bat`**. Lo script genera replay joypad normali e richiama `research/local_sdl_parity.py`, che avvia **due emulatori indipendenti**, con lo stesso numero di frame e la medesima sequenza di tasti, senza manipolare RAM, ROM o teletrasporto. Su Windows usa SDL video dummy per test non interattivo.

Il runner salva un singolo frame stock `240×160` in ordine RGBA (estensione legacy `.bgra`); il viewer salva `960×640` RGBA. Python confronta, per ogni pixel del ritaglio centrale `x=360..599, y=240..399`, i tre canali RGB contro l'altro processo. L'alpha non è criterio di fedeltà. I framebuffer temporanei sono cancellati automaticamente; nei report privati in `_migration/` restano solo hash, identificativi, conteggi ed esiti.

## Osservazioni autentiche

| Frame | Replay | Mappa runtime del viewer | Visuale HD estesa | Parità stock RGB centro | Pixel periferici non neri |
| --- | --- | --- | --- | --- | --- |
| 420 | reset, nessun input | non ancora rilevata | no | 38.400/38.400, differenze **0** | 0/576.000 (controllo script) |
| 7000 | `research/intro_input.py` (276 eventi joypad) | Albanova `0:9` dal frame 6870 | sì, camera registrata | 38.400/38.400, differenze **0** | **non validati** rispetto al gioco originale |
| 10700 | `research/intro_to_house.py` (348 eventi joypad) | Casa del protagonista PT `1:0` dal frame 9510 | no, nero intenzionale | 38.400/38.400, differenze **0** | **0/576.000**, nero corretto |
| 12177 | Replay joypad autentico ricostruito da `Z01-house-joypad-60000.csv` (430 eventi fino al frame) | Casa PT `1:0`, spostamento letto nell'EWRAM da `(8,7)` a `(8,8)` | no, nero intenzionale | **38.400/38.400**, differenze **0** | **0/576.000**, nero corretto |

Hash SHA-256 RGB centrale:
- frame 420: `749f617366ef0f34be26a9f2d8929fad9bad22031e42324d2178ad960e50ed66`;
- frame 7000: `5f456248cd5d42632d345272af09863c2f6bfbd36a91b8cb40bbcd62fb90104f`;
- frame 10700: `9d47fba61f148bf4cc47dcbd28514e1425f0c125a243f5b3681fb00ed7c3f3ed`;
- frame 12177 (effettivo input del controller Z01): `a7b2ec9ef2c61882db0e9f44c9f2807bc086dcb74e03ea5fe5124f5ce05c767a`.

**Nota sulla vecchia QA:** `docs/QA_FIELD_ALBANOVA_INITIAL_2026_11_02.md` registrava un precedente mismatch fra due run non correttamente sincronizzati. I nuovi test usano una procedura deterministica di reset e stessi input/frame su due processi distinti; ciò non riscrive le prove storiche.

## Distinzione fra successo e limiti

- Il core originale e il codice HD producono lo **stesso centro 240×160** negli stati sopra testati.
- Il perimetro della casa mantiene **nero** fuori viewport, come previsto dalla policy sugli interni.
- Nel frame 7000 il viewer registra visuale estesa, ma la **periferia geografica non è ancora provata identica a quella che mostrerebbe l'originale** in condizioni di telecamera equivalenti.
- L'avvio interattivo di stock mGBA su Windows è avvenuto e lo screenshot **generato dall'emulatore stesso** era un PNG 240×160 con colori distinti; la cattura desktop remota del contenuto della finestra Qt/SDL risultava bianca/nera, perciò **non attestiamo la visualizzazione interattiva via screen capture** senza ulteriori verifiche.
- I salvataggi avanzati restano cifrati in `fieldwork-inbox/secure-session/` e non sono stati usati per questi test. Nessuna nuova mappa è stata dichiarata `COMPLETE_VERIFIED`.

## Prossimi gate

Ripristinare in locale una **copia privata** del save avanzato `Flash128` autenticato, evitando di esporre la chiave GitHub; poi riprodurre i viaggi delle zone con ID di mappa, frame, stato e input verificati, salvando screenshot soltanto ai perimetri realmente raggiunti. Eseguire campionamento stock indipendente per ogni nuova mappa e lasciare i pixel periferici non verificati neri.
