# 2026-11-01 — Primo audit gameplay con save avanzato

## Evidenze effettive (non un test su tutte le mappe)

ROM commerciale privata **BPEI**, verificata SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. Il file `.aesgcm` e la chiave separata, già forniti dal proprietario, sono stati verificati e decifrati in memoria. Nessuna ROM decifrata, chiave, salvataggio o screenshot è stata caricata sul repository.

Salvataggio: Flash128 recuperato dallo snapshot personale `.st2.gz` (generazioni 480 e 481, complete). Il test ha utilizzato mGBA 0.10.5 con un temporaneo save loader, senza scrivere il salvataggio originale, uno script di pulsanti `research/replays/2026-11-01_factory_fly_surf.txt` e due eseguibili di ricerca (stock headless e SDL2 con visuale 960×640).

**Percorso realmente eseguito:**

1. Frame 1950: `MapHeader` runtime `26:31 BattleFrontier_BattleFactoryLobby`, dentro la Fabbrica Lotta.
2. Frame 6690: uscita fisica dall'edificio; `MapHeader` runtime `26:4 BattleFrontier_OutsideWest`.
3. Frame 7200: compositing HD live esterno registrato; confronto indipendente con `mgba_local_scout` sullo **stesso salvataggio, trace e frame**: **38.400/38.400 RGB pixel del centro 240×160 identici**. SHA-256 RGB delle due regioni: `15db2202861ddcdcfa0873e0832dd58d68ca6fa24cbd58f1f4b55334aed00b53`.
4. Frame ~10350: Salamence usa **Volo**; schermata cartografica aperta.
5. Frame 12000: selezionata in-game **Bluruvia**; frame 12600: il personaggio è arrivato davanti al Centro Pokémon in **Bluruvia / Dewford Town `0:11`**. In questa seconda zona la mappa è stata identificata dalla scena in-game, **non** da un nuovo trace MapHeader, quindi contrassegnare `LOCATION_OBSERVED` ma `MAP_HEADER_UNVERIFIED`.
6. Frame 14100: davanti alla costa, richiesta `Vuoi usare SURF?`.
7. Frame 14700: `STARMIE usa SURF!`; frame 15800: personaggio visibilmente in acqua sulla cavalcatura di Surf; prosegue nuotando.
8. Frame 16800: incontro selvatico con **Wingull femmina Lv.23**, che ha interrotto il percorso. Non dichiarare transizione a una nuova rotta.

**Ramo di replay indipendente — Bici da corsa (Mach Bike):** Lo zaino, sezione `STRUM. BASE`, contiene `BICI CORSA` con bollino `SEL` (registrata). Con lo stesso salvataggio si parte dall'uscita della Fabbrica Lotta e si esegue `Select` al frame 8800; il personaggio sale sulla Bici da corsa e percorre il viale verso destra (input frame 8950–9030). Evidenza effettiva da screenshot di gioco, replay `research/replays/2026-11-01_mach_bike.txt`. L'altra bicicletta `BICI CROSS` non risulta nell'inventario attualmente aperto; lo scambio da Rydel a Ciclamipoli **non è stato ancora eseguito**.

**Verifica tecnica importante:** Il file raw della cattura stock termina con suffisso storico `.bgra`, ma il `color_t` della build mGBA usata è effettivamente RGBA in ordine di byte: convertire i frame con `Image.frombytes('RGBA',(240,160),buffer,'raw','RGBA')`. Interpretarli come BGRA scambierebbe rosso/blu e farebbe apparire l'acqua arancione, un **errore del visualizzatore**, non un difetto accertato della ROM o dell'emulazione.

## Stato delle attività

| Test | Esito |
|---|---|
| Import salvataggio e caricamento partita | PASS |
| Input manuali camminata e collisioni di alcuni ostacoli | ESEGUITO PARZIALMENTE |
| Warp Fabbrica Lotta -> settore Ovest | PASS |
| Centro stock/HD pixel-identico (frame 7200) | PASS |
| Volo Salamence -> Bluruvia | PASS |
| Surf Starmie, navigazione e incontro selvatico | PASS |
| Registrazione mappa runtime Bluruvia | NON VERIFICATO |
| Sub, Cascata, Taglio, Forza, Spaccaroccia, Flash | NON TESTATI |
| Bici da corsa / Mach Bike | PASS (Select, movimento, collisione stradale) |
| Bici cross / Acro Bike | NON TESTATA (scambio bici non effettuato) |
| Visita delle 518 mappe in gioco | NON COMPLETATA |
| Sprite/animazioni HD oltre 240×160 | NON VERIFICATI |

I file originali rimangono privati. Gli screenshot reali sono allegati soltanto al rapporto HTML privato in ChatGPT, **non a GitHub**.

## Regola di interpretazione

Una riga di input, un'immagine statica ROM o un contatto con una mappa non costituiscono automaticamente un test completo di raggiungibilità. Evidenze separate per: caricamento `MapHeader`, percorso reale, input MN, telecamera live e confronto pixel. Il target rimane la fedeltà assoluta, non una dichiarazione prematura di copertura totale.
