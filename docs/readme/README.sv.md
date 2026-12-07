<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.it.md">Italiano</a> ·
<a href="README.nl.md">Nederlands</a> ·
<b>Svenska</b> ·
<a href="README.da.md">Dansk</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted för Android

En inbyggd Android-portering av Need for Speed Most Wanted (2005), byggd från ditt eget exemplar av pc-spelet.
`speed.exe` (version 1.3) omkompileras statiskt till C, så spelet körs som inbyggd ARM64-kod,
och Direct3D 9 översätts till Vulkan via DXVK. Ingen emulator, ingen JIT.

Det här repot är en fork av [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), där omkompileringen och Android-körmiljön togs fram.
Den här forken lägger till ett omarbetat pekoverlay och ett Windows-program som gör om din spelmapp till en
installerbar APK. Bygget använder också [Underground 2-porteringen](https://github.com/gangg111/nfsu2-android)
(DXVK för Android, bildgeneratorn och egna GPU-drivrutiner), som byggaren hämtar själv.

Inga spelfiler ingår här, och inga laddas ner. Du behöver ditt eget exemplar av spelet.

### Byggaren

Byggaren är ett enda Windows-program. Den laddar ner verktygen den behöver (Android SDK, JDK, Git, Python),
översätter din `speed.exe`, kompilerar porteringen och signerar APK:n med din egen nyckel.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Ladda ner `NFSMW-Android-Builder.exe` från [Releases](https://github.com/gangg111/nfsmw-android/releases) (taggar `builder-vX.Y.Z`).
2. **Spelmapp**: mappen för NFS Most Wanted med `speed.exe` version 1.3. Andra versioner avvisas.
   Spelkoden anropar `d3dx9_26.dll` från DirectX 9, så byggaren översätter även den, från Windows egen kopia.
   Saknar Windows den, installera DirectX End-User Runtime: `dxwebsetup.exe` finns i spelmappen, i `Redist\DirectX`.
3. **Arbetsmapp**: där verktygen och bygget hamnar, en sökväg utan mellanslag. Första bygget behöver cirka 13 GB
   ledigt och tar cirka 30 minuter, senare cirka 10 GB (cirka 6 GB mer med speldata i APK:n).
4. **Speldata i APK**:
   * **Nej** (standard): en liten APK med bara porteringen. Kopiera själv spelmappen till `nfsmw` i telefonens
     internminne. Det är också rätt val för uppdateringar: en APK utan data installeras över varje tidigare bygge
     och behåller filerna som redan finns på telefonen.
   * **Ja**: spelfilerna läggs i APK:n och kopieras till telefonen vid första starten.
     APK:n blir då lika stor som spelet (cirka 3 GB).
5. **Signeringsnyckel**: skapas vid första bygget och sparas i `Dokument\NFSMW Android`. Spara en kopia (raden
   erbjuder en säkerhetskopia). Android installerar bara en uppdatering med samma nyckel, så en förlorad nyckel
   innebär att spelet måste avinstalleras före nästa installation.
6. **Ikon**: porteringens ikon eller en egen PNG.
7. **Diagnostik**: ett bygge som skriver spelets logg till `Download/NFSMW` på telefonen, för felrapporter.
8. **Lossless.dll**: för spelets bildgenerator pekar du på ditt eget exemplar av Lossless Scaling
   (Steam-logon i namnlisten öppnar dess butikssida). En sådan APK är bara för eget bruk:
   Lossless Scaling är ett betalprogram.
9. **Spelets språk**: språket spelet startar på, bland dem som ditt exemplar har. **Telefonens språk**
   (standard) följer telefonen och använder annars engelska.

Tryck på **Bygg**. APK:n sparas i `Dokument\NFSMW Android`. Vid start kontrollerar byggaren om det finns en
nyare version av den.

Byggaren styrs med mus, tangentbord eller handkontroll (Xbox, DualSense, DualShock 4, Switch Pro och DirectInput-kontroller): styrkorset
eller vänster spak flyttar, A eller Kryss bekräftar, B eller Cirkel går tillbaka, Start bygger.

### På telefonen

* Android 10 eller nyare, 64-bit (arm64-v8a), Vulkan 1.1 eller nyare.
* Vid första starten ber spelet om åtkomst till alla filer: det läser spelet från `nfsmw` i internminnet.
* Online: spelets onlineläge (EA Nation) ansluter till en communityserver i stället för EA:s nedlagda servrar.
* LAN-lopp: att gå med fungerar på alla telefoner. För att vara värd krävs `server.dll` från samma
  pc-installation som `speed.exe`, och den följer med när du kopierar hela spelmappen.

### Pekkontroller och overlay

* Kontrollstilar: Klassisk (pilar och pedaler), Xbox och PlayStation (ratt och knappar) samt styrning genom lutning.
* En layoutredigerare: flytta och ändra storlek på varje kontroll och spara namngivna layouter för varje läge.
* Spelets HUD i rätt proportioner på breda skärmar, och en redigerare som flyttar dess delar.
* Handkontroller: Xbox, DualSense (med adaptiva avtryckare) och GameSir, med vibration.
* En overlaymeny på spelets språk, med bildgenerator, FPS-gräns och import av Vulkan-drivrutiner.

### Bygga för hand

Byggaren kör samma steg som skripten i det här repot: `work_lift.ps1` listar översättningsstegen (`scripts/`),
och `android/` är ett Gradle-projekt (`gradlew assembleRelease`) som förväntar sig Underground 2-porteringen bredvid
den här (`config/nfsu2_source.txt` anger dess commit). Detaljer om porteringen finns i
[docs/UPSTREAM_README.md](../UPSTREAM_README.md), och byggarens källkod i `builder/`
(`cmake -S builder -B builder/build -A x64`, sedan `cmake --build builder/build --config Release`).

### Tack till

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): omkompileringen, Android-körmiljön och startprogrammet.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): den statiska omkompilatorn, med Underground 2-porteringens patchar.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 på Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): bildgeneratorn, som körs med din egen Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): egna GPU-drivrutiner på Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): den proportionella HUD:en ([meddelande](../../THIRD_PARTY_NOTICES.md)).
* Typsnitten Saira och Pirata One (SIL Open Font License).

### Juridiskt

Need for Speed, Most Wanted och alla relaterade namn och material tillhör Electronic Arts Inc. Detta är ett
inofficiellt, icke-kommersiellt projekt för dem som äger spelet. Det innehåller inga binärfiler, musik, videor eller
modeller från spelet; byggaren fungerar bara med ett exemplar som du själv tillhandahåller. Koden som skrivits för
detta projekt släpps under MIT-licensen, tredjepartskomponenter behåller sina egna licenser.
