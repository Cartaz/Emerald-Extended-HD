# Controllo locale di Hoenn: 518 mappe — 6 novembre 2026

## Ambito ed esito

**La ricognizione statica di tutte le 518 mappe è terminata senza difformità.**
La ricognizione **fisica in mGBA originale**, invece, **non è conclusa**: **0/518 perimetri** soddisfano tutti i criteri di `COMPLETE_VERIFIED`. Nessuna delle 20 zone è dichiarata completa.

La ROM utilizzata è il dump privato italiano **BPEI**, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, lasciato invariato. Lo sviluppo è esclusivamente locale.

| Livello di prova | Risultato | Limite |
| --- | ---: | --- |
| Inventario BPEI | **518/518** | Legge mappe dal dump; non cammina nel gioco |
| Backup grid originale / modello HD | **727.335 metatile**, **0 divergenze** | Confronto geometrico ROM-statico |
| Connessioni dirette originali | **134/134**, 0 regioni invalide | I warp/script dinamici non sono certificati |
| Decoder Python / C nativo | **518/518 identici**, 0 differenze | Framebuffer sintetico da ROM, NON frame mGBA |
| Archivi tracciati | **35 registri, 29 ID distinti, 5.805 passi** | Sono fonti storiche; la certificazione resta pendente |
| Coppie PNG archiviate | **1.647**, SHA-256 e ritaglio centrale validi | Non certificano i pixel HD fuori schermo |
| Coordinate archiviate uniche, deduplicate per mappa | **2.308** | La stessa coordinata in più sessioni conta una volta |
| Confronto live mGBA stock indipendente | **2 mappe con campioni centrali** (`0:9`, `1:0`) | Non è un circuito di perimetro |
| Mappe senza registri di movimento | **489** | Necessario sopralluogo reale |
| Mappe con perimetro interamente certificato | **0/518** | Non dichiarare `COMPLETE` |

## Preparazione delle 20 zone, senza teletrasporti

È stata eseguita `research/local_hoenn_zone_static_plans.py` sul dump originale e su tutte le assegnazioni di `docs/fieldwork-zones/manifest.json`.

- **20 zone e 518 mappe**, ownership univoca verificata.
- **57.300** celle candidate di frontiera derivate dalle collisioni **statiche** della ROM.
- **1.312** candidature di uscita su connessioni dirette *interne alla stessa zona*.
- **2.746** candidature di approccio ai warp *interni alla stessa zona*.
- Gli obiettivi sono **ipotesi statiche**, non coordinate percorse o warp riusciti. Alcune dipendono da MN, eventi, salvataggi, accesso a zone nascoste o modifiche dinamiche; la libertà statica di una cella non prova la raggiungibilità nel gioco.

Ogni zona ha `zone-plans/Zxx/rom_static_navigation.csv`, `rom_static_connections.csv`, `rom_static_warps.csv`. L'insieme di tutte le frontiere è `zone-plans/hoenn_518_static_frontier_targets.csv`. Tutti questi file sono metadati privati di ricerca, **non prove di visita**.

## Archivio e controllo dello stato

`research/local_hoenn_518_control.py` verifica la corrispondenza fra inventario, classificazione, 20 zone e risultati statici; rilegge l'archivio ed esegue `research/fieldwork_coverage_audit.py` con Pillow sui frame conservati. Il dashboard HTML mostra 518 righe e filtri per zona, tipo, nome e stato.

Un `IN_PROGRESS` richiede solo la presenza di un archivio di movimenti: **non** significa perimetro completo. `STATIC_ONLY` significa che non è disponibile un registro storico per quella mappa. Un campione di parità stock sul riquadro 240x160 **non** certifica il rendering perimetrale o la periferia HD.

File generati:
- `local-output/hoenn_518_2026_11_06/hoenn_518_dashboard.html` — visualizzatore consultabile offline.
- `local-output/hoenn_518_2026_11_06/hoenn_518_control.csv` — tabella delle 518 mappe.
- `local-output/hoenn_518_2026_11_06/hoenn_518_control.json` — riepilogo e 20 zone.
- `local-output/hoenn_518_2026_11_06/fieldmap_reference_summary.json` — backup grid/metatile originale-first.
- `local-output/hoenn_518_2026_11_06/native_parity_518.json` — render C/Python.
- `local-output/hoenn_518_2026_11_06/zone-plans/` — obiettivi e accessi statici.

## Nuovo sopralluogo reale su Windows: Z01

