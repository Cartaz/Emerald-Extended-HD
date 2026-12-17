# Emerald HD — NPC fermi rimossi dal raggio GBA: test e installazione

17 novembre 2026 — sviluppo locale, target 480×320 / scala proporzionale 6,75× su 4K.

## Risultato e perimetro

**Corretto e installato il caso verificato degli NPC statici prima caricati e poi rimossi dal motore originale per distanza.** Il gioco continua a emulare la ROM italiana BPEI originale senza alterare RAM, core, eventi, input, collisioni o salvataggi. Non vengono creati `ObjectEvent` nel gioco.

Il renderer 480×320 mostra esclusivamente fuori dal centro GBA uno sprite statico che **è stato realmente osservato** nel runtime originale con identità, posizione, frame e palette autenticati, se il motore lo rimuove quando il giocatore esce dal suo raggio di gestione. Un template ROM da solo non autorizza il disegno.

**Non è una soluzione completa per tutti gli NPC mai caricati, per quelli mobili o per stati dinamici non osservati.**

## Diagnosi original-first

Il runtime originale mantiene una finestra di caricamento `ObjectEvent` correlata alla visuale GBA 240×160. Allontanandosi da un NPC, il gioco può deallocare l'evento, anche se le sue coordinate sarebbero ancora incluse nella viewport HD. Il renderer precedente usa `gObjectEvents` e `gSprites` veri, quindi lascia scomparire l'attore.

Riferimenti comportamentali: `pret/pokeemerald/src/event_object_movement.c` (`RemoveObjectEventIfOutsideView`, `UpdateObjectEventOffscreen`, `UpdateObjectEventSpriteVisibility`), `include/global.fieldmap.h`, `src/sprite.c`. L'autorità sperimentale è il replay BPEI indipendente su mGBA stock 0.10.5.

## Design comparato

1. **Generare sprite dai `ObjectEventTemplate` ROM quando non sono caricati**: avrebbe ampia copertura apparente ma non conosce stato script, flag, animazione o cancellazione; potrebbe inventare NPC. Scartato.
2. **Conservare soltanto una testimonianza di sprite già osservato dal core**: meno copertura, ma proprietà e validazioni verificabili. Adottato.

Implementazione in `research/native/hd_npc.h` e chiamante `research/mgba_sdl_world.c`, senza un secondo renderer. La cache è vincolata alla mappa e contiene al più 32 testimonianze, solo per NPC che soddisfano *tutte* queste condizioni:
- evento realmente attivo, univocamente associato al suo `Sprite` e all'esatto template della mappa attiva;
- ROM `kind=0`, `flagId=0`, movimento di orientamento fisso 7/8/9/10 e stesso `movementType` runtime;
- coordinate `ObjectEvent.currentCoords` uguali a quelle originali del template (+7 metatile);
- frame, flip, dimensioni e posa ROM identici alla VRAM OBJ corrente verificata byte per byte, colori dalla vera palette OBJ, posizione mondiale coerente con la camera autenticata;
- almeno due osservazioni stabili consecutive; nessuna ricostruzione da grafiche arbitrarie.

La cache non prevale mai su un oggetto vivo e non disegna nel rettangolo originale 240×160. Viene invalidata quando cambia mappa/scena/camera in modo inatteso, oppure quando l'identità, movimento, coordinate, posa, palette o visibilità live contraddicono la prova precedente. Un NPC assente **entro** il raggio conservativo del gioco originale viene trattato come potenzialmente nascosto da script e non ricompare.

**Correzione emersa in QA:** la prima implementazione invalidava la cache ogni volta che l'ancoraggio schermo/camera non coincideva durante un singolo frame di camminata, cancellando anche attori autenticamente immobili. Ora l'invalidazione dipende dai dati persistenti dell'`ObjectEvent` e dallo sprite corrente; non dalle fluttuazioni provvisorie della posizione sullo schermo.

## Prove autentiche

