# Pokémon Emerald Extended HD — Research

Progetto di ricerca per estendere il campo visivo di **Pokémon Smeraldo (Game Boy Advance), versione italiana `BPEI`**, mantenendo **mGBA** come emulatore e conservando le dimensioni native degli sprite, le palette, i tile e le meccaniche.

> **Stato:** ricerca, decoder grafici offline e prove su ROM italiana; **non esiste ancora una build mGBA completamente giocabile con la vista estesa**. Non confondere render statici con screenshot emulati.

## Obiettivo visivo

- Framebuffer GBA: **240 × 160 px**.
- Prima espansione: **480 × 320 px** (2× per asse, 4× di superficie).
- Espansione attualmente analizzata per lo sweep: **960 × 640 px** (4× per asse, 16× di superficie).
- Su display 3840 × 2160, 960 × 640 con nearest-neighbor **3×** = 2880 × 1920, centrato e senza deformazioni.
- Sprite e tile restano di dimensione nativa; niente upscale «HD» delle texture.
- Battaglie, menu e scene non-overworld possono continuare a usare il viewport GBA originale finché non esiste una soluzione verificata.

## Principi non negoziabili

1. **La ROM originale è di sola lettura**: la modifica è nel frontend/renderer di mGBA e negli asset derivati localmente, non nei salvataggi.
2. **Solo dati reali del gioco** per gli elementi canonici: niente immagini generate o paesaggi inventati presentati come screenshot autentici.
3. Tracciare la provenienza: `ROM_ORIGINALE`, `CONNESSIONE_ROM`, `COPIA_DECORATIVA`, `NERO_INTENZIONALE`, `NON_CLASSIFICATO`.
4. Esterni: usare connessioni tra mappe; riempire solo i vuoti che la telecamera ampliata potrebbe effettivamente mostrare. Nessuna nuova area accessibile o collisione.
5. **Interni artificiali**: non inventare stanze, pareti o corridoi. Se il bordo originale è nero, **resta nero**; se è decorativo, conservare il pattern originale.
6. Grotte, aree subacquee, basi segrete e mappe dinamiche richiedono politiche distinte.
7. Supportare un interruttore per tornare alla visuale 240 × 160 senza cambiare il gameplay.
8. Non committare la ROM commerciale, dump di BIOS, salvataggi personali, o asset grafici estratti dalla ROM.

## Inventario verificato sulla ROM italiana

- Identificativo: `BPEI`; **SHA-1: `1692db322400c3141c5de2db38469913ceb1f4d4`** (metadato di identificazione, non ROM).
- **34 gruppi**, **518 riferimenti di mappa**; **49 mappe esterne** nel principale componente connesso già analizzato.
- Classificazione da `MapHeader.mapType`: 307 `INDOOR`, 105 `UNDERGROUND`, 14 `UNDERWATER`, 24 `SECRET_BASE`, 68 tra città/paesi/percorsi/rotte marine.
- **295/307 `INDOOR` hanno il bordo grafico completamente nero; 12/307 hanno bordi non neri**.
- Decisione preliminare: **302 mappe INDOOR da conservare senza estensione geometrica**, **5 casi dall'aspetto naturale da rivedere manualmente**. Questi numeri riflettono la policy del progetto, non test di gameplay.
- Il precedente sweep esterno ha prodotto 16 zone geografiche e un perimetro ampliato. La maschera è **conservativa** (dilatazione rettangolare), non basata ancora sulla completa raggiungibilità del giocatore.
- La posa globale di alcune connessioni contiene discrepanze cicliche da correggere prima dell'uso runtime.

## Navigazione della documentazione

- [Stato verificato e limiti](docs/STATUS.md)
- [Decisioni sugli interni artificiali e casi eccezionali](docs/INTERNALS_POLICY.md)
- [Roadmap tecnica e condizioni di accettazione](docs/ROADMAP.md)
- [Audit dei raccordi (4 coppie, 32px)](docs/CONNECTION_AUDIT.md)
- [Sorgenti e comandi di test](research/README.md)
- [Validazione pixel della ROM italiana](docs/PIXEL_VALIDATION.md)
- [518 mappe verificate e renderer a mappe collegate](docs/ALL_MAPS_RENDER_VALIDATION.md)
- [Interfaccia mGBA runtime: API verificate e piano di integrazione](docs/MGBA_RUNTIME_BRIDGE.md)
- [Primo avvio reale BPEI nel core mGBA: 420 frame verificati](docs/MGBA_HEADLESS_BOOT_VERIFIED.md)
- [Primo prototipo in-game 960×640 con finestra SDL2 e screenshot verificato](docs/INGAME_960_FIRST_MILESTONE.md)
- [Confronto con fieldmap originale su tutte le 518 mappe (727.335 metatile, 0 differenze)](docs/FULL_FIELD_MAP_COMPARISON_518.md)
- [Correzione original-first: mappa attiva e connessioni dirette, non atlante globale](docs/ACTIVE_MAP_BORDER_CORRECTION.md)
- [Ripristino dei border blocks originali (studio storico, superato dalla correzione)](docs/AUTHENTIC_ROM_BORDERS_2026_11_01.md)
- [Sweep Hoenn 4×: 518 mappe e 16 zone dopo il bordo ROM](docs/HOENN_COMPLETE_4X_POST_BORDER_SWEEP.md)
- [Audit runtime: transizione esterno/interno, allineamento e regressioni](docs/QA_AUDIT_2026_11_01.md)
- [Renderer generalizzato: 518 mappe e audit dei raccordi](docs/WORLD_RENDERER_MILESTONE.md)
- [Sviluppare da telefono con GitHub Actions (Linux e Windows)](docs/REMOTE_DEVELOPMENT.md)
- [Verifica privata AES-256-GCM della ROM BPEI](docs/PRIVATE_ROM_TEST_SETUP.md)
- [Riferimenti tecnici](docs/SOURCES.md)
- [Inventario numerico machine-readable](docs/AUDIT_SUMMARY.json)

## Struttura di lavoro

`docs/` per decisioni e prove, `research/` per strumenti riproducibili, `tests/` per test automatizzati. I file generati da ROM e gli screenshot fedeli al gioco rimangono **locali** e non vanno considerati inclusi finché non sono caricati e verificati esplicitamente.

Ultima ricognizione iniziale: **2026-11-01**.

## Avvio ROM cifrata e sopralluoghi paralleli (20 agenti)

- [Istruzioni canoniche per avviare il payload AES-GCM BPEI da una nuova chat](docs/ROM_BOOTSTRAP_BPEI.md)
- [20 microzone, 518 ID assegnati una sola volta, prompt per ogni agente](docs/fieldwork-zones/INDEX.md)
- [Protocollo comune, criteri di completamento e sicurezza dei branch](docs/fieldwork-zones/PROTOCOLLO.md)
- [Coordinatore 20 job da una sola chat e limiti dei salvataggi](docs/HOENN_20_JOB_COORDINATOR.md)

L'attuale CI di sopralluogo è specializzata su Albanova/Percorso 101; i 20 prompt sono pronti per l'assegnazione, **non** attestano 20 sopralluoghi già avviati. La parametrizzazione sicura del runner per zona resta una precondizione tecnica.
