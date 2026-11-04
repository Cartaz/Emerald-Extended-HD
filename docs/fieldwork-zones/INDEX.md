# Sopralluoghi Hoenn — 20 microzone, 518 mappe assegnate

**Ownership completa dell'inventario ROM (non completamento dei sopralluoghi).** Data: 4 novembre 2026. Suddivisione per località, connessioni e strutture speciali; alcuni casi sono eventi, prototipi, link o mappe non raggiungibili. I numeri sono **mappe ROM**, non ambienti già perimetrati.

**Prima di incaricare un agente:** [AGENTS.md](../../AGENTS.md) → [avvio ROM cifrata](../ROM_BOOTSTRAP_BPEI.md) → [protocollo comune](PROTOCOLLO.md) → prompt `Zxx.md`. Il [coordinatore GitHub Actions](../HOENN_20_JOB_COORDINATOR.md) prepara 20 job indipendenti con report e artifact separati. **Questo non equivale a 20 ricognizioni eseguite**: senza partenza autentica ciascun agente deve bloccare la visita e segnalarla.

| Zona e prompt per l'agente | Ambito | Mappe |
|---|---|---:|
| [Z01](Z01.md) | Albanova, Solarosa e percorsi 101–103 | 15 |
| [Z02](Z02.md) | Petalipoli, Bosco Petalo e percorso 104 | 12 |
| [Z03](Z03.md) | Ferrugipoli, percorsi 115–116 e Cascata Meteora | 27 |
| [Z04](Z04.md) | Bluruvia, mare occidentale 105–108 e Nave Abbandonata | 29 |
| [Z05](Z05.md) | Porto Selcepoli, percorsi 109–110 e Casa degli Inganni | 31 |
| [Z06](Z06.md) | Ciclamipoli, Mentania, percorsi 111 e 117–118 | 27 |
| [Z07](Z07.md) | Brunifoglia, percorsi 113–114, deserto e Torre Miraggio | 21 |
| [Z08](Z08.md) | Cuordilava, percorso 112, Monte Camino e Rifugio Magma | 22 |
| [Z09](Z09.md) | Forestopoli, percorsi 119–120 e Istituto Meteo | 17 |
| [Z10](Z10.md) | Zona Safari, percorsi 121–123 e Monte Pira | 20 |
| [Z11](Z11.md) | Porto Alghepoli e rifugio del Team Idro | 30 |
| [Z12](Z12.md) | Verdeazzupoli, percorsi 124–125 e Grotta Ondosa | 26 |
| [Z13](Z13.md) | Ceneride, percorso 126 e Grotta dei Tempi | 25 |
| [Z14](Z14.md) | Percorsi 127–129, Grotta dei Fondali e Grotta Marina | 20 |
| [Z15](Z15.md) | Iridopoli, Via Vittoria e Lega Pokémon | 19 |
| [Z16](Z16.md) | Orocea, percorsi 130–134, Torre dei Cieli e camere antiche | 27 |
| [Z17](Z17.md) | Isole evento, Monte Cordone e grotte speciali | 31 |
| [Z18](Z18.md) | Parco Lotta ovest: Torre, Cupola, Palazzo, Piramide e Arena | 37 |
| [Z19](Z19.md) | Parco Lotta est, Collina Allenatori e Grotta Artistica | 35 |
| [Z20](Z20.md) | Basi Segrete, multiplayer, gare e mappe prototipo | 47 |
| **Totale** | **Copertura esatta, senza duplicazioni** | **518** |

- [manifest.json](manifest.json): inventario machine-readable con mappe `g:n`, nome tecnico, tipologia e zona responsabile.
- [test_fieldwork_zone_partition.py](../../tests/test_fieldwork_zone_partition.py): verifica automatica dell'assegnazione 518/518, nomi, ID e presenza in ciascun prompt. Eseguire: `python -m unittest tests.test_fieldwork_zone_partition -v`.
- Il coordinatore dovrà seguire stato e PR separate. L'avanzamento iniziale **non viene alterato** da questa pianificazione; continuano a essere 0/518 mappe certificate.
- Le zone Z17 e Z20 includono luoghi evento/prototipo/link; non richiedere al giocatore un attraversamento impossibile. Usare lo stato `UNUSED_OR_UNREACHABLE_VERIFIED` quando giustificato dalle fonti originali, senza segnare completamento.

## Modello di controllo

Per ogni `Zxx`: 1 agente proprietario, 1 branch `fieldwork/Zxx-...`, 1 spazio di output, 1 PR, `COMPLETE_VERIFIED` solo dopo tutte le prove; il coordinatore valida le 20 PR ed esegue il merge. Transizioni verso mappe di altri agenti sono osservazioni e vengono segnalate al rispettivo proprietario senza modificare i suoi dati.
