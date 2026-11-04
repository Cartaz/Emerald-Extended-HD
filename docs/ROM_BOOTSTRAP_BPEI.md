# Avvio autenticato della ROM cifrata BPEI — istruzioni obbligatorie per nuovi agenti

> **Fonte operativa canonica.** Leggere prima di qualsiasi test con la ROM. Valido per tutte le 20 squadre di sopralluogo. **Non contiene né richiede la chiave.** Ultima verifica del codice repository: 4 novembre 2026.

## Cosa esiste davvero

- Repository privata: `Cartaz/Pokemon-emerald-extended-HD-research`, branch `main`. Verificare che sia privata e che i file attesi esistano; i privilegi del connettore GitHub **non implicano** accesso ai valori dei repository secrets.
- Busta cifrata: `encrypted-data/emerald_bpei_romzip_v1.aesgcm`; ZIP di ROM 16 MiB autenticato AES-256-GCM. Non è un file `.gba` direttamente avviabile; non passarlo a mGBA come se fosse la ROM. Non confonderlo con il salvataggio cifrato in `fieldwork-inbox/secure-session/`.
- Secret preconfigurato **dal proprietario**, `EMERALD_ROM_AES256_KEY_B64`, disponibile ai workflow Actions autorizzati; **mai** recuperarlo, visualizzarlo, stamparlo, riportarlo nelle chat, copiarlo nei prompt, salvarlo o committarlo. Se un job fallisce per secret mancante, registrare solo l'errore, senza fingere di avere accesso.
- Implementazione effettiva: `research/secure_mgba_boot.py` richiama `verified_rom(...)` e trasferisce i byte autenticati a un processo dedicato via **stdin anonimo**. L'involucro viene verificato per SHA-256, header, AES-GCM, BPEI e SHA-1. La ROM in chiaro **non** va scritta in working tree, artifact o log.
- Impronta della ROM attesa: `BPEI`, SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. mGBA upstream vincolato a tag `0.10.5`, non una release casuale.

## Sequenza affidabile per una chat nuova (GitHub Actions, senza ROM locale)

1. Leggere `AGENTS.md`, questo documento e `.github/workflows/secure-mgba-boot.yml`. Verificare `encrypted-data/emerald_bpei_romzip_v1.aesgcm`, il progetto privato e il commit/branch selezionato. Non tentare download esterni della ROM.
2. In **Actions → Smeraldo HD encrypted BPEI verification → Run workflow**, scegliere `main`. Workflow `secure-rom-audit.yml` controlla che la decifratura e l'inventario statico siano validi; **non** dimostra l'avvio emulato.
3. In **Actions → Smeraldo HD headless mGBA BPEI boot → Run workflow**, scegliere `main`. Workflow `secure-mgba-boot.yml` compila mGBA 0.10.5, usa lo stesso secret solo come env del passo protetto, invia la ROM via stdin e verifica 420 frame GBA. Controllare `success` e l'artifact **solo metadati** `bpei-headless-mgba-boot-metadata`. Un job verde equivale a boot di base, **non** a sopralluogo o HD completo.
4. Per la camminata reale esiste `.github/workflows/private-fieldwork-explore.yml`. Compila `build/mgba_sdl_world`, `build/mgba_local_scout` e `build/libfieldwork_observer.so`, usa `research/private_fieldwork_ci.py`, un salvataggio sigillato tramite `research/private_fieldwork_transport.py` e tracciati di input. **Attualmente questo workflow è vincolato ad Albanova/Percorso 101** (target `0:16`, percorsi/counter/report hard-coded): **NON avviarlo per altre zone come se fosse generalizzato.**
5. Prima del sopralluogo su una zona diversa, realizzare e validare **una sola volta** un runner parametrico e isolato per zona, con input `zone_id`, allowlist derivata da `docs/fieldwork-zones/manifest.json`, script/replay dedicato, salvataggio autorizzato, output dedicati, confronti original/HD e pubblicazione su un **branch dell'agente**. Rimuovere gli assert specifici del 101 soltanto sostituendoli con controlli equivalenti, mai disabilitando la verifica. Il coordinatore approva la base condivisa prima dei 20 run.
6. Ogni agente parte soltanto dal proprio branch: `fieldwork/Zxx-<slug>`. Mai far scrivere 20 job al medesimo `main`; niente path `docs/QA_NEW_PRIVATE_FIELDWORK_2026_11_02.json` comune. Creare `docs/fieldwork-results/Zxx/` e `osservazioni sul campo/zone-Zxx/<g>-<n>/` **solo** con materiale effettivamente osservato; senza catture, usare report metadata-only. PR separata; integrazione dopo QA.

