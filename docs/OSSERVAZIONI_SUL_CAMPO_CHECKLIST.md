# Osservazioni sul campo — Checklist completa Hoenn (Smeraldo italiano BPEI)

> **Stato aggiornato al 2 novembre 2026:** **937 movimenti confermati**, **88 coppie autentiche perimetrali** (176 PNG), 7 layout con tracce, **0/518 mappe completate**. [Rapporto consolidato](QA_FIELDWORK_STATUS_CURRENT_2026_11_02.md).

> **Piano parallelo dal 4 novembre 2026:** [20 zone e prompt agenti](fieldwork-zones/INDEX.md); [manifest univoco delle 518 mappe](fieldwork-zones/manifest.json). Il piano non completa automaticamente alcuna mappa. L'ultimo archivio acquisizioni riporta **2.278 movimenti / 132 coppie**, ma **0/518 mappe certificate**. I contatori storici nel documento sottostante indicano lo stato di acquisizione al momento della loro compilazione.

## Fonti e perimetro dell'inventario

- **Bulbapedia**: [Hoenn](https://bulbapedia.bulbagarden.net/wiki/Hoenn), [Template:Hoenn](https://bulbapedia.bulbagarden.net/wiki/Template:Hoenn), [elenco percorsi](https://bulbapedia.bulbagarden.net/wiki/List_of_routes), [Albanova](https://bulbapedia.bulbagarden.net/wiki/Littleroot_Town). Le pagine determinano l'ordine numerico dei **34 percorsi (101–134)** e il catalogo di città, paesi e località.
- **Fonte primaria per le stanze/floors realmente distinti nel gioco**: catalogo di tutte le **518** voci ROM italiane `data/Classificazione_518_mappe.csv` nel repository, perché Bulbapedia tratta molte case/scale/piani assieme e non fornisce necessariamente un ID per ogni stanza.
- Gli identificativi `gruppo:mappa` e i nomi dopo il trattino sono **identificatori tecnici ROM**, non titoli ufficiali Bulbapedia; non inventare camere o collegamenti. Le mappe inutilizzate sono elencate a parte e non segnate come raggiungibili.
- L'ordine operativo parte da **Albanova → 101 → Solarosa → 102 → 103**, quindi prosegue per numero di percorso (con i centri e le strutture abbinati ai punti dell'itinerario). È un **ordine di audit**, non una dichiarazione che tutto sia visitabile in sequenza senza Volo o ritorni.

## Regole per spuntare una casella

Una mappa può diventare `[x]` **solo** quando (1) è stata aperta nel gioco originale; (2) il personaggio ne ha percorso il perimetro *accessibile*, inclusi ostacoli, porte e angoli con i relativi esiti; (3) è stata salvata una coppia di screenshot originale 240×160 + HD 960×640 **soltanto su ogni coordinata perimetrale realmente raggiunta (una per coordinata)**, nello stesso frame e con identico stato; tutti i movimenti interni restano soltanto nel tracciato; (4) è stato salvato un tracciato di input e posizioni con checksum e progressione; (5) il confronto del riquadro originale è esatto; (6) sono registrate le aree inaccessibili e il motivo. Per interni su più piani, un piano è una mappa autonoma. Se la periferia HD non è verificabile, mantenerla nera e annotare `HD_UNVERIFIED`.

Struttura prevista: `osservazioni sul campo/<nome-area>/<id-mappa>/originale/step_NNNN.png`, `.../hd/step_NNNN.png`, `.../tracciato.csv`, `.../report.json`. Non committare ROM, chiave AES, salvataggi personali o screenshot estratti dal gioco nel repository Git pubblico; conservarli in archivio di ricerca privato separato, e versionare solo metadati, checklist e hash.

**Ultima continuazione:** 109 nuovi passi di `0:9` registrati in stock mGBA 0.10.5, 218 PNG su GitHub (`7b3ca66`). **119 coordinate distinte osservate** nell'esterno; nessuna mappa viene spuntata senza l'audit del perimetro, collisioni e secondo replay stock.

## Avanzamento generale

- [ ] Albanova esterno + laboratorio + casa protagonista PT/P1 + casa rivale PT/P1 (6 mappe)
- [ ] Percorso 101 (perimetro esterno)
- [ ] Continuare tutti gli altri percorsi/insediamenti e mappe di supporto

**Contatore: 0 / 518** ambienti completati. Ciascuna riga seguente rappresenta una mappa ROM univoca; la checklist dei centri comprende gli interni del tipo 1F, 2F, sotterranei e altre stanze effettivamente esistenti.

### Albanova — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Littleroot_Town) (6 mappe)

- [ ] `0:9` — **Perimetro esterno** (`LittlerootTown`; TOWN)
- [ ] `1:0` — Brendans House · 1F (`LittlerootTown_BrendansHouse_1F`; INDOOR)
- [ ] `1:1` — Brendans House · 2F (`LittlerootTown_BrendansHouse_2F`; INDOOR)
- [ ] `1:2` — Mays House · 1F (`LittlerootTown_MaysHouse_1F`; INDOOR)
- [ ] `1:3` — Mays House · 2F (`LittlerootTown_MaysHouse_2F`; INDOOR)
- [ ] `1:4` — Professor Birchs Lab (`LittlerootTown_ProfessorBirchsLab`; INDOOR)

### Percorso 101 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_101) (1 mappa)

- [ ] `0:16` — **Perimetro esterno** (`Route101`; ROUTE)

### Solarosa — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Oldale_Town) (6 mappe)

- [ ] `0:10` — **Perimetro esterno** (`OldaleTown`; TOWN)
- [ ] `2:0` — House1 (`OldaleTown_House1`; INDOOR)
- [ ] `2:1` — House2 (`OldaleTown_House2`; INDOOR)
- [ ] `2:2` — Pokemon Center · 1F (`OldaleTown_PokemonCenter_1F`; INDOOR)
- [ ] `2:3` — Pokemon Center · 2F (`OldaleTown_PokemonCenter_2F`; INDOOR)
- [ ] `2:4` — Mart (`OldaleTown_Mart`; INDOOR)

### Percorso 102 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_102) (1 mappa)

- [ ] `0:17` — **Perimetro esterno** (`Route102`; ROUTE)

### Percorso 103 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_103) (1 mappa)

- [ ] `0:18` — **Perimetro esterno** (`Route103`; ROUTE)

### Petalipoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Petalburg_City) (8 mappe)

- [ ] `0:0` — **Perimetro esterno** (`PetalburgCity`; CITY)
- [ ] `8:0` — Wallys House (`PetalburgCity_WallysHouse`; INDOOR)
- [ ] `8:1` — Gym (`PetalburgCity_Gym`; INDOOR)
- [ ] `8:2` — House1 (`PetalburgCity_House1`; INDOOR)
- [ ] `8:3` — House2 (`PetalburgCity_House2`; INDOOR)
- [ ] `8:4` — Pokemon Center · 1F (`PetalburgCity_PokemonCenter_1F`; INDOOR)
- [ ] `8:5` — Pokemon Center · 2F (`PetalburgCity_PokemonCenter_2F`; INDOOR)
- [ ] `8:6` — Mart (`PetalburgCity_Mart`; INDOOR)

### Percorso 104 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_104) (3 mappe)

- [ ] `0:19` — **Perimetro esterno** (`Route104`; ROUTE)
- [ ] `17:0` — Mr Brineys House (`Route104_MrBrineysHouse`; INDOOR)
- [ ] `17:1` — Pretty Petal Flower Shop (`Route104_PrettyPetalFlowerShop`; INDOOR)

### Bosco Petalo — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Petalburg_Woods) (1 mappa)

- [ ] `24:11` — **Perimetro esterno** (`PetalburgWoods`; ROUTE)

### Ferrugipoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Rustboro_City) (18 mappe)

