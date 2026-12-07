<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.fr.md">Français</a> ·
<b>Deutsch</b> ·
<a href="README.it.md">Italiano</a> ·
<a href="README.nl.md">Nederlands</a> ·
<a href="README.sv.md">Svenska</a> ·
<a href="README.da.md">Dansk</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted für Android

Eine native Android-Portierung von Need for Speed Most Wanted (2005), gebaut aus deiner eigenen Kopie des PC-Spiels.
`speed.exe` (Version 1.3) wird statisch nach C rekompiliert, das Spiel läuft also als nativer ARM64-Code,
und Direct3D 9 wird über DXVK nach Vulkan übersetzt. Kein Emulator, kein JIT.

Dieses Repository ist ein Fork von [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), wo die Rekompilierung und die Android-Laufzeit entstanden sind.
Dieser Fork ergänzt ein überarbeitetes Touch-Overlay und ein Windows-Programm, das deinen Spielordner in eine
installierbare APK verwandelt. Der Build nutzt außerdem die [Underground-2-Portierung](https://github.com/gangg111/nfsu2-android)
(DXVK für Android, den Bildgenerator und eigene GPU-Treiber), die der Builder selbst holt.

Hier sind keine Spieldateien enthalten, und es werden keine heruntergeladen. Du brauchst deine eigene Kopie des Spiels.

### Builder

Der Builder ist ein einzelnes Windows-Programm. Er lädt die nötigen Werkzeuge herunter (Android SDK, JDK, Git, Python),
übersetzt deine `speed.exe`, kompiliert die Portierung und signiert die APK mit deinem eigenen Schlüssel.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Lade `NFSMW-Android-Builder.exe` von [Releases](https://github.com/gangg111/nfsmw-android/releases) herunter (Tags `builder-vX.Y.Z`).
2. **Spielordner**: der Ordner von NFS Most Wanted mit `speed.exe` in Version 1.3. Andere Versionen werden abgelehnt.
   Der Spielcode ruft `d3dx9_26.dll` aus DirectX 9 auf, daher übersetzt der Builder auch diese, aus der Kopie von
   Windows. Fehlt sie in Windows, installiere die DirectX End-User Runtime: `dxwebsetup.exe` liegt im Spielordner
   unter `Redist\DirectX`.
3. **Arbeitsordner**: hier landen die Werkzeuge und der Build, ein Pfad ohne Leerzeichen. Der erste Build braucht
   etwa 13 GB freien Platz und dauert etwa 30 Minuten, spätere etwa 10 GB (mit den Spieldaten in der APK etwa
   6 GB mehr).
4. **Spieldaten in der APK**:
   * **Nein** (Standard): eine kleine APK nur mit der Portierung. Kopiere den Spielordner selbst nach `nfsmw` im
     internen Speicher des Handys. Das ist auch die richtige Wahl für Updates: Eine APK ohne Daten installiert sich
     über jeden früheren Build und behält die Dateien, die schon auf dem Handy sind.
   * **Ja**: Die Spieldateien kommen in die APK und werden beim ersten Start aufs Handy kopiert.
     Die APK ist dann so groß wie das Spiel (etwa 3 GB).
5. **Signaturschlüssel**: wird beim ersten Build erstellt und in `Dokumente\NFSMW Android` aufbewahrt. Behalte eine
   Kopie (die Zeile bietet eine Sicherung an). Android installiert ein Update nur mit demselben Schlüssel, ein
   verlorener Schlüssel bedeutet also, das Spiel vor der nächsten Installation zu deinstallieren.
6. **Symbol**: das Symbol der Portierung oder ein eigenes PNG.
7. **Diagnose**: ein Build, der das Log des Spiels in `Download/NFSMW` auf dem Handy schreibt, für Fehlerberichte.
8. **Lossless.dll**: Für den Bildgenerator im Spiel zeigst du auf deine eigene Kopie von Lossless Scaling
   (das Steam-Logo in der Titelleiste öffnet die Shopseite). So eine APK ist nur für dich selbst:
   Lossless Scaling ist ein kostenpflichtiges Programm.
9. **Spielsprache**: die Sprache, in der das Spiel startet, aus denen deiner Kopie. **Sprache des Handys**
   (Standard) folgt dem Handy und nimmt sonst Englisch.

Drücke **Bauen**. Die APK wird in `Dokumente\NFSMW Android` gespeichert. Beim Start prüft der Builder, ob es
eine neuere Version von ihm gibt.

Der Builder lässt sich mit Maus, Tastatur oder Controller bedienen (Xbox, DualSense, DualShock 4, Switch Pro und DirectInput-Controller):
Steuerkreuz oder linker Stick bewegt, A oder Kreuz bestätigt, B oder Kreis geht zurück, Start baut.

### Auf dem Handy

* Android 10 oder neuer, 64 Bit (arm64-v8a), Vulkan 1.1 oder neuer.
* Beim ersten Start fragt das Spiel nach Zugriff auf alle Dateien: Es liest das Spiel aus `nfsmw` im internen Speicher.
* Online: Der Onlinemodus des Spiels (EA Nation) verbindet sich mit einem Community-Server statt mit den abgeschalteten Servern von EA.
* LAN-Rennen: Beitreten geht auf jedem Handy. Zum Hosten braucht es die `server.dll` aus derselben PC-Installation
  wie `speed.exe`; sie ist dabei, wenn du den ganzen Spielordner kopierst.

### Touch-Steuerung und Overlay

* Steuerungsstile: Klassisch (Pfeile und Pedale), Xbox und PlayStation (Lenkrad und Tasten) sowie Lenken durch Neigen.
* Ein Layout-Editor: Jedes Steuerelement verschieben und in der Größe ändern, benannte Layouts für jeden Modus speichern.
* Das HUD des Spiels in richtigen Proportionen auf breiten Bildschirmen und ein Editor, der seine Teile verschiebt.
* Controller: Xbox, DualSense (mit adaptiven Triggern) und GameSir, mit Vibration.
* Ein Overlay-Menü in den Sprachen des Spiels, mit Bildgenerator, FPS-Limit und Import von Vulkan-Treibern.

### Von Hand bauen

Der Builder führt dieselben Schritte aus wie die Skripte in diesem Repository: `work_lift.ps1` listet die
Übersetzungsschritte (`scripts/`), und `android/` ist ein Gradle-Projekt (`gradlew assembleRelease`), das die
Underground-2-Portierung neben diesem erwartet (`config/nfsu2_source.txt` nennt ihren Commit). Details zur
Portierung stehen in [docs/UPSTREAM_README.md](../UPSTREAM_README.md), der Quellcode des Builders in `builder/`
(`cmake -S builder -B builder/build -A x64`, dann `cmake --build builder/build --config Release`).

### Danksagungen

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): die Rekompilierung, die Android-Laufzeit und der Launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): der statische Rekompilierer, mit den Patches der Underground-2-Portierung.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 auf Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): der Bildgenerator, der mit deiner eigenen Lossless.dll läuft.
* [libadrenotools](https://github.com/bylaws/libadrenotools): eigene GPU-Treiber auf Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): das proportionale HUD ([Hinweis](../../THIRD_PARTY_NOTICES.md)).
* Schriften Saira und Pirata One (SIL Open Font License).

### Rechtliches

Need for Speed, Most Wanted und alle zugehörigen Namen und Materialien gehören Electronic Arts Inc. Dies ist ein
inoffizielles, nicht kommerzielles Projekt für Besitzer des Spiels. Es enthält keine Binärdateien, Musik, Videos
oder Modelle des Spiels; der Builder arbeitet nur mit einer Kopie, die du selbst bereitstellst. Der für dieses
Projekt geschriebene Code steht unter der MIT-Lizenz, Komponenten Dritter behalten ihre eigenen Lizenzen.
