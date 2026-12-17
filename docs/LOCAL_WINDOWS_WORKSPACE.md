# Ambiente locale Windows 11 — Emerald HD

Data predisposizione: 6 novembre 2026.

## Percorso e provenienza

- Cartella canonica: `C:\Giochi\Sviluppo\Emerald HD`.
- Provenienza: repository privata `Cartaz/Pokemon-emerald-extended-HD-research`, branch `main` (riferimento di lettura, non area primaria di sviluppo).
- Commit GitHub letto durante la migrazione: `5edd2b4d37ffd27c79c5f9e81bee817a4ca0486b`.
- Repository Git **locale**: branch `local-dev`, nessun push automatico.
- Le immagini e i metadati già versionati rimangono in `osservazioni sul campo/`. Verifica integrale dell'albero: `4aff3cc81002c5d481a99a7c47b33041ab63d5b8`, identico a GitHub, 3.375 file.

## ROM e autenticità

- File privato: `Pokemon - Versione Smeraldo.gba` (16.777.216 byte).
- SHA-1 verificato: `1692db322400c3141c5de2db38469913ceb1f4d4`, codice BPEI.
- Non modificare, spostare in cartelle versionate, inviare online o includere nei log il dump.
- Per il lavoro locale non occorre decifrare la vecchia busta AES-GCM di GitHub. La relativa procedura rimane documentata per compatibilità storica.

## Strumenti e avvio

- `mGBA_stock/mGBA-0.10.5-win64/mGBA.exe`: mGBA ufficiale di riferimento.
- `Avvia_Smeraldo_Originale.bat`: apre in stock mGBA una **copia di sessione** in `Salvataggi_privati/sessioni/originale/`; conserva i salvataggi accanto alla copia e non scrive nella cartella del dump sorgente.
- `HD_prototipo/SmeraldoHD_World.exe` e `Avvia_Smeraldo_HD_Sperimentale.bat`: prototipo HD 960×640, **non** il gioco HD completo. Non affidargli salvataggi importanti.
- `.venv/Scripts/python.exe`: Python locale con `cryptography` e `Pillow`.
- `Verifica_Smeraldo_Locale.bat`: suite sintetica e audit ROM.
- Toolchain MSYS2/MinGW64 con GCC, CMake, Ninja, SDL2 e zlib installato. `Compila_Smeraldo_HD_Locale.bat` produce `local-build/bin/{SmeraldoHD_World.exe,SmeraldoHD_Experimental.exe,mgba_local_scout.exe}` con mGBA ufficiale 0.10.5; compilazione locale PASS.

## Risultati ottenuti durante il trasferimento

- Audit privato su ROM locale: **518 mappe**, **134 connessioni cardinali**, nessuna connessione ROM malformata.
- Suite Python ricontrollata con GCC disponibile: **124/124 PASS, zero skip**. Il test nativo che carica una DLL rilascia esplicitamente la libreria su Windows.
- Albero delle osservazioni: corrispondenza bit-per-bit con GitHub, Git tree sopra.
- Smoke test sul dump BPEI autentico: `research/local_bpei_smoke.py` con scout Windows compilato localmente, **420/420 frame PASS** dopo correzione dello stdin binario.
- Test stock/HD riproducibile con `Verifica_Parita_HD_Locale.bat`: **3/3 frame verificati (420, 7000, 10700), centro originale 38.400/38.400 RGB identico**, periferia nera 576.000/576.000 pixel nella casa (frame 10700), Albanova HD estesa attiva nel frame 7000. Rapporto in `docs/LOCAL_PARITY_AUDIT_2026_11_06.md`. Non è una certificazione degli sfondi HD periferici né di tutti i perimetri.

## Salvataggi privati

- Copia di sessione ancora **cifrata**: `fieldwork-inbox/secure-session/transported_save.enc.b64`; `receiver_private.enc.b64` è a sua volta cifrato. Non sono file `.sav` direttamente avviabili.
- Per recuperare il `.sav` dalla coppia sigillata serve la chiave AES-GCM del vecchio workflow, conservata fuori dalla repository. NON cercare, stampare o pubblicare la chiave.
- I due allegati originali precedenti erano `Pokemon - Versione Smeraldo (Italy).st2.gz` e `Angelo - Pokemon Smeraldo.zip` (contenente `.sav` a 64 KiB). Se sono disponibili sul computer, usare `research/save_recovery.py` per ottenere **copie** Flash128 controllate in `Salvataggi_privati/`; non sovrascrivere gli originali.
- Salvataggi, ROM, chiavi e stati dell'emulatore non devono essere inseriti in Git.

## Procedura futura dei sopralluoghi

Seguire `AGENTS.md` e `docs/fieldwork-zones/PROTOCOLLO.md`. Usare sempre la ROM originale e mGBA stock per capire il comportamento prima di cambiare renderer o controller. Perimetro fisico accessibile, ostacoli, warp, angoli, input e coordinate devono provenire da movimento autentico. Fotografie solo ai punti perimetrali approvati: coppie 240×160/960×640 sul medesimo frame, crop centrale identico, controllo stock indipendente. Oltre il gioco provato usare `UNKNOWN_BLACK`; niente teletrasporti, sprite o ambienti inventati, né dichiarazioni `COMPLETE_VERIFIED` senza prove.

GitHub rimane archivio di riferimento e recupero, non orchestratore dei 20 job. Il futuro sviluppo, debug e osservazione dovrà essere eseguito nella cartella locale. Gli artifact Actions scaduti o non importati non possono essere considerati acquisiti.