- [ ] `0:3` — **Perimetro esterno** (`RustboroCity`; CITY)
- [ ] `11:0` — Devon Corp · 1F (`RustboroCity_DevonCorp_1F`; INDOOR)
- [ ] `11:1` — Devon Corp · 2F (`RustboroCity_DevonCorp_2F`; INDOOR)
- [ ] `11:2` — Devon Corp · 3F (`RustboroCity_DevonCorp_3F`; INDOOR)
- [ ] `11:3` — Gym (`RustboroCity_Gym`; INDOOR)
- [ ] `11:4` — Pokemon School (`RustboroCity_PokemonSchool`; INDOOR)
- [ ] `11:5` — Pokemon Center · 1F (`RustboroCity_PokemonCenter_1F`; INDOOR)
- [ ] `11:6` — Pokemon Center · 2F (`RustboroCity_PokemonCenter_2F`; INDOOR)
- [ ] `11:7` — Mart (`RustboroCity_Mart`; INDOOR)
- [ ] `11:8` — Flat1 · 1F (`RustboroCity_Flat1_1F`; INDOOR)
- [ ] `11:9` — Flat1 · 2F (`RustboroCity_Flat1_2F`; INDOOR)
- [ ] `11:10` — House1 (`RustboroCity_House1`; INDOOR)
- [ ] `11:11` — Cutters House (`RustboroCity_CuttersHouse`; INDOOR)
- [ ] `11:12` — House2 (`RustboroCity_House2`; INDOOR)
- [ ] `11:13` — Flat2 · 1F (`RustboroCity_Flat2_1F`; INDOOR)
- [ ] `11:14` — Flat2 · 2F (`RustboroCity_Flat2_2F`; INDOOR)
- [ ] `11:15` — Flat2 · 3F (`RustboroCity_Flat2_3F`; INDOOR)
- [ ] `11:16` — House3 (`RustboroCity_House3`; INDOOR)

### Percorso 105 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_105) (1 mappa)

- [ ] `0:20` — **Perimetro esterno** (`Route105`; ROUTE)

### Percorso 106 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_106) (1 mappa)

- [ ] `0:21` — **Perimetro esterno** (`Route106`; ROUTE)

### Bluruvia — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Dewford_Town) (7 mappe)

- [ ] `0:11` — **Perimetro esterno** (`DewfordTown`; TOWN)
- [ ] `3:0` — House1 (`DewfordTown_House1`; INDOOR)
- [ ] `3:1` — Pokemon Center · 1F (`DewfordTown_PokemonCenter_1F`; INDOOR)
- [ ] `3:2` — Pokemon Center · 2F (`DewfordTown_PokemonCenter_2F`; INDOOR)
- [ ] `3:3` — Gym (`DewfordTown_Gym`; INDOOR)
- [ ] `3:4` — Hall (`DewfordTown_Hall`; INDOOR)
- [ ] `3:5` — House2 (`DewfordTown_House2`; INDOOR)

### Percorso 107 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_107) (1 mappa)

- [ ] `0:22` — **Perimetro esterno** (`Route107`; ROUTE)

### Percorso 108 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_108) (1 mappa)

- [ ] `0:23` — **Perimetro esterno** (`Route108`; ROUTE)

### Percorso 109 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_109) (2 mappe)

- [ ] `0:24` — **Perimetro esterno** (`Route109`; ROUTE)
- [ ] `28:0` — Seashore House (`Route109_SeashoreHouse`; INDOOR)

### Percorso 110 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_110) (14 mappe)

- [ ] `0:25` — **Perimetro esterno** (`Route110`; ROUTE)
- [ ] `29:0` — Trick House Entrance (`Route110_TrickHouseEntrance`; INDOOR)
- [ ] `29:1` — Trick House End (`Route110_TrickHouseEnd`; INDOOR)
- [ ] `29:2` — Trick House Corridor (`Route110_TrickHouseCorridor`; INDOOR)
- [ ] `29:3` — Trick House Puzzle1 (`Route110_TrickHousePuzzle1`; INDOOR)
- [ ] `29:4` — Trick House Puzzle2 (`Route110_TrickHousePuzzle2`; INDOOR)
- [ ] `29:5` — Trick House Puzzle3 (`Route110_TrickHousePuzzle3`; INDOOR)
- [ ] `29:6` — Trick House Puzzle4 (`Route110_TrickHousePuzzle4`; INDOOR)
- [ ] `29:7` — Trick House Puzzle5 (`Route110_TrickHousePuzzle5`; INDOOR)
- [ ] `29:8` — Trick House Puzzle6 (`Route110_TrickHousePuzzle6`; INDOOR)
- [ ] `29:9` — Trick House Puzzle7 (`Route110_TrickHousePuzzle7`; INDOOR)
- [ ] `29:10` — Trick House Puzzle8 (`Route110_TrickHousePuzzle8`; INDOOR)
- [ ] `29:11` — Seaside Cycling Road South Entrance (`Route110_SeasideCyclingRoadSouthEntrance`; INDOOR)
- [ ] `29:12` — Seaside Cycling Road North Entrance (`Route110_SeasideCyclingRoadNorthEntrance`; INDOOR)

### Porto Selcepoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Slateport_City) (15 mappe)

- [ ] `0:1` — **Perimetro esterno** (`SlateportCity`; CITY)
- [ ] `9:0` — Sterns Shipyard · 1F (`SlateportCity_SternsShipyard_1F`; INDOOR)
- [ ] `9:1` — Sterns Shipyard · 2F (`SlateportCity_SternsShipyard_2F`; INDOOR)
- [ ] `9:2` — Battle Tent Lobby (`SlateportCity_BattleTentLobby`; INDOOR)
- [ ] `9:3` — Battle Tent Corridor (`SlateportCity_BattleTentCorridor`; INDOOR)
- [ ] `9:4` — Battle Tent Battle Room (`SlateportCity_BattleTentBattleRoom`; INDOOR)
- [ ] `9:5` — Name Raters House (`SlateportCity_NameRatersHouse`; INDOOR)
- [ ] `9:6` — Pokemon Fan Club (`SlateportCity_PokemonFanClub`; INDOOR)
- [ ] `9:7` — Oceanic Museum · 1F (`SlateportCity_OceanicMuseum_1F`; INDOOR)
- [ ] `9:8` — Oceanic Museum · 2F (`SlateportCity_OceanicMuseum_2F`; INDOOR)
- [ ] `9:9` — Harbor (`SlateportCity_Harbor`; INDOOR)
- [ ] `9:10` — House (`SlateportCity_House`; INDOOR)
- [ ] `9:11` — Pokemon Center · 1F (`SlateportCity_PokemonCenter_1F`; INDOOR)
- [ ] `9:12` — Pokemon Center · 2F (`SlateportCity_PokemonCenter_2F`; INDOOR)
- [ ] `9:13` — Mart (`SlateportCity_Mart`; INDOOR)

### Percorso 111 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_111) (3 mappe)

- [ ] `0:26` — **Perimetro esterno** (`Route111`; ROUTE)
- [ ] `18:0` — Winstrate Familys House (`Route111_WinstrateFamilysHouse`; INDOOR)
- [ ] `18:1` — Old Ladys Rest Stop (`Route111_OldLadysRestStop`; INDOOR)

### Ciclamipoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Mauville_City) (9 mappe)

- [ ] `0:2` — **Perimetro esterno** (`MauvilleCity`; CITY)
- [ ] `10:0` — Gym (`MauvilleCity_Gym`; INDOOR)
- [ ] `10:1` — Bike Shop (`MauvilleCity_BikeShop`; INDOOR)
- [ ] `10:2` — House1 (`MauvilleCity_House1`; INDOOR)
- [ ] `10:3` — Game Corner (`MauvilleCity_GameCorner`; INDOOR)
- [ ] `10:4` — House2 (`MauvilleCity_House2`; INDOOR)
- [ ] `10:5` — Pokemon Center · 1F (`MauvilleCity_PokemonCenter_1F`; INDOOR)
- [ ] `10:6` — Pokemon Center · 2F (`MauvilleCity_PokemonCenter_2F`; INDOOR)
- [ ] `10:7` — Mart (`MauvilleCity_Mart`; INDOOR)

### Percorso 112 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_112) (2 mappe)

- [ ] `0:27` — **Perimetro esterno** (`Route112`; ROUTE)
- [ ] `19:0` — Cable Car Station (`Route112_CableCarStation`; INDOOR)

### Percorso 113 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_113) (2 mappe)

- [ ] `0:28` — **Perimetro esterno** (`Route113`; ROUTE)
- [ ] `30:0` — Glass Workshop (`Route113_GlassWorkshop`; INDOOR)

### Mentania — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Verdanturf_Town) (10 mappe)