- Avviata la ROM originale dal reset con solo normale input joypad: Z01 ha confermato Albanova `0:9`, posizione `(4,10)`, frame **8115**; tentativo di navigazione successivo con **12 pressioni e nessuno spostamento**. La presenza di ostacoli/eventi di storia è un problema di accesso, non prova di un perimetro chiuso.
- Con un replay autentico di dialoghi/ingresso via mGBA, Z01 ha confermato la casa del protagonista PT `1:0`, posizione `(8,7)`, frame **12115**. Il controller ha osservato uno spostamento cardinalmente valido **`(8,7)` → `(8,8)` al frame 12177**, 12 tentativi, tre direzioni bloccate, nessuna transizione/warp verificata. Il giro **non** è stato completato.
- Gli eventi `INPUT_DOWN` e `INPUT_UP` del controller sono stati ricostruiti con `research/local_zone_stock_replay.py` assieme al replay iniziale, per confrontare **due mGBA indipendenti** sullo stesso frame di movimento. Risultato frame 12177: **38.400/38.400 pixel RGB centrali esatti**, 0 mismatch; **576.000/576.000 pixel periferici neri**, comportamento previsto negli interni. Questo campione non è una verifica delle pareti o della periferia delle mappe esterne.
- Prove diagnostiche locali (non committate) in `_migration/Z01-local-joypad-60000.csv`, `_migration/Z01-house-joypad-60000.csv`, `_migration/windows-hd-stock-parity-frame-012177.json`; il replay usato per la prova e la cattura del singolo frame stock sono in `_migration/`. Il test genera esclusivamente osservazioni, non altera ROM/salvataggi.
- Il salvataggio Flash128 della sessione originale locale non ha firme valide di settori di salvataggio. Una ricerca limitata dei normali percorsi utente `Downloads`, `Documents`, `Desktop` e `Salvataggi_privati` non ha individuato l'originale salvataggio avanzato.

**Aggiornamento delle certificazioni:** restano **0/518 complete**, **29 mappe con archivi storici**, **489 senza**, mentre i campioni stock indipendenti includono ora **tre frame in due mappe** (7000, 10700, 12177; più il frame iniziale 420 senza mappa di campo). I movimenti di queste prove locali sono tenuti separati dai contatori degli archivi storici.

## Blocco reale per la ricognizione completa

Il solo salvataggio Flash128 della sessione mGBA originale locale (128 KiB) è stato ispezionato **in sola lettura** con `research/save_preflight.py` ed è risultato privo di settori con firma/checksum validi (salvataggio vuoto, non una partita avanzata autentica). L'archivio `fieldwork-inbox/secure-session/transported_save.enc.b64` è cifrato con una chiave che **non è presente localmente**; non è corretto trattarlo come un `.sav`.

Senza salvataggi autentici che diano accesso alle altre regioni, e senza un replay genuino che le raggiunga normalmente, non si possono produrre screenshot veri di tutti i confini. **Non** si aggira il blocco scrivendo coordinate EWRAM, spostando il personaggio, alterando ROM/warp o riciclando screenshot. Mappe link/prototipo/non accessibili nella normale storia vanno rendicontate separatamente.

Per sbloccare gli altri sopralluoghi, mettere un salvataggio `.sav` Flash128 valido o una copia autorizzata di uno stato mGBA sotto `Salvataggi_privati/originali/`; validarlo prima di caricarlo, poi usare soltanto input e warp normali. Non trasmettere in chat né versionare chiavi, dump o salvataggi.

## Ripetizione

Da Windows: **`Controlla_Hoenn_518.bat`**. Esegue gli audit statici 518/518, la verifica delle fotografie esistenti, l'aggiornamento delle 20 zone e i test senza ROM; si apre il dashboard localmente con **`Apri_Controllo_Hoenn_518.bat`**. Nessuna operazione modifica il dump, i salvataggi, GitHub o il gameplay.

Fonti: `research/fieldmap_518_reference_audit.py`, `research/compare_native.py`, `research/fieldwork_coverage_audit.py`, `research/fieldwork_zone_plan.py`, `research/fieldwork_zone_warp_plan.py`, `research/local_sdl_parity.py`, `docs/fieldwork-zones/PROTOCOLLO.md`; riferimento comportamentale originale `pret/pokeemerald/src/fieldmap.c`. La lettura della ROM BPEI è originale-first, la lettura dei pixel in-game avviene tramite il core mGBA locale.
