# Continuare da telefono senza un computer locale

**Stato:** GitHub Actions consente di sviluppare, compilare e testare da remoto. La prima pipeline mGBA è un **baseline SDL2 non modificato**, non Smeraldo HD giocabile.

## Che cosa si può fare senza PC

- Modificare il codice e revisionarlo direttamente su GitHub.
- Eseguire test automatici Python/C con fixture sintetiche e audit CSV, senza la ROM.
- Compilare le sorgenti open-source di mGBA su runner GitHub Actions.
- Scaricare artefatti di compilazione e rapporti di test.
- Preparare una patch per collegare il renderer alle API mGBA prima del test su una partita reale.
- Usare fixture GBA originali/homebrew create nel progetto per verificare le primitive di rendering e la sincronizzazione.

## Primo esperimento remoto

Workflow: [mGBA baseline Linux (ROM-free)](../.github/workflows/mgba-baseline-linux.yml).

1. Da GitHub, aprire **Actions** e selezionare **mGBA baseline Linux (ROM-free)**.
2. Scegliere **Run workflow** sul branch `main` (o aggiornare il workflow per avviarlo automaticamente quando cambia).
3. Controllare l'esito della compilazione: la build usa mGBA 0.10.5 da repository ufficiale.
4. Se il job è riuscito, aprire il run e scaricare **mgba-sdl-upstream-0.10.5-linux-baseline** dalla sezione Artifacts.

La prima versione è **Linux**, non Windows, e può richiedere le librerie di sistema elencate nell'artefatto; è una verifica di build, non una release distribuibile per tutti gli ambienti.

**Nessun dump della ROM Pokémon, BIOS, salvataggio o grafica commerciale viene caricato nel runner.**

## Che cosa non possiamo garantire senza un test con ROM

- La posizione reale della telecamera della ROM italiana in memoria e le corrispondenze RAM in mGBA.
- La continuità grafica dei confini, gli NPC, sprite OAM, gli effetti dinamici e le scene scriptate in una vera partita.
- La fidelità frame-by-frame rispetto a mGBA originale.
- L'assenza di regressioni nell'intera avventura e le prestazioni su hardware dell'utente.

Queste verifiche non sono impossibili in assoluto: richiedono però un ambiente emulato **autorizzato con una ROM privata**, oppure fixture sintetiche che coprano solo il comportamento tecnico, senza pretendere equivalenza con Pokémon Smeraldo.

## Strategia consigliata

1. CI di compilazione mGBA baseline e runtime C.
2. Bridge di sola lettura per `getGameCode`, frame buffer e accesso memoria (senza indirizzi BPEI inventati).
3. Test end-to-end su una ROM homebrew sintetica di proprietà del progetto.
4. Integrazione di callback frame/vblank e confronto pixel 240×160/960×640 su fixture.
5. Classificazione e maschere delle mappe con i metadati ROM già verificati.
6. Test finale su ROM italiana privata quando sarà disponibile un ambiente di esecuzione autorizzato.

**Non pubblicare una build «HD giocabile» prima del test runtime con i dati reali.**