- [ ] `0:14` — **Perimetro esterno** (`VerdanturfTown`; TOWN)
- [ ] `6:0` — Battle Tent Lobby (`VerdanturfTown_BattleTentLobby`; INDOOR)
- [ ] `6:1` — Battle Tent Corridor (`VerdanturfTown_BattleTentCorridor`; INDOOR)
- [ ] `6:2` — Battle Tent Battle Room (`VerdanturfTown_BattleTentBattleRoom`; INDOOR)
- [ ] `6:3` — Mart (`VerdanturfTown_Mart`; INDOOR)
- [ ] `6:4` — Pokemon Center · 1F (`VerdanturfTown_PokemonCenter_1F`; INDOOR)
- [ ] `6:5` — Pokemon Center · 2F (`VerdanturfTown_PokemonCenter_2F`; INDOOR)
- [ ] `6:6` — Wandas House (`VerdanturfTown_WandasHouse`; INDOOR)
- [ ] `6:7` — Friendship Raters House (`VerdanturfTown_FriendshipRatersHouse`; INDOOR)
- [ ] `6:8` — House (`VerdanturfTown_House`; INDOOR)

### Percorso 114 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_114) (4 mappe)

- [ ] `0:29` — **Perimetro esterno** (`Route114`; ROUTE)
- [ ] `20:0` — Fossil Maniacs House (`Route114_FossilManiacsHouse`; INDOOR)
- [ ] `20:1` — Fossil Maniacs Tunnel (`Route114_FossilManiacsTunnel`; INDOOR)
- [ ] `20:2` — Lanettes House (`Route114_LanettesHouse`; INDOOR)

### Brunifoglia — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Fallarbor_Town) (9 mappe)

- [ ] `0:13` — **Perimetro esterno** (`FallarborTown`; TOWN)
- [ ] `5:0` — Mart (`FallarborTown_Mart`; INDOOR)
- [ ] `5:1` — Battle Tent Lobby (`FallarborTown_BattleTentLobby`; INDOOR)
- [ ] `5:2` — Battle Tent Corridor (`FallarborTown_BattleTentCorridor`; INDOOR)
- [ ] `5:3` — Battle Tent Battle Room (`FallarborTown_BattleTentBattleRoom`; INDOOR)
- [ ] `5:4` — Pokemon Center · 1F (`FallarborTown_PokemonCenter_1F`; INDOOR)
- [ ] `5:5` — Pokemon Center · 2F (`FallarborTown_PokemonCenter_2F`; INDOOR)
- [ ] `5:6` — Cozmos House (`FallarborTown_CozmosHouse`; INDOOR)
- [ ] `5:7` — Move Relearners House (`FallarborTown_MoveRelearnersHouse`; INDOOR)

### Percorso 115 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_115) (1 mappa)

- [ ] `0:30` — **Perimetro esterno** (`Route115`; ROUTE)

### Cuordilava — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Lavaridge_Town) (8 mappe)

- [ ] `0:12` — **Perimetro esterno** (`LavaridgeTown`; TOWN)
- [ ] `4:0` — Herb Shop (`LavaridgeTown_HerbShop`; INDOOR)
- [ ] `4:1` — Gym · 1F (`LavaridgeTown_Gym_1F`; INDOOR)
- [ ] `4:2` — Gym · B1F (`LavaridgeTown_Gym_B1F`; INDOOR)
- [ ] `4:3` — House (`LavaridgeTown_House`; INDOOR)
- [ ] `4:4` — Mart (`LavaridgeTown_Mart`; INDOOR)
- [ ] `4:5` — Pokemon Center · 1F (`LavaridgeTown_PokemonCenter_1F`; INDOOR)
- [ ] `4:6` — Pokemon Center · 2F (`LavaridgeTown_PokemonCenter_2F`; INDOOR)

### Percorso 116 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_116) (2 mappe)

- [ ] `0:31` — **Perimetro esterno** (`Route116`; ROUTE)
- [ ] `21:0` — Tunnelers Rest House (`Route116_TunnelersRestHouse`; INDOOR)

### Percorso 117 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_117) (2 mappe)

- [ ] `0:32` — **Perimetro esterno** (`Route117`; ROUTE)
- [ ] `22:0` — Pokemon Day Care (`Route117_PokemonDayCare`; INDOOR)

### Percorso 118 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_118) (1 mappa)

- [ ] `0:33` — **Perimetro esterno** (`Route118`; ROUTE)

### Percorso 119 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_119) (4 mappe)

- [ ] `0:34` — **Perimetro esterno** (`Route119`; ROUTE)
- [ ] `32:0` — Weather Institute · 1F (`Route119_WeatherInstitute_1F`; INDOOR)
- [ ] `32:1` — Weather Institute · 2F (`Route119_WeatherInstitute_2F`; INDOOR)
- [ ] `32:2` — House (`Route119_House`; INDOOR)

### Forestopoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Fortree_City) (11 mappe)

- [ ] `0:4` — **Perimetro esterno** (`FortreeCity`; CITY)
- [ ] `12:0` — House1 (`FortreeCity_House1`; INDOOR)
- [ ] `12:1` — Gym (`FortreeCity_Gym`; INDOOR)
- [ ] `12:2` — Pokemon Center · 1F (`FortreeCity_PokemonCenter_1F`; INDOOR)
- [ ] `12:3` — Pokemon Center · 2F (`FortreeCity_PokemonCenter_2F`; INDOOR)
- [ ] `12:4` — Mart (`FortreeCity_Mart`; INDOOR)
- [ ] `12:5` — House2 (`FortreeCity_House2`; INDOOR)
- [ ] `12:6` — House3 (`FortreeCity_House3`; INDOOR)
- [ ] `12:7` — House4 (`FortreeCity_House4`; INDOOR)
- [ ] `12:8` — House5 (`FortreeCity_House5`; INDOOR)
- [ ] `12:9` — Decoration Shop (`FortreeCity_DecorationShop`; INDOOR)

### Percorso 120 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_120) (1 mappa)

- [ ] `0:35` — **Perimetro esterno** (`Route120`; ROUTE)

### Percorso 121 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_121) (2 mappe)

- [ ] `0:36` — **Perimetro esterno** (`Route121`; ROUTE)
- [ ] `23:0` — Safari Zone Entrance (`Route121_SafariZoneEntrance`; INDOOR)

### Percorso 122 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_122) (1 mappa)

- [ ] `0:37` — **Perimetro esterno** (`Route122`; ROUTE)

### Porto Alghepoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Lilycove_City) (23 mappe)

- [ ] `0:5` — **Perimetro esterno** (`LilycoveCity`; CITY)
- [ ] `13:0` — Cove Lily Motel · 1F (`LilycoveCity_CoveLilyMotel_1F`; INDOOR)
- [ ] `13:1` — Cove Lily Motel · 2F (`LilycoveCity_CoveLilyMotel_2F`; INDOOR)
- [ ] `13:2` — Lilycove Museum · 1F (`LilycoveCity_LilycoveMuseum_1F`; INDOOR)
- [ ] `13:3` — Lilycove Museum · 2F (`LilycoveCity_LilycoveMuseum_2F`; INDOOR)
- [ ] `13:4` — Contest Lobby (`LilycoveCity_ContestLobby`; INDOOR)
- [ ] `13:5` — Contest Hall (`LilycoveCity_ContestHall`; INDOOR)
- [ ] `13:6` — Pokemon Center · 1F (`LilycoveCity_PokemonCenter_1F`; INDOOR)
- [ ] `13:7` — Pokemon Center · 2F (`LilycoveCity_PokemonCenter_2F`; INDOOR)
- [ ] `13:9` — Pokemon Trainer Fan Club (`LilycoveCity_PokemonTrainerFanClub`; INDOOR)
- [ ] `13:10` — Harbor (`LilycoveCity_Harbor`; INDOOR)
- [ ] `13:11` — Move Deleters House (`LilycoveCity_MoveDeletersHouse`; INDOOR)
- [ ] `13:12` — House1 (`LilycoveCity_House1`; INDOOR)
- [ ] `13:13` — House2 (`LilycoveCity_House2`; INDOOR)
- [ ] `13:14` — House3 (`LilycoveCity_House3`; INDOOR)
- [ ] `13:15` — House4 (`LilycoveCity_House4`; INDOOR)
- [ ] `13:16` — Department Store · 1F (`LilycoveCity_DepartmentStore_1F`; INDOOR)
- [ ] `13:17` — Department Store · 2F (`LilycoveCity_DepartmentStore_2F`; INDOOR)
- [ ] `13:18` — Department Store · 3F (`LilycoveCity_DepartmentStore_3F`; INDOOR)
- [ ] `13:19` — Department Store · 4F (`LilycoveCity_DepartmentStore_4F`; INDOOR)
- [ ] `13:20` — Department Store · 5F (`LilycoveCity_DepartmentStore_5F`; INDOOR)
- [ ] `13:21` — Department Store Rooftop (`LilycoveCity_DepartmentStoreRooftop`; INDOOR)
- [ ] `13:22` — Department Store Elevator (`LilycoveCity_DepartmentStoreElevator`; INDOOR)

