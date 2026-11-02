# QA sul campo — Albanova da partita avanzata, 2 novembre 2026

> **Nota successiva (2 novembre 2026):** i numeri di immagini seguenti sono acquisizioni STORICHE. Dopo il filtro dei bordi geometrici rimangono **62 coppie (124 PNG)** in GitHub, con tracciati completi invariati. [Rapporto aggiornato](QA_FIELD_PERIMETER_CLEANUP_2026_11_02.md).

## Risultato e limiti

**227 spostamenti effettivi / 454 PNG nuovi / 6 mappe visitate / 0 perimetri dichiarati completi.**

| MapHeader | Area | Tracciati verificati |
|---|---|---:|
| `0:9` | Albanova esterno | **145** |
| `1:0` | Casa protagonista PT | **6** |
| `1:1` | Casa protagonista P1 | **20** |
| `1:2` | Casa rivale PT | **6** |
| `1:3` | Casa rivale P1 | **25** |
| `1:4` | Laboratorio Pokémon | **25** |

**Attenzione ai ritorni sullo stesso tile:** i 227 sono *spostamenti*, non 227 celle distinte. Le coordinate distinte rilevate sono: esterno `0:9` **97**, casa protagonista PT **6**, P1 **19**, casa rivale PT **6**, P1 **25**, laboratorio **19** (totale 172 celle distinte nelle rispettive mappe). Un ritorno sulla stessa cella produce correttamente una nuova coppia fotografica.

**La checklist `docs/OSSERVAZIONI_SUL_CAMPO_CHECKLIST.md` rimane 0/518.** Il fatto che una stanza sia stata raggiunta e che ci siano screenshot per singoli spostamenti non dimostra di aver registrato tutto il perimetro accessibile di quella stanza.

### Preparazione del salvataggio

- Input: salvataggio avanzato personale estratto dallo snapshot `.st2.gz`, Flash128 da 131.072 byte, due generazioni complete di sezioni con checksum validi.
- La squadra originale di **3** Pokémon copriva **Volo e Surf**. Sono stati estratti dal PC altri **3** Pokémon che avevano già nelle proprie mosse le MN mancanti. La squadra della **copia di ricerca** risultante contiene 6 Pokémon con **Taglio, Volo, Surf, Forza, Flash, Spaccaroccia, Cascata, Sub**.
- Le statistiche operative aggiunte per il trasferimento dei 3 Pokémon dalla struttura PC alla struttura Party sono **segnaposto di test**, non un ripristino certificato della statistica originale; evitare usarle per validare battaglie.
- Nessun cambiamento alla ROM, agli eventi narrativi, alle collisioni o agli script. Originale avanzato immutato.
- Il gioco ha eseguito **Volo dal Parco Lotta ad Albanova**, con mappa `0:9` in runtime.

### Meccanismo di verifica dei singoli passi

- mGBA **0.10.5** con ROM BPEI originale identificata da SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`.
- Caricamento `.sav` in una *VFile* temporanea senza sovrascrivere l'input privato.
- Hook di ricerca per lettura del **blocco attivo delle coordinate in EWRAM**; per ogni cambiamento di posizione autentico, registra `(gruppo,numero,x,y,frame)` dalla stessa emulazione.
- Per ogni passo confermato produce **due screenshot dalla medesima texture**: (a) framebuffer originale del core mGBA centralizzato, `240×160`, (b) output HD `960×640`, insieme a digest SHA-256, `tracciato.csv` e `manifest.json`.
- Un potenziale falso positivo è stato rilevato **durante il cambio piano**: nei frame transitori, la struttura `SaveBlock1` poteva ancora avere il vecchio identificatore mappa; esclusa quella riga. Non dichiarare impeccabile il rivelatore su tutti i 518 ambienti finché non si verificano tutti i warp.
- **Le 454 immagini non sono il risultato di un doppio avvio stock/HD indipendente sincronizzato**. La versione originale è il vero centro mGBA durante la medesima esecuzione: garantisce l'identità temporale delle coppie, ma non la parità indipendente né la correttezza dei bordi periferici.
- L'input di script è utilizzato per controllare il movimento fisico reale del personaggio, senza teletrasporto, noclip o scrittura di posizione RAM.

### Tracce esplorate

1. Albanova esterno: spostamenti su margini `x=0`, `x=19`, `y=4`, `y=19`; perimetro rettangolare parziale con rientri; transizione fisica nord verso `0:16` Percorso 101 osservata, ma non cartografata lungo il suo perimetro.
2. Casa protagonista `1:0` e `1:1`: accesso via porta, scala e movimenti autentici.
3. Casa rivale `1:2` e `1:3`: accesso via porta, scala e movimenti autentici.
4. Laboratorio Birch `1:4`: porta d'ingresso e movimenti tra ingresso e lati della stanza.

### Archivio privato e checkpoint

- Archivio di ricerca **`Hoenn_Osservazioni_Albanova_Salvataggio_Avanzato.zip`**, disponibile nella Libreria privata **`Emerald HD/`**, contiene **227 nuove coppie step_NNNNN.png** e alcuni PNG storici delle ricognizioni precedenti, per un totale di 524 PNG nel pacchetto. Non confondere 524 PNG con 262 nuovi passi: le **coppie nuove sono 227**.
- Struttura GitHub effettiva per mappa: `osservazioni sul campo/albanova/<map-id>/{originale,hd}/step_NNNNN.png`, `tracciato.csv`, `manifest.json`, `README.md`. **145+6+20+6+25+25 = 227** immagini in ciascun formato; ogni cartella si può aprire dalla pagina GitHub della repository privata.
- Checkpoint privato nativo mGBA: `Emerald HD/Albanova_Checkpoint_12900.rawstate`, 397.312 byte, per tornare direttamente ad Albanova senza ripetere Volo. Si può ripristinare con il prototipo `mgba_sdl_world --load-state`. Non va versionato in Git.
- **454 screenshot PNG sono ora effettivamente presenti e tracciati nella repository GitHub privata**, su esplicita richiesta del proprietario (commit `32c34ab0b18a81a3a720e9ee527eff673c8ae73f`). **Non** sono committati ROM commerciale, chiave, salvataggio e checkpoint. La copia integrale degli screenshot resta anche nella Libreria privata.

### Stato e prossima azione verificabile

**Ancora da fare prima di spuntare Albanova:** mappare in modo esaustivo il margine accessibile e le collisioni sui 6 layout, produrre immagini anche per i passi mancanti, segnalare le celle del bordo che non sono fisicamente raggiungibili, testare il centro 240×160 in confronto ad una seconda esecuzione mGBA con identico stato/frame e risolvere differenze periferiche. Solo dopo si potrà marcare `[x]` un singolo ambiente. Poi il piano prevede il `0:16` Percorso 101.

Documenti di appoggio: [registro Albanova](../osservazioni%20sul%20campo/albanova/README.md); [checklist globale](OSSERVAZIONI_SUL_CAMPO_CHECKLIST.md); [registro storico primo avvio](QA_FIELD_ALBANOVA_INITIAL_2026_11_02.md); [Bulbapedia — Littleroot Town](https://bulbapedia.bulbagarden.net/wiki/Littleroot_Town); [pret/pokeemerald fieldmap](https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c).