- **Centro Pokémon di Cuordilava, mappa 4:5:** quattro NPC fissi e non occultati dal template (`graphicsId` 58,35,24,48) confrontati con le quattro corrispondenti pose effettivamente caricate al frame 1700. `frame`, dimensioni e flip dei quattro coincidono con gli asset ROM previsti.
- **Replay BPEI autentico, seed Z08, movimento verso sinistra:** al frame 2300 il giocatore raggiunge x=0; lo stock rimuove localId 2, mentre il riquadro HD contiene ancora le sue coordinate.
- **Confronto binari precedente/nuovo, frame 2300:** 2 → 3 NPC extra rappresentati; 345 → 559 pixel NPC dichiarati dal compositore. **212 pixel RGB realmente differenti**, tutti nel bounding box dello sprite autenticato [409,164,423,183], nessuna altra modifica del frame. Numero di pixel disegnati e differenze RGB non vanno confusi.
- **mGBA stock indipendente contro nuovo HD:** **0 / 38.400** mismatch RGB del centro GBA al frame 2300. Identico esito sulla vecchia build. Confronto in `local-output/npc-next/culling-comparison.json`.
- **180 frame consecutivi** del medesimo percorso, da 2080 a 2259, contro processo stock indipendente: `PASS`, zero frame con differenze del centro nativo, zero frame con camera non registrata. `local-output/npc-next/qa-culling-window/report.json` e video reale del confronto.
- Scene di regressione `cuordilava` frame 1700 e `albanova` frame 7000: entrambe `PASS_SCOPED_ACTUAL_NPCS`, 0/38.400 mismatch del centro, rispettivamente 2 NPC extra / 350 pixel e 1 NPC extra / 218 pixel.
- Suite senza ROM commerciale **196 test su 196 PASS**, inclusi nuovi gate nativi su identità/movimento/flag/posa e cache. `local-output/npc-next/suite-final.log`.
- Build isolata con `-Wall -Wextra -Werror` PASS e `git diff --check` PASS. ROM originale e save Z08 verificati invariati prima/dopo installazione.

## Installazione già effettuata

`EmeraldHD.exe` continua a lanciare `local-build/bin/SmeraldoHD_World_HD.exe`; anche l'alias `local-build/bin/SmeraldoHD_World.exe` è identico. La prima build NPC installata aveva SHA-256 `fbc0be165b914d9b7d46fd72e3efc8e1ca6f033cfb9e90abb8a29a1931fab2c2`; l'hash documenta quel checkpoint storico. **Il binario canonico corrente**, dopo aver aggiunto la diagnostica di provenienza senza modificare i pixel, ha SHA-256:

`c8a34b354e7fde87d2fab7fd028ddcb659039257062a7f4ede4423b44124fa25`

Backup locali: `local-output/npc-next/previous-main-20261117.exe` (prima della cache) e `local-output/npc-next/previous-npc-renderer-before-provenance.exe` (prima della sola diagnostica). Il nuovo controllo di distribuzione è in `local-output/npc-next/provenance-deployment.json`.

Log di distribuzione `local-output/npc-next/deployment.json`. La staging build ha lo stesso hash di quella installata. Nessun push GitHub, nessuna modifica ai salvataggi o ROM, nessun avvio di workflow remoto.

## Limiti non risolti

- NPC **mai caricati** dal GBA in quella sessione: il renderer non conosce presenza, posa o animazioni autentiche e non li genera da template statici.
- NPC che camminano, girano, seguono script, vengono nascosti da eventi, cambiano grafica, sono sovrapposti a meteo/riflessi o dipendono da scene speciali: rimangono fuori da questa cache; necessitano di witness runtime specifici.
- ~~Una rimozione script avvenuta mentre l'attore è già fuori dal raggio GBA può risultare indistinguibile dalla normale rimozione per distanza.~~ **Chiarito il 17 dicembre 2026** ([audit](AUDIT_2026_12_17.md#fase-6)): in pokeemerald `removeobject` su un attore già fuori vista è un no-op e i template con flag non diventano mai witness; l'unico stato persistente rimasto, la copia dei template in SaveBlock1 modificata da `setobjectxyperm`/`setobjectmovementtype`, ora invalida il witness. Verifica solo sintetica per il caso di modifica script; **non dichiarare parità universale**.
- I test non coprono automaticamente tutti i 2.941 template delle 518 mappe, né tutti i perimetri. L'esito positivo è circoscritto a queste scene/replay.

Prossimi controlli necessari per ampliare la copertura senza falsificare il gioco: provenienza flag runtime degli eventi non caricati, meccanismo di rimozione/riattivazione per script, camera/posizione per NPC mobili e animazione oltre il limite GBA, test di attraversamento A↔B con disegno e rimozione esattamente quando verificati.