### Percorso 123 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_123) (2 mappe)

- [ ] `0:38` — **Perimetro esterno** (`Route123`; ROUTE)
- [ ] `31:0` — Berry Masters House (`Route123_BerryMastersHouse`; INDOOR)

### Percorso 124 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_124) (2 mappe)

- [ ] `0:39` — **Perimetro esterno** (`Route124`; OCEAN_ROUTE)
- [ ] `33:0` — Diving Treasure Hunters House (`Route124_DivingTreasureHuntersHouse`; INDOOR)

### Percorso 125 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_125) (1 mappa)

- [ ] `0:40` — **Perimetro esterno** (`Route125`; OCEAN_ROUTE)

### Verdeazzupoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Mossdeep_City) (14 mappe)

- [ ] `0:6` — **Perimetro esterno** (`MossdeepCity`; CITY)
- [ ] `14:0` — Gym (`MossdeepCity_Gym`; INDOOR)
- [ ] `14:1` — House1 (`MossdeepCity_House1`; INDOOR)
- [ ] `14:2` — House2 (`MossdeepCity_House2`; INDOOR)
- [ ] `14:3` — Pokemon Center · 1F (`MossdeepCity_PokemonCenter_1F`; INDOOR)
- [ ] `14:4` — Pokemon Center · 2F (`MossdeepCity_PokemonCenter_2F`; INDOOR)
- [ ] `14:5` — Mart (`MossdeepCity_Mart`; INDOOR)
- [ ] `14:6` — House3 (`MossdeepCity_House3`; INDOOR)
- [ ] `14:7` — Stevens House (`MossdeepCity_StevensHouse`; INDOOR)
- [ ] `14:8` — House4 (`MossdeepCity_House4`; INDOOR)
- [ ] `14:9` — Space Center · 1F (`MossdeepCity_SpaceCenter_1F`; INDOOR)
- [ ] `14:10` — Space Center · 2F (`MossdeepCity_SpaceCenter_2F`; INDOOR)
- [ ] `14:11` — Game Corner · 1F (`MossdeepCity_GameCorner_1F`; INDOOR)
- [ ] `14:12` — Game Corner · B1F (`MossdeepCity_GameCorner_B1F`; INDOOR)

### Percorso 126 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_126) (1 mappa)

- [ ] `0:41` — **Perimetro esterno** (`Route126`; OCEAN_ROUTE)

### Percorso 127 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_127) (1 mappa)

- [ ] `0:42` — **Perimetro esterno** (`Route127`; OCEAN_ROUTE)

### Ceneride — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Sootopolis_City) (16 mappe)

- [ ] `0:7` — **Perimetro esterno** (`SootopolisCity`; CITY)
- [ ] `15:0` — Gym · 1F (`SootopolisCity_Gym_1F`; INDOOR)
- [ ] `15:1` — Gym · B1F (`SootopolisCity_Gym_B1F`; INDOOR)
- [ ] `15:2` — Pokemon Center · 1F (`SootopolisCity_PokemonCenter_1F`; INDOOR)
- [ ] `15:3` — Pokemon Center · 2F (`SootopolisCity_PokemonCenter_2F`; INDOOR)
- [ ] `15:4` — Mart (`SootopolisCity_Mart`; INDOOR)
- [ ] `15:5` — House1 (`SootopolisCity_House1`; INDOOR)
- [ ] `15:6` — House2 (`SootopolisCity_House2`; INDOOR)
- [ ] `15:7` — House3 (`SootopolisCity_House3`; INDOOR)
- [ ] `15:8` — House4 (`SootopolisCity_House4`; INDOOR)
- [ ] `15:9` — House5 (`SootopolisCity_House5`; INDOOR)
- [ ] `15:10` — House6 (`SootopolisCity_House6`; INDOOR)
- [ ] `15:11` — House7 (`SootopolisCity_House7`; INDOOR)
- [ ] `15:12` — Lotad And Seedot House (`SootopolisCity_LotadAndSeedotHouse`; INDOOR)
- [ ] `15:13` — Mystery Events House · 1F (`SootopolisCity_MysteryEventsHouse_1F`; INDOOR)
- [ ] `15:14` — Mystery Events House · B1F (`SootopolisCity_MysteryEventsHouse_B1F`; INDOOR)

### Percorso 128 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_128) (1 mappa)

- [ ] `0:43` — **Perimetro esterno** (`Route128`; OCEAN_ROUTE)

### Percorso 129 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_129) (1 mappa)

- [ ] `0:44` — **Perimetro esterno** (`Route129`; OCEAN_ROUTE)

### Percorso 130 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_130) (1 mappa)

- [ ] `0:45` — **Perimetro esterno** (`Route130`; OCEAN_ROUTE)

### Percorso 131 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_131) (1 mappa)

- [ ] `0:46` — **Perimetro esterno** (`Route131`; OCEAN_ROUTE)

### Percorso 132 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_132) (1 mappa)

- [ ] `0:47` — **Perimetro esterno** (`Route132`; OCEAN_ROUTE)

### Orocea — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Pacifidlog_Town) (8 mappe)

- [ ] `0:15` — **Perimetro esterno** (`PacifidlogTown`; TOWN)
- [ ] `7:0` — Pokemon Center · 1F (`PacifidlogTown_PokemonCenter_1F`; INDOOR)
- [ ] `7:1` — Pokemon Center · 2F (`PacifidlogTown_PokemonCenter_2F`; INDOOR)
- [ ] `7:2` — House1 (`PacifidlogTown_House1`; INDOOR)
- [ ] `7:3` — House2 (`PacifidlogTown_House2`; INDOOR)
- [ ] `7:4` — House3 (`PacifidlogTown_House3`; INDOOR)
- [ ] `7:5` — House4 (`PacifidlogTown_House4`; INDOOR)
- [ ] `7:6` — House5 (`PacifidlogTown_House5`; INDOOR)

### Percorso 133 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_133) (1 mappa)

- [ ] `0:48` — **Perimetro esterno** (`Route133`; OCEAN_ROUTE)

### Percorso 134 — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_134) (1 mappa)

- [ ] `0:49` — **Perimetro esterno** (`Route134`; OCEAN_ROUTE)

### Iridopoli — [Bulbapedia](https://bulbapedia.bulbagarden.net/wiki/Ever_Grande_City) (16 mappe)

- [ ] `0:8` — **Perimetro esterno** (`EverGrandeCity`; CITY)
- [ ] `16:0` — Sidneys Room (`EverGrandeCity_SidneysRoom`; INDOOR)
- [ ] `16:1` — Phoebes Room (`EverGrandeCity_PhoebesRoom`; INDOOR)
- [ ] `16:2` — Glacias Room (`EverGrandeCity_GlaciasRoom`; INDOOR)
- [ ] `16:3` — Drakes Room (`EverGrandeCity_DrakesRoom`; INDOOR)
- [ ] `16:4` — Champions Room (`EverGrandeCity_ChampionsRoom`; INDOOR)
- [ ] `16:5` — Hall1 (`EverGrandeCity_Hall1`; INDOOR)
- [ ] `16:6` — Hall2 (`EverGrandeCity_Hall2`; INDOOR)
- [ ] `16:7` — Hall3 (`EverGrandeCity_Hall3`; INDOOR)
- [ ] `16:8` — Hall4 (`EverGrandeCity_Hall4`; INDOOR)
- [ ] `16:9` — Hall5 (`EverGrandeCity_Hall5`; INDOOR)
- [ ] `16:10` — Pokemon League · 1F (`EverGrandeCity_PokemonLeague_1F`; INDOOR)
- [ ] `16:11` — Hall Of Fame (`EverGrandeCity_HallOfFame`; INDOOR)
- [ ] `16:12` — Pokemon Center · 1F (`EverGrandeCity_PokemonCenter_1F`; INDOOR)
- [ ] `16:13` — Pokemon Center · 2F (`EverGrandeCity_PokemonCenter_2F`; INDOOR)
- [ ] `16:14` — Pokemon League · 2F (`EverGrandeCity_PokemonLeague_2F`; INDOOR)

