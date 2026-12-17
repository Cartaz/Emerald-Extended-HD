# Emerald Extended HD

Fork di ricerca di **mGBA 0.10.5** che mostra la ROM italiana originale di **Pokémon Versione Smeraldo (`BPEI`)** in una visuale ampliata **480×320**, senza modificare il gioco emulato. Il core resta quello stock: grafica, logica, temporizzazione, audio e salvataggi sono quelli dell'originale; solo la presentazione aggiunge, attorno ai 240×160 pixel GBA, terreno e personaggi letti dalla ROM e dalla RAM del gioco. Ciò che non è dimostrabile resta nero.

> **Stato:** renderer 480×320 giocabile su Windows (hub `EmeraldHD.exe`), presentazione nearest-neighbor proporzionale (6,75× su 4K). Il centro GBA è confrontato pixel per pixel con mGBA stock sui replay di verifica; la periferia **non** è certificata su tutta Hoenn. Stato operativo e comandi: [README_LOCALE.md](README_LOCALE.md); regole di sviluppo: [AGENTS.md](AGENTS.md); ultimo audit: [docs/AUDIT_2026_12_17.md](docs/AUDIT_2026_12_17.md).

## Cosa non contiene questo repository

Il repository è pubblico e contiene solo codice, test sintetici e documentazione. **Non** contiene e non accetta ROM, BIOS, salvataggi, stati, chiavi, screenshot o asset estratti dal gioco. Per usarlo serve un dump personale e legittimo della cartuccia italiana (SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`), che resta sul proprio computer. Le prove visive dei sopralluoghi restano locali (`osservazioni sul campo/`, ignorata da Git).

Pokémon è un marchio di Nintendo, Creatures Inc. e GAME FREAK inc.; questo progetto non è affiliato né approvato da loro. Codice sotto licenza [MPL-2.0](LICENSE), come mGBA.

## Obiettivo visivo

- Framebuffer GBA: **240 × 160 px**, invariato nel core.
- Viewport logica: **480 × 320 px** (2× per asse); geometria in `research/native/hd_viewport.h`.
- Su display 3840 × 2160: scala nearest-neighbor **6,75×** = 3240 × 2160, centrata, bande laterali nere da 300 px.
- Sprite e tile restano di dimensione nativa; niente upscale «HD» delle texture.
- Intro, menu e lotte usano i pixel originali replicati; F1 mostra il riferimento GBA centrato.
- La visuale 960 × 640 descritta in alcuni report storici è stata abbandonata il 17 novembre 2026.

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
- [Sviluppare da telefono con GitHub Actions (storico: workflow rimossi)](docs/REMOTE_DEVELOPMENT.md)
- [Verifica privata AES-256-GCM della ROM BPEI (storico: workflow rimossi)](docs/PRIVATE_ROM_TEST_SETUP.md)
- [Riferimenti tecnici](docs/SOURCES.md)
- [Inventario numerico machine-readable](docs/AUDIT_SUMMARY.json)

## Struttura di lavoro

`docs/` per decisioni e prove, `research/` per strumenti riproducibili, `tests/` per test automatizzati. I file generati da ROM e gli screenshot fedeli al gioco rimangono **locali** e non vengono mai caricati.

Ultima ricognizione iniziale: **2026-11-01**.

## Sopralluoghi Hoenn

- [20 microzone, 518 ID assegnati una sola volta](docs/fieldwork-zones/INDEX.md)
- [Protocollo comune e criteri di completamento](docs/fieldwork-zones/PROTOCOLLO.md)
- [Runner locale delle 20 zone](docs/LOCAL_HOENN_20_RUNNER.md)

I vecchi workflow GitHub con ROM cifrata e screenshot privati non fanno parte di questo repository pubblico; i documenti che li citano sono storici. La CI pubblica (`.github/workflows/research.yml`) esegue solo test sintetici e compilazioni, senza ROM né segreti.
