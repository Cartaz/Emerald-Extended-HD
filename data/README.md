# Audit leggibili da script

- `Inventario_518_mappe_ROM_italiana.csv` — inventario precedente: 518 mappe, dimensioni, eventi, warp e connessioni; le categorie sono **per gruppo**.
- `Classificazione_518_mappe.csv` — audit successivo: `MapHeader.mapType`, rendering di `MapLayout.border`, politica e raccomandazione per ogni mappa. Preferire questa fonte per distinguere gli interni, perché è una **classificazione per header**.
- `Interni_307_decisioni.csv` — sottoinsieme delle 307 mappe `INDOOR`.
- `Eccezioni_12_interni.csv` — 12 mappe `INDOOR` con bordo non nero, cinque delle quali da rivedere come ambienti naturali.
- `../docs/AUDIT_SUMMARY.json` — riepilogo numerico.

Tutti i dati provengono dalla ROM italiana dell'utente, il cui dump **non deve essere caricato**. La presenza nei CSV di un'azione raccomandata non significa che tale modifica sia stata realizzata o validata.