### Zone subacquee (12 mappe)

- [ ] `0:50` — Underwater · Route124 (`Underwater_Route124`; UNDERWATER)
- [ ] `0:51` — Underwater · Route126 (`Underwater_Route126`; UNDERWATER)
- [ ] `0:52` — Underwater · Route127 (`Underwater_Route127`; UNDERWATER)
- [ ] `0:53` — Underwater · Route128 (`Underwater_Route128`; UNDERWATER)
- [ ] `0:54` — Underwater · Route129 (`Underwater_Route129`; UNDERWATER)
- [ ] `0:55` — Underwater · Route105 (`Underwater_Route105`; UNDERWATER)
- [ ] `0:56` — Underwater · Route125 (`Underwater_Route125`; UNDERWATER)
- [ ] `24:5` — Underwater · Sootopolis City (`Underwater_SootopolisCity`; UNDERWATER)
- [ ] `24:26` — Underwater · Seafloor Cavern (`Underwater_SeafloorCavern`; UNDERWATER)
- [ ] `24:69` — Underwater · Route134 (`Underwater_Route134`; UNDERWATER)
- [ ] `24:70` — Underwater · Sealed Chamber (`Underwater_SealedChamber`; UNDERWATER)
- [ ] `24:101` — Underwater · Marine Cave (`Underwater_MarineCave`; UNDERWATER)

### Grotte, dungeon e luoghi speciali (96 mappe)

- [ ] `24:0` — Meteor Falls · 1F · 1R (`MeteorFalls_1F_1R`; UNDERGROUND)
- [ ] `24:1` — Meteor Falls · 1F · 2R (`MeteorFalls_1F_2R`; UNDERGROUND)
- [ ] `24:2` — Meteor Falls · B1F · 1R (`MeteorFalls_B1F_1R`; UNDERGROUND)
- [ ] `24:3` — Meteor Falls · B1F · 2R (`MeteorFalls_B1F_2R`; UNDERGROUND)
- [ ] `24:4` — Rusturf Tunnel (`RusturfTunnel`; UNDERGROUND)
- [ ] `24:6` — Desert Ruins (`DesertRuins`; UNDERGROUND)
- [ ] `24:7` — Granite Cave · 1F (`GraniteCave_1F`; UNDERGROUND)
- [ ] `24:8` — Granite Cave · B1F (`GraniteCave_B1F`; UNDERGROUND)
- [ ] `24:9` — Granite Cave · B2F (`GraniteCave_B2F`; UNDERGROUND)
- [ ] `24:10` — Granite Cave · Stevens Room (`GraniteCave_StevensRoom`; UNDERGROUND)
- [ ] `24:12` — Mt Chimney (`MtChimney`; ROUTE)
- [ ] `24:13` — Jagged Pass (`JaggedPass`; ROUTE)
- [ ] `24:14` — Fiery Path (`FieryPath`; UNDERGROUND)
- [ ] `24:15` — Mt Pyre · 1F (`MtPyre_1F`; INDOOR)
- [ ] `24:16` — Mt Pyre · 2F (`MtPyre_2F`; INDOOR)
- [ ] `24:17` — Mt Pyre · 3F (`MtPyre_3F`; INDOOR)
- [ ] `24:18` — Mt Pyre · 4F (`MtPyre_4F`; INDOOR)
- [ ] `24:19` — Mt Pyre · 5F (`MtPyre_5F`; INDOOR)
- [ ] `24:20` — Mt Pyre · 6F (`MtPyre_6F`; INDOOR)
- [ ] `24:21` — Mt Pyre · Exterior (`MtPyre_Exterior`; ROUTE)
- [ ] `24:22` — Mt Pyre · Summit (`MtPyre_Summit`; ROUTE)
- [ ] `24:23` — Aqua Hideout · 1F (`AquaHideout_1F`; INDOOR)
- [ ] `24:24` — Aqua Hideout · B1F (`AquaHideout_B1F`; INDOOR)
- [ ] `24:25` — Aqua Hideout · B2F (`AquaHideout_B2F`; INDOOR)
- [ ] `24:27` — Seafloor Cavern · Entrance (`SeafloorCavern_Entrance`; UNDERGROUND)
- [ ] `24:28` — Seafloor Cavern · Room1 (`SeafloorCavern_Room1`; UNDERGROUND)
- [ ] `24:29` — Seafloor Cavern · Room2 (`SeafloorCavern_Room2`; UNDERGROUND)
- [ ] `24:30` — Seafloor Cavern · Room3 (`SeafloorCavern_Room3`; UNDERGROUND)
- [ ] `24:31` — Seafloor Cavern · Room4 (`SeafloorCavern_Room4`; UNDERGROUND)
- [ ] `24:32` — Seafloor Cavern · Room5 (`SeafloorCavern_Room5`; UNDERGROUND)
- [ ] `24:33` — Seafloor Cavern · Room6 (`SeafloorCavern_Room6`; UNDERGROUND)
- [ ] `24:34` — Seafloor Cavern · Room7 (`SeafloorCavern_Room7`; UNDERGROUND)
- [ ] `24:35` — Seafloor Cavern · Room8 (`SeafloorCavern_Room8`; UNDERGROUND)
- [ ] `24:36` — Seafloor Cavern · Room9 (`SeafloorCavern_Room9`; UNDERGROUND)
- [ ] `24:37` — Cave Of Origin · Entrance (`CaveOfOrigin_Entrance`; UNDERGROUND)
- [ ] `24:38` — Cave Of Origin · 1F (`CaveOfOrigin_1F`; UNDERGROUND)
- [ ] `24:42` — Cave Of Origin · B1F (`CaveOfOrigin_B1F`; UNDERGROUND)
- [ ] `24:43` — Victory Road · 1F (`VictoryRoad_1F`; UNDERGROUND)
- [ ] `24:44` — Victory Road · B1F (`VictoryRoad_B1F`; UNDERGROUND)
- [ ] `24:45` — Victory Road · B2F (`VictoryRoad_B2F`; UNDERGROUND)
- [ ] `24:46` — Shoal Cave · Low Tide Entrance Room (`ShoalCave_LowTideEntranceRoom`; UNDERGROUND)
- [ ] `24:47` — Shoal Cave · Low Tide Inner Room (`ShoalCave_LowTideInnerRoom`; UNDERGROUND)
- [ ] `24:48` — Shoal Cave · Low Tide Stairs Room (`ShoalCave_LowTideStairsRoom`; UNDERGROUND)
- [ ] `24:49` — Shoal Cave · Low Tide Lower Room (`ShoalCave_LowTideLowerRoom`; UNDERGROUND)
- [ ] `24:50` — Shoal Cave · High Tide Entrance Room (`ShoalCave_HighTideEntranceRoom`; UNDERGROUND)
- [ ] `24:51` — Shoal Cave · High Tide Inner Room (`ShoalCave_HighTideInnerRoom`; UNDERGROUND)
- [ ] `24:52` — New Mauville · Entrance (`NewMauville_Entrance`; UNDERGROUND)
- [ ] `24:53` — New Mauville · Inside (`NewMauville_Inside`; UNDERGROUND)
- [ ] `24:54` — Abandoned Ship · Deck (`AbandonedShip_Deck`; UNDERGROUND)
- [ ] `24:55` — Abandoned Ship · Corridors · 1F (`AbandonedShip_Corridors_1F`; UNDERGROUND)
- [ ] `24:56` — Abandoned Ship · Rooms · 1F (`AbandonedShip_Rooms_1F`; UNDERGROUND)
- [ ] `24:57` — Abandoned Ship · Corridors · B1F (`AbandonedShip_Corridors_B1F`; UNDERGROUND)
- [ ] `24:58` — Abandoned Ship · Rooms · B1F (`AbandonedShip_Rooms_B1F`; UNDERGROUND)
- [ ] `24:59` — Abandoned Ship · Rooms2 · B1F (`AbandonedShip_Rooms2_B1F`; UNDERGROUND)
- [ ] `24:60` — Abandoned Ship · Underwater1 (`AbandonedShip_Underwater1`; UNDERWATER)
- [ ] `24:61` — Abandoned Ship · Room · B1F (`AbandonedShip_Room_B1F`; UNDERGROUND)
- [ ] `24:62` — Abandoned Ship · Rooms2 · 1F (`AbandonedShip_Rooms2_1F`; UNDERGROUND)
- [ ] `24:63` — Abandoned Ship · Captains Office (`AbandonedShip_CaptainsOffice`; UNDERGROUND)
- [ ] `24:64` — Abandoned Ship · Underwater2 (`AbandonedShip_Underwater2`; UNDERWATER)
- [ ] `24:65` — Abandoned Ship · Hidden Floor Corridors (`AbandonedShip_HiddenFloorCorridors`; UNDERGROUND)
- [ ] `24:66` — Abandoned Ship · Hidden Floor Rooms (`AbandonedShip_HiddenFloorRooms`; UNDERGROUND)
- [ ] `24:67` — Island Cave (`IslandCave`; UNDERGROUND)
- [ ] `24:68` — Ancient Tomb (`AncientTomb`; UNDERGROUND)
- [ ] `24:71` — Sealed Chamber · Outer Room (`SealedChamber_OuterRoom`; UNDERGROUND)
- [ ] `24:72` — Sealed Chamber · Inner Room (`SealedChamber_InnerRoom`; UNDERGROUND)
- [ ] `24:73` — Scorched Slab (`ScorchedSlab`; UNDERGROUND)
- [ ] `24:77` — Sky Pillar · Entrance (`SkyPillar_Entrance`; UNDERGROUND)
- [ ] `24:78` — Sky Pillar · Outside (`SkyPillar_Outside`; ROUTE)
- [ ] `24:79` — Sky Pillar · 1F (`SkyPillar_1F`; UNDERGROUND)
- [ ] `24:80` — Sky Pillar · 2F (`SkyPillar_2F`; UNDERGROUND)
- [ ] `24:81` — Sky Pillar · 3F (`SkyPillar_3F`; UNDERGROUND)
- [ ] `24:82` — Sky Pillar · 4F (`SkyPillar_4F`; UNDERGROUND)
- [ ] `24:83` — Shoal Cave · Low Tide Ice Room (`ShoalCave_LowTideIceRoom`; UNDERGROUND)
- [ ] `24:84` — Sky Pillar · 5F (`SkyPillar_5F`; UNDERGROUND)
- [ ] `24:85` — Sky Pillar · Top (`SkyPillar_Top`; ROUTE)
- [ ] `24:86` — Magma Hideout · 1F (`MagmaHideout_1F`; UNDERGROUND)
- [ ] `24:87` — Magma Hideout · 2F · 1R (`MagmaHideout_2F_1R`; UNDERGROUND)
- [ ] `24:88` — Magma Hideout · 2F · 2R (`MagmaHideout_2F_2R`; UNDERGROUND)
- [ ] `24:89` — Magma Hideout · 3F · 1R (`MagmaHideout_3F_1R`; UNDERGROUND)
- [ ] `24:90` — Magma Hideout · 3F · 2R (`MagmaHideout_3F_2R`; UNDERGROUND)
- [ ] `24:91` — Magma Hideout · 4F (`MagmaHideout_4F`; UNDERGROUND)
- [ ] `24:92` — Magma Hideout · 3F · 3R (`MagmaHideout_3F_3R`; UNDERGROUND)
- [ ] `24:93` — Magma Hideout · 2F · 3R (`MagmaHideout_2F_3R`; UNDERGROUND)
- [ ] `24:94` — Mirage Tower · 1F (`MirageTower_1F`; UNDERGROUND)
- [ ] `24:95` — Mirage Tower · 2F (`MirageTower_2F`; UNDERGROUND)
- [ ] `24:96` — Mirage Tower · 3F (`MirageTower_3F`; UNDERGROUND)
- [ ] `24:97` — Mirage Tower · 4F (`MirageTower_4F`; UNDERGROUND)
- [ ] `24:98` — Desert Underpass (`DesertUnderpass`; UNDERGROUND)
- [ ] `24:99` — Artisan Cave · B1F (`ArtisanCave_B1F`; UNDERGROUND)
- [ ] `24:100` — Artisan Cave · 1F (`ArtisanCave_1F`; UNDERGROUND)
- [ ] `24:102` — Marine Cave · Entrance (`MarineCave_Entrance`; UNDERGROUND)
- [ ] `24:103` — Marine Cave · End (`MarineCave_End`; UNDERGROUND)
- [ ] `24:104` — Terra Cave · Entrance (`TerraCave_Entrance`; UNDERGROUND)
- [ ] `24:105` — Terra Cave · End (`TerraCave_End`; UNDERGROUND)
- [ ] `24:106` — Altering Cave (`AlteringCave`; UNDERGROUND)
- [ ] `24:107` — Meteor Falls · Stevens Cave (`MeteorFalls_StevensCave`; UNDERGROUND)

