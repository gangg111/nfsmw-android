<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.de.md">Deutsch</a> ·
<b>Italiano</b> ·
<a href="README.nl.md">Nederlands</a> ·
<a href="README.sv.md">Svenska</a> ·
<a href="README.da.md">Dansk</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted per Android

Un port nativo per Android di Need for Speed Most Wanted (2005), costruito dalla tua copia del gioco per PC.
`speed.exe` (versione 1.3) viene ricompilato staticamente in C, quindi il gioco gira come codice ARM64 nativo,
e Direct3D 9 viene tradotto in Vulkan tramite DXVK. Nessun emulatore, nessun JIT.

Questo repository è un fork di [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), che ha realizzato la ricompilazione e l'ambiente di esecuzione Android.
Questo fork aggiunge un overlay touch rivisto e un programma per Windows che trasforma la tua cartella del gioco
in un APK installabile. La compilazione usa anche il [port di Underground 2](https://github.com/gangg111/nfsu2-android)
(DXVK per Android, il generatore di fotogrammi e driver GPU personalizzati), che il builder scarica da solo.

Qui non è incluso alcun file del gioco e non ne viene scaricato nessuno. Ti serve una tua copia del gioco.

### Builder

Il builder è un unico programma per Windows. Scarica gli strumenti necessari (Android SDK, JDK, Git, Python),
traduce il tuo `speed.exe`, compila il port e firma l'APK con una tua chiave.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Scarica `NFSMW-Android-Builder.exe` da [Releases](https://github.com/gangg111/nfsmw-android/releases) (tag `builder-vX.Y.Z`).
2. **Cartella del gioco**: la cartella di NFS Most Wanted con `speed.exe` versione 1.3. Le altre versioni vengono rifiutate.
   Il codice del gioco chiama `d3dx9_26.dll` di DirectX 9, quindi il builder traduce anche questa, dalla copia di
   Windows. Se Windows non ce l'ha, installa DirectX End-User Runtime: `dxwebsetup.exe` è nella cartella del gioco,
   in `Redist\DirectX`.
3. **Cartella di lavoro**: dove vanno gli strumenti e la compilazione, un percorso senza spazi. La prima compilazione
   richiede circa 13 GB liberi e dura circa 30 minuti, le successive circa 10 GB (circa 6 GB in più con i dati del
   gioco nell'APK).
4. **Dati del gioco nell'APK**:
   * **No** (predefinito): un APK piccolo con il solo port. Copia tu la cartella del gioco in `nfsmw` nella memoria
     interna del telefono. È anche la scelta giusta per gli aggiornamenti: un APK senza dati si installa sopra
     qualsiasi versione precedente e mantiene i file già presenti sul telefono.
   * **Sì**: i file del gioco vanno dentro l'APK e vengono copiati sul telefono al primo avvio.
     L'APK diventa grande quanto il gioco (circa 3 GB).
5. **Chiave di firma**: creata alla prima compilazione e conservata in `Documenti\NFSMW Android`. Tienine una copia
   (la riga offre un backup). Android installa un aggiornamento solo se firmato con la stessa chiave, quindi perdere
   la chiave significa disinstallare il gioco prima dell'installazione successiva.
6. **Icona**: l'icona del port o un tuo PNG.
7. **Diagnostica**: una versione che scrive il log del gioco in `Download/NFSMW` sul telefono, per segnalare bug.
8. **Lossless.dll**: per il generatore di fotogrammi del gioco, indica la tua copia di Lossless Scaling
   (il logo di Steam nella barra del titolo apre la sua pagina nel negozio). Un APK così è solo per uso personale:
   Lossless Scaling è un programma a pagamento.
9. **Lingua del gioco**: la lingua con cui parte il gioco, tra quelle della tua copia. **Lingua del telefono**
   (predefinita) segue il telefono e, se manca, usa l'inglese.

Premi **Compila**. L'APK viene salvato in `Documenti\NFSMW Android`. All'avvio il builder controlla se esiste
una sua versione più recente.

Il builder si usa con mouse, tastiera o controller (Xbox, DualSense, DualShock 4, Switch Pro e controller DirectInput): la croce direzionale
o lo stick sinistro spostano, A o Croce conferma, B o Cerchio torna indietro, Start compila.

### Sul telefono

* Android 10 o successivo, 64 bit (arm64-v8a), Vulkan 1.1 o successivo.
* Al primo avvio il gioco chiede l'accesso a tutti i file: legge il gioco da `nfsmw` nella memoria interna.
* Online: la modalità online del gioco (EA Nation) si collega a un server della comunità invece che ai server chiusi di EA.
* Gare LAN: partecipare funziona su qualsiasi telefono. Per ospitare serve il `server.dll` della stessa installazione
  PC di `speed.exe`, presente se copi l'intera cartella del gioco.

### Comandi touch e overlay

* Stili di controllo: Classico (frecce e pedali), Xbox e PlayStation (volante e pulsanti) e sterzo con inclinazione.
* Un editor del layout: sposta e ridimensiona ogni comando e salva layout con nome per ogni modalità.
* L'HUD del gioco in proporzione sugli schermi larghi e un editor che ne sposta le parti.
* Controller: Xbox, DualSense (con grilletti adattivi) e GameSir, con vibrazione.
* Un menu overlay nelle lingue del gioco, con generatore di fotogrammi, limite FPS e importazione di driver Vulkan.

### Compilare a mano

Il builder esegue gli stessi passaggi degli script di questo repository: `work_lift.ps1` elenca i passaggi di
traduzione (`scripts/`), e `android/` è un progetto Gradle (`gradlew assembleRelease`) che si aspetta il port di
Underground 2 accanto a questo (`config/nfsu2_source.txt` ne indica il commit). I dettagli del port sono in
[docs/UPSTREAM_README.md](../UPSTREAM_README.md) e il codice del builder in `builder/`
(`cmake -S builder -B builder/build -A x64`, poi `cmake --build builder/build --config Release`).

### Ringraziamenti

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): la ricompilazione, l'ambiente di esecuzione Android e il launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): il ricompilatore statico, con le patch del port di Underground 2.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 su Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): il generatore di fotogrammi, che funziona con il tuo Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): driver GPU personalizzati su Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): l'HUD proporzionale ([nota](../../THIRD_PARTY_NOTICES.md)).
* Font Saira e Pirata One (SIL Open Font License).

### Note legali

Need for Speed, Most Wanted e tutti i nomi e materiali correlati appartengono a Electronic Arts Inc. Questo è un
progetto non ufficiale e senza scopo di lucro per chi possiede il gioco. Non contiene binari, musica, video né
modelli del gioco; il builder funziona solo con una copia fornita da te. Il codice scritto per questo progetto è
rilasciato con licenza MIT; i componenti di terze parti mantengono le proprie licenze.
