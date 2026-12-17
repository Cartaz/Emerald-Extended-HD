# Smeraldo HD — audit difetti runtime segnalati il 7 novembre 2026

## Fonte originale e invarianti

- ROM dell'utente: BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Non alterare bytes, mappe di collisione, eventi, salvataggi o timeline.
- Core locale: mGBA 0.10.5 originale, il riquadro 240×160 deve rimanere disponibile tramite F1 in qualunque momento.
- La decompilazione `pret/pokeemerald/src/fieldmap.c` mostra backup della mappa attiva e fasce di collegamenti solo diretti; la funzione italiana `emerald_world_draw_active()` lo riproduce come riferimento conservativo. `src/field_camera.c` regola i BG e coordina object events rispetto al pan. Non dimostra affatto un framebuffer vanilla 960×640.
- Screenshot privati prodotti con `research/intro_input.py` e core originale: `_migration/hd_render_audit/world_7000.png` (senza box), `world_7300.png` (dialogo madre); `_migration/hd_render_audit/world_7300.log` conferma frame 7300, mappa 0:9, registrazione attiva.
- Le immagini non vengono pubblicate.

## I quattro problemi da non confondere

1. **Percorso 101**: composizione precedente ferma alla fascia vanilla 7/8 metatile. Correzione HD sperimentale con il layout *integrale della connessione diretta* `emerald_world_draw_hd()`, usando solo metatile ROM autentici, oltre fascia stock. Zone non attribuibili a layout o bordo ROM sono **UNKNOWN_BLACK**, non inventate.
2. **Dialogo nella zona centrale**: la copia 240×160 include l'interfaccia GBA, dunque la cornice rimane y=115..156 dell'originale dentro il centro della viewport HD. Test testuale: scena `world_7300.png`, pixel al bordo verde a hardware (120,115) `(0,255,156)`, area interna bianca. La correzione UI deve mantenere grafica/font ROM originali, distinguere il box dal terreno e spostarlo verso il bordo inferiore della viewport HD. La parità del crop non è più affermabile *durante* la ricomposizione volontaria della UI: verificare invece le regioni non-UI e i pixel del box spostato. Riprodurre esattamente la finestra GBA resta possibile tramite F1.
3. **NPC extra-visibili**: il decoder attuale disegna solo MapLayout ed è privo di composizione degli sprite fuori framebuffer. Una copia della RAM OAM/video di mGBA può riprodurre soltanto le entità che *esistono realmente nei buffer*; ciò che non è caricato/cullato dal motore originale non va creato dal nulla. La copertura totale di NPC fuori vista richiede bridge game-state/object events e renderer corrispondente, non solo static ROM tiles.
4. **Interni**: il vecchio filtro `drawable_type` escludeva INDOOR; `docs/INTERNALS_POLICY.md` prescrive di mostrare la stanza ROM reale ma non inventare pavimenti o pareti oltre i confini. Il bordo originale 2×2, dove presente, resta ammissibile. Il renderer deve identificare camera anche nelle stanze piccole; non assumere che il nero di default costituisca la stanza intera.

## Piano prove

- Build nativa MinGW64 con `Compila_Smeraldo_HD_Locale.bat`, tutte le unit test ROM-free e controllo hash ROM.
- Replay deterministici stock/HD stesso frame per `0:9` Albanova all'aperto (con e senza UI) e `1:0` interno.
- Verificare nessun pixel 240×160 cambia fuori dalle modifiche UI deliberate; non usare un confronto sintetico come prova del gameplay originale.
- Screenshot test della regione UI in basso: confrontare pixel della fonte originale conservati nel box ricomposto.
- NPC: riportare la copertura effettiva di OAM ed eventuali casi non coperti; lasciare sconosciuto ciò che il core non disegna.
- Nessuna dichiarazione di perfezione di tutti i 518 ambienti senza visitare e confrontare mappe dinamiche/warp.

## Stato

Documento scritto prima dei nuovi test e delle correzioni. Le informazioni da run successivi devono essere aggiunte con evidenza e stato distinto.