### Zona Safari (7 mappe)

- [ ] `26:0` — Safari Zone · Northwest (`SafariZone_Northwest`; ROUTE)
- [ ] `26:1` — Safari Zone · North (`SafariZone_North`; ROUTE)
- [ ] `26:2` — Safari Zone · Southwest (`SafariZone_Southwest`; ROUTE)
- [ ] `26:3` — Safari Zone · South (`SafariZone_South`; ROUTE)
- [ ] `26:11` — Safari Zone · Rest House (`SafariZone_RestHouse`; INDOOR)
- [ ] `26:12` — Safari Zone · Northeast (`SafariZone_Northeast`; ROUTE)
- [ ] `26:13` — Safari Zone · Southeast (`SafariZone_Southeast`; ROUTE)

### Parco Lotta (47 mappe)

- [ ] `26:4` — Battle Frontier · Outside West (`BattleFrontier_OutsideWest`; ROUTE)
- [ ] `26:5` — Battle Frontier · Battle Tower Lobby (`BattleFrontier_BattleTowerLobby`; INDOOR)
- [ ] `26:6` — Battle Frontier · Battle Tower Elevator (`BattleFrontier_BattleTowerElevator`; INDOOR)
- [ ] `26:7` — Battle Frontier · Battle Tower Corridor (`BattleFrontier_BattleTowerCorridor`; INDOOR)
- [ ] `26:8` — Battle Frontier · Battle Tower Battle Room (`BattleFrontier_BattleTowerBattleRoom`; INDOOR)
- [ ] `26:14` — Battle Frontier · Outside East (`BattleFrontier_OutsideEast`; ROUTE)
- [ ] `26:15` — Battle Frontier · Battle Tower Multi Partner Room (`BattleFrontier_BattleTowerMultiPartnerRoom`; INDOOR)
- [ ] `26:16` — Battle Frontier · Battle Tower Multi Corridor (`BattleFrontier_BattleTowerMultiCorridor`; INDOOR)
- [ ] `26:17` — Battle Frontier · Battle Tower Multi Battle Room (`BattleFrontier_BattleTowerMultiBattleRoom`; INDOOR)
- [ ] `26:18` — Battle Frontier · Battle Dome Lobby (`BattleFrontier_BattleDomeLobby`; INDOOR)
- [ ] `26:19` — Battle Frontier · Battle Dome Corridor (`BattleFrontier_BattleDomeCorridor`; INDOOR)
- [ ] `26:20` — Battle Frontier · Battle Dome Pre Battle Room (`BattleFrontier_BattleDomePreBattleRoom`; INDOOR)
- [ ] `26:21` — Battle Frontier · Battle Dome Battle Room (`BattleFrontier_BattleDomeBattleRoom`; INDOOR)
- [ ] `26:22` — Battle Frontier · Battle Palace Lobby (`BattleFrontier_BattlePalaceLobby`; INDOOR)
- [ ] `26:23` — Battle Frontier · Battle Palace Corridor (`BattleFrontier_BattlePalaceCorridor`; INDOOR)
- [ ] `26:24` — Battle Frontier · Battle Palace Battle Room (`BattleFrontier_BattlePalaceBattleRoom`; INDOOR)
- [ ] `26:25` — Battle Frontier · Battle Pyramid Lobby (`BattleFrontier_BattlePyramidLobby`; INDOOR)
- [ ] `26:26` — Battle Frontier · Battle Pyramid Floor (`BattleFrontier_BattlePyramidFloor`; INDOOR)
- [ ] `26:27` — Battle Frontier · Battle Pyramid Top (`BattleFrontier_BattlePyramidTop`; INDOOR)
- [ ] `26:28` — Battle Frontier · Battle Arena Lobby (`BattleFrontier_BattleArenaLobby`; INDOOR)
- [ ] `26:29` — Battle Frontier · Battle Arena Corridor (`BattleFrontier_BattleArenaCorridor`; INDOOR)
- [ ] `26:30` — Battle Frontier · Battle Arena Battle Room (`BattleFrontier_BattleArenaBattleRoom`; INDOOR)
- [ ] `26:31` — Battle Frontier · Battle Factory Lobby (`BattleFrontier_BattleFactoryLobby`; INDOOR)
- [ ] `26:32` — Battle Frontier · Battle Factory Pre Battle Room (`BattleFrontier_BattleFactoryPreBattleRoom`; INDOOR)
- [ ] `26:33` — Battle Frontier · Battle Factory Battle Room (`BattleFrontier_BattleFactoryBattleRoom`; INDOOR)
- [ ] `26:34` — Battle Frontier · Battle Pike Lobby (`BattleFrontier_BattlePikeLobby`; INDOOR)
- [ ] `26:35` — Battle Frontier · Battle Pike Corridor (`BattleFrontier_BattlePikeCorridor`; INDOOR)
- [ ] `26:36` — Battle Frontier · Battle Pike Three Path Room (`BattleFrontier_BattlePikeThreePathRoom`; INDOOR)
- [ ] `26:37` — Battle Frontier · Battle Pike Room Normal (`BattleFrontier_BattlePikeRoomNormal`; INDOOR)
- [ ] `26:38` — Battle Frontier · Battle Pike Room Final (`BattleFrontier_BattlePikeRoomFinal`; INDOOR)
- [ ] `26:39` — Battle Frontier · Battle Pike Room Wild Mons (`BattleFrontier_BattlePikeRoomWildMons`; INDOOR)
- [ ] `26:40` — Battle Frontier · Ranking Hall (`BattleFrontier_RankingHall`; INDOOR)
- [ ] `26:41` — Battle Frontier · Lounge1 (`BattleFrontier_Lounge1`; INDOOR)
- [ ] `26:42` — Battle Frontier · Exchange Service Corner (`BattleFrontier_ExchangeServiceCorner`; INDOOR)
- [ ] `26:43` — Battle Frontier · Lounge2 (`BattleFrontier_Lounge2`; INDOOR)
- [ ] `26:44` — Battle Frontier · Lounge3 (`BattleFrontier_Lounge3`; INDOOR)
- [ ] `26:45` — Battle Frontier · Lounge4 (`BattleFrontier_Lounge4`; INDOOR)
- [ ] `26:46` — Battle Frontier · Scotts House (`BattleFrontier_ScottsHouse`; INDOOR)
- [ ] `26:47` — Battle Frontier · Lounge5 (`BattleFrontier_Lounge5`; INDOOR)
- [ ] `26:48` — Battle Frontier · Lounge6 (`BattleFrontier_Lounge6`; INDOOR)
- [ ] `26:49` — Battle Frontier · Lounge7 (`BattleFrontier_Lounge7`; INDOOR)
- [ ] `26:50` — Battle Frontier · Reception Gate (`BattleFrontier_ReceptionGate`; INDOOR)
- [ ] `26:51` — Battle Frontier · Lounge8 (`BattleFrontier_Lounge8`; INDOOR)
- [ ] `26:52` — Battle Frontier · Lounge9 (`BattleFrontier_Lounge9`; INDOOR)
- [ ] `26:53` — Battle Frontier · Pokemon Center · 1F (`BattleFrontier_PokemonCenter_1F`; INDOOR)
- [ ] `26:54` — Battle Frontier · Pokemon Center · 2F (`BattleFrontier_PokemonCenter_2F`; INDOOR)
- [ ] `26:55` — Battle Frontier · Mart (`BattleFrontier_Mart`; INDOOR)

