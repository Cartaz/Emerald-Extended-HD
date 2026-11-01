# Configurazione del test privato BPEI (solo tramite avvio manuale)

**La ROM non deve mai essere caricata in chiaro su GitHub.** Il protocollo utilizza AES-256-GCM con tag di autenticazione, nonce casuale e una chiave separata.

## File predisposti

- `encrypted-data/emerald_bpei_romzip_v1.aesgcm`: la **ROM ZIP cifrata**, da caricare manualmente, circa 6,7 MiB. Il file al momento non fa parte della repository.
- `research/secure_rom_ci.py`: lettura del payload cifrato e validazione SHA-256, AES-GCM e SHA-1 della ROM.
- `.github/workflows/secure-rom-audit.yml`: workflow avviabile **solo manualmente** (`workflow_dispatch`), sul branch `main`.
- Secret GitHub: `EMERALD_ROM_AES256_KEY_B64`, **non** va mai inserito in file versionati, commit, issue o messaggi.

## Operazioni richieste al proprietario della repository, anche da telefono

1. Scaricare separatamente il file `.aesgcm` e il file `.txt` con la chiave dalla conversazione ChatGPT in cui sono stati prodotti. **Non scambiare i due file e non caricare il file della chiave su GitHub.**
2. Su GitHub, aprire `Settings → Secrets and variables → Actions → New repository secret`. Come nome scrivere esattamente `EMERALD_ROM_AES256_KEY_B64`; come valore incollare **l'unica riga base64** del file della chiave. Salvare.
3. Aprire la cartella `encrypted-data/` della repository privata. Scegliere `Add file → Upload files` e caricare soltanto `emerald_bpei_romzip_v1.aesgcm`. Il nome deve corrispondere esattamente. **Controllare che il file venga messo in `encrypted-data/`, non nella radice.**
4. In `Actions`, scegliere il workflow **Smeraldo HD encrypted BPEI verification** → `Run workflow`, branch `main`.
5. Se il job è verde, scaricare soltanto l'artefatto `bpei-audit-sanitized`: contiene numeri e hash dei framebuffer, **nessun file ROM o immagine**.
6. Terminati i test, cancellare il Secret e il file cifrato dalla repository. Un file committato può comunque rimanere recuperabile nella storia Git: **la cancellazione ordinaria non è garanzia di eliminazione definitiva**. Conservare la chiave separata e non renderla pubblica.

## Fingerprint di integrità

- SHA-256 **del file cifrato**: `3426475c21fe77635344800bab78db8794ece6984e7073b6eb13e96a26f5eee9`
- Fingerprint della ROM italiana `BPEI`, SHA-1: `1692db322400c3141c5de2db38469913ceb1f4d4`
- Cifratura: `EMERALDHD1` + nonce 12 byte + AES-256-GCM ciphertext e tag 16 byte
- AAD: `Cartaz/Pokemon-emerald-extended-HD-research|BPEI|v1`

## Limiti e sicurezza

- Una repository privata **non equivale a un archivio locale**. Il file cifrato risiederà comunque su GitHub, con possibili copie in cronologia e backup.
- I repository secrets sono accessibili ai workflow che li richiedono. Chi può cambiare il workflow sul branch principale potrebbe tentare di leggere il segreto: mantenere accessi ristretti, proteggere il branch, verificare le modifiche al workflow.
- La ROM viene **decifrata in RAM del runner**, non scritta come file in chiaro su disco dal nostro script. L'ambiente GitHub gestisce comunque la memoria del processo durante il job.
- Il workflow non deve essere cambiato per stampare dati privati, aggiungere debug con `set -x`, caricare cartelle temporanee come artifact o eseguire codice di terzi dopo la decifratura.
- Questo audit verifica il decoder offline, **non** il comportamento del gioco in mGBA: gameplay ed effetti richiedono ulteriori test controllati.

Fonti ufficiali: https://docs.github.com/en/actions/how-tos/write-workflows/choose-what-workflows-do/use-secrets e https://docs.github.com/en/repositories/working-with-files/managing-files/adding-a-file-to-a-repository