## Esecuzione locale solo con ambiente autorizzato

- Per l'avvio **con payload cifrato**, riutilizzare il percorso `verified_rom()` del codice esistente e l'emulatore di ricerca che accetta ROM tramite stdin; isolare la chiave nell'env, non nella riga di comando. Gli eseguibili SDL upstream standard non sono necessariamente compatibili con il caricamento via stdin.
- `research/run_private_exploration.py --rom ...` richiede un **file ROM già in chiaro o uno ZIP locale**: **non** è la procedura corretta per il file `.aesgcm`. Non decrittare su disco per aggirare l'assenza della modalità cifrata.
- Le dipendenze per il percorso CI esistente sono Python 3.12, `cryptography==46.0.4`, Pillow, CMake/GCC/Ninja/SDL2/zlib e mGBA 0.10.5. Copiare dalle workflow versionate i comandi di build, anziché inventare flag o indirizzi RAM.
- Il salvataggio sigillato `fieldwork-inbox/secure-session/transported_save.enc.b64` e la coppia di chiavi di trasporto sono **distinti** dalla ROM. L'avvio puro funziona senza partita avanzata; la ricognizione richiede il salvataggio autentico valido, trattato come privato e non manipolato. Preferire la copia di ricerca già autorizzata.

## Diagnosi per errori ricorrenti (fail closed)

| Sintomo | Verifica e azione |
|---|---|
| Secret mancante | Verificare che Actions riceva `EMERALD_ROM_AES256_KEY_B64`; non tentare di leggere il valore dalle API e non chiedere al nuovo agente di inventarlo. |
| File non trovato | Controllare esattamente `encrypted-data/emerald_bpei_romzip_v1.aesgcm` e il branch del job; **non** è `fieldwork-inbox/...`. |
| Hash, AES-GCM o BPEI errati | Arrestare il test: non ignorare controllo del payload, ROM o tag, non sostituire ROM con una variante. |
| mGBA non compila | Riprodurre build/commit del workflow `secure-mgba-boot.yml`, tag `0.10.5`, lib condivisa e `LD_LIBRARY_PATH`; non sostituire con mGBA installato casualmente. |
| Il probe parte ma il personaggio non cammina | Boot e sopralluogo sono flussi distinti; controllare il salvataggio cifrato e gli input, i warp, le RAM pointer e gli osservatori; mai considerare un frame statico un movimento. |
| Screenshot in più o assenti | Validare manifesto/PNG/hash; foto solo per frontiere ammissibili e coordinate raggiunte. Non ricostruirle con il renderer statico. |
| Run stock non coincide | Segnalare `MISMATCH` o `UNVERIFIED`, preservare tracce, impedire la marcatura `complete`. |

## Prova minima prima di dichiarare l'ambiente pronto

- Workflow statico o boot reale con **risultato osservabile** e commit preciso; pass `secure-mgba-boot` attesta 420 frame nel core originale, non la parità HD.
- Per il sopralluogo: cambio di posizione/mappa confermato nel processo **originale BPEI**; origine e dimensioni 240×160, HD 960×640 e crop pixel-perfect; audit di collisioni/warp; replay stock indipendente a stato/frame identico.
- Per ogni pixel oltre l'originale: fonte originale verificata oppure `UNKNOWN_BLACK`; mai inventare elementi fuori schermo.
- Se il percorso di avvio non funziona, riportare errore preciso e test compiuti, **senza** dichiarare ricognizioni o costruire screenshot fittizi.

Riferimenti: `docs/PRIVATE_ROM_TEST_SETUP.md`, `research/secure_mgba_boot.py`, `research/private_fieldwork_ci.py`, `research/private_fieldwork_transport.py`, `.github/workflows/{secure-rom-audit,secure-mgba-boot,private-fieldwork-explore}.yml`.