### Basi segrete (24 mappe)

- [ ] `25:0` — Secret Base · Red Cave1 (`SecretBase_RedCave1`; SECRET_BASE)
- [ ] `25:1` — Secret Base · Brown Cave1 (`SecretBase_BrownCave1`; SECRET_BASE)
- [ ] `25:2` — Secret Base · Blue Cave1 (`SecretBase_BlueCave1`; SECRET_BASE)
- [ ] `25:3` — Secret Base · Yellow Cave1 (`SecretBase_YellowCave1`; SECRET_BASE)
- [ ] `25:4` — Secret Base · Tree1 (`SecretBase_Tree1`; SECRET_BASE)
- [ ] `25:5` — Secret Base · Shrub1 (`SecretBase_Shrub1`; SECRET_BASE)
- [ ] `25:6` — Secret Base · Red Cave2 (`SecretBase_RedCave2`; SECRET_BASE)
- [ ] `25:7` — Secret Base · Brown Cave2 (`SecretBase_BrownCave2`; SECRET_BASE)
- [ ] `25:8` — Secret Base · Blue Cave2 (`SecretBase_BlueCave2`; SECRET_BASE)
- [ ] `25:9` — Secret Base · Yellow Cave2 (`SecretBase_YellowCave2`; SECRET_BASE)
- [ ] `25:10` — Secret Base · Tree2 (`SecretBase_Tree2`; SECRET_BASE)
- [ ] `25:11` — Secret Base · Shrub2 (`SecretBase_Shrub2`; SECRET_BASE)
- [ ] `25:12` — Secret Base · Red Cave3 (`SecretBase_RedCave3`; SECRET_BASE)
- [ ] `25:13` — Secret Base · Brown Cave3 (`SecretBase_BrownCave3`; SECRET_BASE)
- [ ] `25:14` — Secret Base · Blue Cave3 (`SecretBase_BlueCave3`; SECRET_BASE)
- [ ] `25:15` — Secret Base · Yellow Cave3 (`SecretBase_YellowCave3`; SECRET_BASE)
- [ ] `25:16` — Secret Base · Tree3 (`SecretBase_Tree3`; SECRET_BASE)
- [ ] `25:17` — Secret Base · Shrub3 (`SecretBase_Shrub3`; SECRET_BASE)
- [ ] `25:18` — Secret Base · Red Cave4 (`SecretBase_RedCave4`; SECRET_BASE)
- [ ] `25:19` — Secret Base · Brown Cave4 (`SecretBase_BrownCave4`; SECRET_BASE)
- [ ] `25:20` — Secret Base · Blue Cave4 (`SecretBase_BlueCave4`; SECRET_BASE)
- [ ] `25:21` — Secret Base · Yellow Cave4 (`SecretBase_YellowCave4`; SECRET_BASE)
- [ ] `25:22` — Secret Base · Tree4 (`SecretBase_Tree4`; SECRET_BASE)
- [ ] `25:23` — Secret Base · Shrub4 (`SecretBase_Shrub4`; SECRET_BASE)

### Altre mappe (eventi, navi, passaggi e interni) (67 mappe)

