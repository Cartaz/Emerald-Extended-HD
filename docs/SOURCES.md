# Fonti tecniche e provenienza

## Fonti primarie pubbliche

- **mGBA** — repository del progetto: https://github.com/mgba-emu/mgba ; per renderer/video, ABI e frontend SDL/Qt.
- **pret/pokeemerald** — decompilazione di Smeraldo: https://github.com/pret/pokeemerald
- **Nomi e gruppi delle mappe**: https://github.com/pret/pokeemerald/blob/master/data/maps/map_groups.json
- **Tipi di mappe (`INDOOR`, `UNDERGROUND`, `UNDERWATER`)**: https://github.com/pret/pokeemerald/blob/master/include/constants/map_types.h
- **Definizioni delle strutture MapLayout / MapHeader / MapConnections / MapEvents**: https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h
- **Gestione bordo della mappa e connessioni**: https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c
- **GBMapping — reader e analisi delle mappe**: https://github.com/LouisMareau/GBMapping ; fonti secondarie implementative, sempre da validare contro la ROM.

## Provenienza locale

- Dump commerciale privato della cartuccia dell'utente (versione italiana `BPEI`) **non incluso**.
- SHA-1 pubblico per identificazione: `1692db322400c3141c5de2db38469913ceb1f4d4`.
- Analisi derivate dal dump in locale: `data/Inventario_518_mappe_ROM_italiana.csv` e `data/Classificazione_518_mappe.csv`.
- I risultati relativi al nero dei bordi sono stati ottenuti rendendo i quattro metatile di `MapLayout.border`, non soltanto interpretando i loro numeri.

## Affidabilità

- Le definizioni del gioco in `pret/pokeemerald` sono una fonte strutturale; il repository è prevalentemente basato sulla versione americana. **Non assumere che gli offset assoluti siano identici nella ROM italiana.**
- La classificazione per nome o gruppo non sostituisce `MapHeader.mapType` per ciascun header.
- Una figura/render statico non dimostra la riproduzione mGBA né la compatibilità con l'intera avventura.
- Le estensioni artificiali sono ipotesi progettuali, non informazioni canoniche.
