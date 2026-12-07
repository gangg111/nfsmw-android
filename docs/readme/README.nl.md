<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.it.md">Italiano</a> ·
<b>Nederlands</b> ·
<a href="README.sv.md">Svenska</a> ·
<a href="README.da.md">Dansk</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted voor Android

Een native Android-port van Need for Speed Most Wanted (2005), gebouwd uit je eigen exemplaar van de pc-game.
`speed.exe` (versie 1.3) wordt statisch naar C gehercompileerd, dus de game draait als native ARM64-code,
en Direct3D 9 wordt via DXVK naar Vulkan vertaald. Geen emulator, geen JIT.

Deze repository is een fork van [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), waar de hercompilatie en de Android-runtime zijn gemaakt.
Deze fork voegt een vernieuwde aanraakoverlay toe en een Windows-programma dat je gamemap omzet in een
installeerbare APK. De build gebruikt ook de [Underground 2-port](https://github.com/gangg111/nfsu2-android)
(DXVK voor Android, de beeldgenerator en eigen GPU-drivers), die de builder zelf ophaalt.

Hier zitten geen gamebestanden in, en er worden er geen gedownload. Je hebt je eigen exemplaar van de game nodig.

### Builder

De builder is één Windows-programma. Hij downloadt de benodigde tools (Android SDK, JDK, Git, Python),
vertaalt je `speed.exe`, compileert de port en ondertekent de APK met je eigen sleutel.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Download `NFSMW-Android-Builder.exe` via [Releases](https://github.com/gangg111/nfsmw-android/releases) (tags `builder-vX.Y.Z`).
2. **Gamemap**: de map van NFS Most Wanted met `speed.exe` versie 1.3. Andere versies worden geweigerd.
   De gamecode roept `d3dx9_26.dll` van DirectX 9 aan, dus de builder vertaalt die ook, vanuit de kopie in Windows.
   Heeft Windows die niet, installeer dan DirectX End-User Runtime: `dxwebsetup.exe` staat in de gamemap,
   in `Redist\DirectX`.
3. **Werkmap**: hier komen de tools en de build, een pad zonder spaties. De eerste build heeft ongeveer 13 GB vrij
   nodig en duurt ongeveer 30 minuten, latere ongeveer 10 GB (ongeveer 6 GB meer met de gamedata in de APK).
4. **Gamedata in APK**:
   * **Nee** (standaard): een kleine APK met alleen de port. Kopieer de gamemap zelf naar `nfsmw` in de interne
     opslag van de telefoon. Dit is ook de juiste keuze voor updates: een APK zonder data installeert over elke
     eerdere build en houdt de bestanden die al op de telefoon staan.
   * **Ja**: de gamebestanden gaan in de APK en worden bij de eerste start naar de telefoon gekopieerd.
     De APK is dan net zo groot als de game (ongeveer 3 GB).
5. **Ondertekeningssleutel**: wordt bij de eerste build gemaakt en bewaard in `Documenten\NFSMW Android`. Bewaar een
   kopie (de regel biedt een back-up aan). Android installeert een update alleen met dezelfde sleutel, dus een
   verloren sleutel betekent de game verwijderen vóór de volgende installatie.
6. **Pictogram**: het pictogram van de port of een eigen PNG.
7. **Diagnose**: een build die het log van de game in `Download/NFSMW` op de telefoon schrijft, voor foutmeldingen.
8. **Lossless.dll**: voor de beeldgenerator in de game wijs je je eigen exemplaar van Lossless Scaling aan
   (het Steam-logo in de titelbalk opent de winkelpagina). Zo'n APK is alleen voor eigen gebruik:
   Lossless Scaling is een betaald programma.
9. **Taal van de game**: de taal waarin de game start, uit de talen van je exemplaar. **Taal van de telefoon**
   (standaard) volgt de telefoon en valt anders terug op Engels.

Druk op **Bouwen**. De APK wordt opgeslagen in `Documenten\NFSMW Android`. Bij het starten controleert de builder
of er een nieuwere versie van zichzelf is.

De builder werkt met muis, toetsenbord of controller (Xbox, DualSense, DualShock 4, Switch Pro en DirectInput-controllers): de d-pad of
linkerstick beweegt, A of Kruis bevestigt, B of Rondje gaat terug, Start bouwt.

### Op de telefoon

* Android 10 of nieuwer, 64-bit (arm64-v8a), Vulkan 1.1 of nieuwer.
* Bij de eerste start vraagt de game toegang tot alle bestanden: hij leest de game uit `nfsmw` in de interne opslag.
* Online: de onlinemodus van de game (EA Nation) maakt verbinding met een communityserver in plaats van de gesloten servers van EA.
* LAN-races: meedoen werkt op elke telefoon. Hosten vereist `server.dll` uit dezelfde pc-installatie als
  `speed.exe`; die is er als je de hele gamemap kopieert.

### Aanraakbediening en overlay

* Bedieningsstijlen: Klassiek (pijlen en pedalen), Xbox en PlayStation (stuur en knoppen) en sturen door kantelen.
* Een lay-outeditor: verplaats en schaal elk bedieningselement en sla lay-outs met een naam op voor elke modus.
* De HUD van de game in verhouding op brede schermen, en een editor die de onderdelen verplaatst.
* Controllers: Xbox, DualSense (met adaptieve triggers) en GameSir, met trillingen.
* Een overlaymenu in de talen van de game, met beeldgenerator, FPS-limiet en import van Vulkan-drivers.

### Met de hand bouwen

De builder voert dezelfde stappen uit als de scripts in deze repository: `work_lift.ps1` somt de vertaalstappen op
(`scripts/`), en `android/` is een Gradle-project (`gradlew assembleRelease`) dat de Underground 2-port naast deze
verwacht (`config/nfsu2_source.txt` noemt de commit). Details over de port staan in
[docs/UPSTREAM_README.md](../UPSTREAM_README.md), en de broncode van de builder in `builder/`
(`cmake -S builder -B builder/build -A x64`, daarna `cmake --build builder/build --config Release`).

### Met dank aan

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): de hercompilatie, de Android-runtime en de launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): de statische hercompiler, met de patches van de Underground 2-port.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 op Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): de beeldgenerator, die draait op je eigen Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): eigen GPU-drivers op Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): de proportionele HUD ([vermelding](../../THIRD_PARTY_NOTICES.md)).
* Lettertypen Saira en Pirata One (SIL Open Font License).

### Juridisch

Need for Speed, Most Wanted en alle gerelateerde namen en materialen zijn eigendom van Electronic Arts Inc. Dit is
een onofficieel, niet-commercieel project voor bezitters van de game. Het bevat geen binaire bestanden, muziek,
video's of modellen van de game; de builder werkt alleen met een exemplaar dat je zelf aanlevert. De code die voor
dit project is geschreven valt onder de MIT-licentie, onderdelen van derden houden hun eigen licenties.