- [ ] `19:1` — Mt Chimney · Cable Car Station (`MtChimney_CableCarStation`; INDOOR)
- [ ] `25:24` — Battle Colosseum · 2P (`BattleColosseum_2P`; INDOOR)
- [ ] `25:25` — Trade Center (`TradeCenter`; INDOOR)
- [ ] `25:26` — Record Corner (`RecordCorner`; INDOOR)
- [ ] `25:27` — Battle Colosseum · 4P (`BattleColosseum_4P`; INDOOR)
- [ ] `25:28` — Contest Hall (`ContestHall`; INDOOR)
- [ ] `25:35` — Contest Hall Beauty (`ContestHallBeauty`; INDOOR)
- [ ] `25:36` — Contest Hall Tough (`ContestHallTough`; INDOOR)
- [ ] `25:37` — Contest Hall Cool (`ContestHallCool`; INDOOR)
- [ ] `25:38` — Contest Hall Smart (`ContestHallSmart`; INDOOR)
- [ ] `25:39` — Contest Hall Cute (`ContestHallCute`; INDOOR)
- [ ] `25:40` — Inside Of Truck (`InsideOfTruck`; INDOOR)
- [ ] `25:41` — SSTidal Corridor (`SSTidalCorridor`; INDOOR)
- [ ] `25:42` — SSTidal Lower Deck (`SSTidalLowerDeck`; INDOOR)
- [ ] `25:43` — SSTidal Rooms (`SSTidalRooms`; INDOOR)
- [ ] `25:44` — Battle Pyramid Square01 (`BattlePyramidSquare01`; INDOOR)
- [ ] `25:45` — Battle Pyramid Square02 (`BattlePyramidSquare02`; INDOOR)
- [ ] `25:46` — Battle Pyramid Square03 (`BattlePyramidSquare03`; INDOOR)
- [ ] `25:47` — Battle Pyramid Square04 (`BattlePyramidSquare04`; INDOOR)
- [ ] `25:48` — Battle Pyramid Square05 (`BattlePyramidSquare05`; INDOOR)
- [ ] `25:49` — Battle Pyramid Square06 (`BattlePyramidSquare06`; INDOOR)
- [ ] `25:50` — Battle Pyramid Square07 (`BattlePyramidSquare07`; INDOOR)
- [ ] `25:51` — Battle Pyramid Square08 (`BattlePyramidSquare08`; INDOOR)
- [ ] `25:52` — Battle Pyramid Square09 (`BattlePyramidSquare09`; INDOOR)
- [ ] `25:53` — Battle Pyramid Square10 (`BattlePyramidSquare10`; INDOOR)
- [ ] `25:54` — Battle Pyramid Square11 (`BattlePyramidSquare11`; INDOOR)
- [ ] `25:55` — Battle Pyramid Square12 (`BattlePyramidSquare12`; INDOOR)
- [ ] `25:56` — Battle Pyramid Square13 (`BattlePyramidSquare13`; INDOOR)
- [ ] `25:57` — Battle Pyramid Square14 (`BattlePyramidSquare14`; INDOOR)
- [ ] `25:58` — Battle Pyramid Square15 (`BattlePyramidSquare15`; INDOOR)
- [ ] `25:59` — Battle Pyramid Square16 (`BattlePyramidSquare16`; INDOOR)
- [ ] `25:60` — Union Room (`UnionRoom`; INDOOR)
- [ ] `26:9` — Southern Island · Exterior (`SouthernIsland_Exterior`; ROUTE)
- [ ] `26:10` — Southern Island · Interior (`SouthernIsland_Interior`; ROUTE)
- [ ] `26:56` — Faraway Island · Entrance (`FarawayIsland_Entrance`; INDOOR)
- [ ] `26:57` — Faraway Island · Interior (`FarawayIsland_Interior`; INDOOR)
- [ ] `26:58` — Birth Island · Exterior (`BirthIsland_Exterior`; INDOOR)
- [ ] `26:59` — Birth Island · Harbor (`BirthIsland_Harbor`; INDOOR)
- [ ] `26:60` — Trainer Hill · Entrance (`TrainerHill_Entrance`; INDOOR)
- [ ] `26:61` — Trainer Hill · 1F (`TrainerHill_1F`; INDOOR)
- [ ] `26:62` — Trainer Hill · 2F (`TrainerHill_2F`; INDOOR)
- [ ] `26:63` — Trainer Hill · 3F (`TrainerHill_3F`; INDOOR)
- [ ] `26:64` — Trainer Hill · 4F (`TrainerHill_4F`; INDOOR)
- [ ] `26:65` — Trainer Hill · Roof (`TrainerHill_Roof`; INDOOR)
- [ ] `26:66` — Navel Rock · Exterior (`NavelRock_Exterior`; INDOOR)
- [ ] `26:67` — Navel Rock · Harbor (`NavelRock_Harbor`; INDOOR)
- [ ] `26:68` — Navel Rock · Entrance (`NavelRock_Entrance`; UNDERGROUND)
- [ ] `26:69` — Navel Rock · B1F (`NavelRock_B1F`; UNDERGROUND)
- [ ] `26:70` — Navel Rock · Fork (`NavelRock_Fork`; UNDERGROUND)
- [ ] `26:71` — Navel Rock · Up1 (`NavelRock_Up1`; UNDERGROUND)
- [ ] `26:72` — Navel Rock · Up2 (`NavelRock_Up2`; UNDERGROUND)
- [ ] `26:73` — Navel Rock · Up3 (`NavelRock_Up3`; UNDERGROUND)
- [ ] `26:74` — Navel Rock · Up4 (`NavelRock_Up4`; UNDERGROUND)
- [ ] `26:75` — Navel Rock · Top (`NavelRock_Top`; UNDERGROUND)
- [ ] `26:76` — Navel Rock · Down01 (`NavelRock_Down01`; UNDERGROUND)
- [ ] `26:77` — Navel Rock · Down02 (`NavelRock_Down02`; UNDERGROUND)
- [ ] `26:78` — Navel Rock · Down03 (`NavelRock_Down03`; UNDERGROUND)
- [ ] `26:79` — Navel Rock · Down04 (`NavelRock_Down04`; UNDERGROUND)
- [ ] `26:80` — Navel Rock · Down05 (`NavelRock_Down05`; UNDERGROUND)
- [ ] `26:81` — Navel Rock · Down06 (`NavelRock_Down06`; UNDERGROUND)
- [ ] `26:82` — Navel Rock · Down07 (`NavelRock_Down07`; UNDERGROUND)
- [ ] `26:83` — Navel Rock · Down08 (`NavelRock_Down08`; UNDERGROUND)
- [ ] `26:84` — Navel Rock · Down09 (`NavelRock_Down09`; UNDERGROUND)
- [ ] `26:85` — Navel Rock · Down10 (`NavelRock_Down10`; UNDERGROUND)
- [ ] `26:86` — Navel Rock · Down11 (`NavelRock_Down11`; UNDERGROUND)
- [ ] `26:87` — Navel Rock · Bottom (`NavelRock_Bottom`; UNDERGROUND)
- [ ] `26:88` — Trainer Hill · Elevator (`TrainerHill_Elevator`; INDOOR)

### Prototipi e mappe non utilizzate (0 mappe)


### Mappe ROM non utilizzate / prototipi (accesso gameplay non attestato; 15 mappe)

Queste voci esistono nel dump italiano ma non vanno confuse con porte o ambienti visitabili nella partita; restano nella checklist per completezza del catalogo.

- [ ] `27:0` — Prototype (`Route104_Prototype`; ROUTE)
- [ ] `27:1` — Prototype Pretty Petal Flower Shop (`Route104_PrototypePrettyPetalFlowerShop`; INDOOR)
- [ ] `13:8` — Unused Mart (`LilycoveCity_UnusedMart`; INDOOR)
- [ ] `24:39` — Cave Of Origin · Unused Ruby Sapphire Map1 (`CaveOfOrigin_UnusedRubySapphireMap1`; UNDERGROUND)
- [ ] `24:40` — Cave Of Origin · Unused Ruby Sapphire Map2 (`CaveOfOrigin_UnusedRubySapphireMap2`; UNDERGROUND)
- [ ] `24:41` — Cave Of Origin · Unused Ruby Sapphire Map3 (`CaveOfOrigin_UnusedRubySapphireMap3`; UNDERGROUND)
- [ ] `24:74` — Aqua Hideout · Unused Ruby Map1 (`AquaHideout_UnusedRubyMap1`; UNDERGROUND)
- [ ] `24:75` — Aqua Hideout · Unused Ruby Map2 (`AquaHideout_UnusedRubyMap2`; UNDERGROUND)
- [ ] `24:76` — Aqua Hideout · Unused Ruby Map3 (`AquaHideout_UnusedRubyMap3`; UNDERGROUND)
- [ ] `25:29` — Unused Contest Hall1 (`UnusedContestHall1`; INDOOR)
- [ ] `25:30` — Unused Contest Hall2 (`UnusedContestHall2`; INDOOR)
- [ ] `25:31` — Unused Contest Hall3 (`UnusedContestHall3`; INDOOR)
- [ ] `25:32` — Unused Contest Hall4 (`UnusedContestHall4`; INDOOR)
- [ ] `25:33` — Unused Contest Hall5 (`UnusedContestHall5`; INDOOR)
- [ ] `25:34` — Unused Contest Hall6 (`UnusedContestHall6`; INDOOR)

---

**Verifica di completezza generazione documento:** 518 voci ROM univoche su 518. Questa checklist è stata generata dal catalogo tecnico con intestazioni basate sulle località Bulbapedia; le pagine wiki non attestano ogni singolo piano o evento di gioco. Per uno scenario bloccato, non barrare il check finché non si completa la visita nel gioco; annotare `BLOCKED` e riprendere dal relativo ID.
