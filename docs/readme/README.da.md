<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.it.md">Italiano</a> ·
<a href="README.nl.md">Nederlands</a> ·
<a href="README.sv.md">Svenska</a> ·
<b>Dansk</b> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted til Android

En indbygget Android-portering af Need for Speed Most Wanted (2005), bygget ud fra din egen kopi af pc-spillet.
`speed.exe` (version 1.3) genkompileres statisk til C, så spillet kører som indbygget ARM64-kode,
og Direct3D 9 oversættes til Vulkan via DXVK. Ingen emulator, ingen JIT.

Dette repository er en fork af [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), hvor genkompileringen og Android-kørselsmiljøet blev lavet.
Denne fork tilføjer et omarbejdet berøringsoverlay og et Windows-program, der gør din spilmappe til en
installerbar APK. Bygget bruger også [Underground 2-porteringen](https://github.com/gangg111/nfsu2-android)
(DXVK til Android, billedgeneratoren og egne GPU-drivere), som builderen selv henter.

Her er ingen spilfiler med, og ingen bliver downloadet. Du skal have din egen kopi af spillet.

### Builder

Builderen er ét Windows-program. Den downloader de værktøjer, den skal bruge (Android SDK, JDK, Git, Python),
oversætter din `speed.exe`, kompilerer porteringen og signerer APK'en med din egen nøgle.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Download `NFSMW-Android-Builder.exe` fra [Releases](https://github.com/gangg111/nfsmw-android/releases) (tags `builder-vX.Y.Z`).
2. **Spilmappe**: mappen med NFS Most Wanted og `speed.exe` version 1.3. Andre versioner afvises.
   Spillets kode kalder `d3dx9_26.dll` fra DirectX 9, så builderen oversætter også den, fra Windows' egen kopi.
   Mangler Windows den, så installer DirectX End-User Runtime: `dxwebsetup.exe` ligger i spilmappen, i `Redist\DirectX`.
3. **Arbejdsmappe**: hvor værktøjerne og bygget havner, en sti uden mellemrum. Første byg kræver omkring 13 GB
   ledigt og tager omkring 30 minutter, senere omkring 10 GB (omkring 6 GB mere med spildata i APK'en).
4. **Spildata i APK**:
   * **Nej** (standard): en lille APK med kun porteringen. Kopiér selv spilmappen til `nfsmw` i telefonens interne
     lager. Det er også det rigtige valg til opdateringer: en APK uden data installeres oven på ethvert tidligere byg
     og beholder de filer, der allerede er på telefonen.
   * **Ja**: spilfilerne lægges i APK'en og kopieres til telefonen ved første start.
     APK'en bliver så lige så stor som spillet (omkring 3 GB).
5. **Signeringsnøgle**: oprettes ved første byg og gemmes i `Dokumenter\NFSMW Android`. Gem en kopi (rækken
   tilbyder en sikkerhedskopi). Android installerer kun en opdatering med samme nøgle, så en mistet nøgle betyder,
   at spillet skal afinstalleres før næste installation.
6. **Ikon**: porteringens ikon eller din egen PNG.
7. **Diagnostik**: et byg, der skriver spillets log til `Download/NFSMW` på telefonen, til fejlrapporter.
8. **Lossless.dll**: til spillets billedgenerator peger du på din egen kopi af Lossless Scaling
   (Steam-logoet i titellinjen åbner dens butiksside). Sådan en APK er kun til eget brug:
   Lossless Scaling er et betalingsprogram.
9. **Spillets sprog**: det sprog, spillet starter på, blandt dem din kopi har. **Telefonens sprog**
   (standard) følger telefonen og bruger ellers engelsk.

Tryk på **Byg**. APK'en gemmes i `Dokumenter\NFSMW Android`. Ved start tjekker builderen, om der findes en
nyere version af den.

Builderen kan styres med mus, tastatur eller controller (Xbox, DualSense, DualShock 4, Switch Pro og DirectInput-controllere): d-pad eller
venstre stik flytter, A eller Kryds bekræfter, B eller Cirkel går tilbage, Start bygger.

### På telefonen

* Android 10 eller nyere, 64-bit (arm64-v8a), Vulkan 1.1 eller nyere.
* Ved første start beder spillet om adgang til alle filer: det læser spillet fra `nfsmw` i det interne lager.
* Online: spillets onlinetilstand (EA Nation) forbinder til en fællesskabsserver i stedet for EA's lukkede servere.
* LAN-løb: at deltage virker på alle telefoner. At være vært kræver `server.dll` fra samme pc-installation som
  `speed.exe`; den kommer med, når du kopierer hele spilmappen.

### Berøringsstyring og overlay

* Styringsstile: Klassisk (pile og pedaler), Xbox og PlayStation (rat og knapper) samt styring ved at vippe.
* En layout-editor: flyt og skalér hver kontrol og gem navngivne layouts til hver tilstand.
* Spillets HUD i rette proportioner på brede skærme og en editor, der flytter dens dele.
* Controllere: Xbox, DualSense (med adaptive triggere) og GameSir, med vibration.
* En overlaymenu på spillets sprog, med billedgenerator, FPS-grænse og import af Vulkan-drivere.

### Byg i hånden

Builderen kører de samme trin som scriptene i dette repository: `work_lift.ps1` lister oversættelsestrinnene
(`scripts/`), og `android/` er et Gradle-projekt (`gradlew assembleRelease`), der forventer Underground 2-porteringen
ved siden af denne (`config/nfsu2_source.txt` angiver dens commit). Detaljer om porteringen står i
[docs/UPSTREAM_README.md](../UPSTREAM_README.md), og builderens kildekode i `builder/`
(`cmake -S builder -B builder/build -A x64`, derefter `cmake --build builder/build --config Release`).

### Tak til

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): genkompileringen, Android-kørselsmiljøet og launcheren.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): den statiske genkompiler, med Underground 2-porteringens rettelser.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 på Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): billedgeneratoren, der kører på din egen Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): egne GPU-drivere på Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): den proportionelle HUD ([meddelelse](../../THIRD_PARTY_NOTICES.md)).
* Skrifttyperne Saira og Pirata One (SIL Open Font License).

### Juridisk

Need for Speed, Most Wanted og alle relaterede navne og materialer tilhører Electronic Arts Inc. Dette er et
uofficielt, ikke-kommercielt projekt for dem, der ejer spillet. Det indeholder ingen binære filer, musik, videoer
eller modeller fra spillet; builderen virker kun med en kopi, du selv leverer. Koden skrevet til dette projekt er
udgivet under MIT-licensen, tredjepartskomponenter beholder deres egne licenser.
