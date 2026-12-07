<p align="center">
<b>English</b> ·
<a href="docs/readme/README.pl.md">Polski</a> ·
<a href="docs/readme/README.es.md">Español</a> ·
<a href="docs/readme/README.fr.md">Français</a> ·
<a href="docs/readme/README.de.md">Deutsch</a> ·
<a href="docs/readme/README.it.md">Italiano</a> ·
<a href="docs/readme/README.nl.md">Nederlands</a> ·
<a href="docs/readme/README.sv.md">Svenska</a> ·
<a href="docs/readme/README.da.md">Dansk</a> ·
<a href="docs/readme/README.ja.md">日本語</a> ·
<a href="docs/readme/README.ko.md">한국어</a> ·
<a href="docs/readme/README.zh.md">中文</a> ·
<a href="docs/readme/README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted for Android

A native Android port of Need for Speed Most Wanted (2005), built from your own copy of the PC game.
`speed.exe` (version 1.3) is statically recompiled into C, so the game runs as native ARM64 code
with Direct3D 9 translated to Vulkan through DXVK. No emulator, no JIT.

This repository is a fork of [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled),
which did the recompilation and the Android runtime. On top of it this fork adds a reworked touch overlay
and a Windows builder that turns your game folder into an installable APK. The build also uses the
[Underground 2 port](https://github.com/gangg111/nfsu2-android) (DXVK for Android, the frame generator and
custom GPU drivers), which the builder fetches by itself.

No game files are included anywhere here, and none are downloaded. You need your own copy of the game.

### Builder

The builder is a single Windows program. It downloads the tools it needs (Android SDK, JDK, Git, Python),
translates your `speed.exe`, compiles the port and signs the APK with a key of your own.

<p align="center">
<img src="docs/images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Download `NFSMW-Android-Builder.exe` from [Releases](../../releases) (tags `builder-vX.Y.Z`).
2. **Game folder**: the NFS Most Wanted folder with `speed.exe` version 1.3. Other versions are refused.
   The game's code calls `d3dx9_26.dll` from DirectX 9, so the builder translates that one too, from Windows'
   own copy. If Windows has none, install the DirectX End-User Runtime: `dxwebsetup.exe` is in the game
   folder, in `Redist\DirectX`.
3. **Work folder**: where the tools and the build go, a path without spaces. The first build needs about
   13 GB free and takes about 30 minutes, later ones about 10 GB (about 6 GB more with the game data in the APK).
4. **Game data in APK**:
   * **No** (default): a small APK with the port only. Copy the whole game folder to `nfsmw` in the phone's
     internal storage yourself. This is also the right choice for updates: an APK without data installs
     over any earlier build and keeps the files already on the phone.
   * **Yes**: the game files go inside the APK and are copied to the phone on the first start.
     The APK is then as large as the game (about 3 GB).
5. **Signing key**: made on the first build and kept in `Documents\NFSMW Android`. Keep a copy (the row
   offers a backup). Android only installs an update signed with the same key, so a lost key means
   uninstalling the game before the next install.
6. **Icon**: the port's icon, or a PNG of your own.
7. **Diagnostics**: a build that writes the game's log to `Download/NFSMW` on the phone, for bug reports.
8. **Lossless.dll**: for the in-game frame generator, point it at your own copy of Lossless Scaling
   (the Steam logo in the title bar opens its store page). Such an APK is for your own use only:
   Lossless Scaling is a paid program.
9. **Game language**: the language the game starts in, from the ones your copy has. **Phone language**
   (default) follows the phone, and falls back to English.

Press **Build**. The APK is saved to `Documents\NFSMW Android`. The builder checks for a newer version of
itself on start.

The builder works with the mouse, the keyboard or a pad (Xbox, DualSense, DualShock 4, Switch Pro and
DirectInput pads): the d-pad or left stick moves, A or Cross confirms, B or Circle goes back, Start builds.

### On the phone

* Android 10 or newer, 64-bit (arm64-v8a), Vulkan 1.1 or newer.
* On the first start the game asks for access to all files: it reads the game from `nfsmw` in internal storage.
* Online: the game's online mode (EA Nation) connects to a community server instead of EA's closed ones.
* LAN races: joining works on any phone. Hosting needs `server.dll` from the same PC installation as
  `speed.exe`, which is there when you copy the whole game folder.

### Touch controls and the overlay

* Control styles: Classic (arrows and pedals), Xbox and PlayStation (wheel and face buttons), and tilt steering.
* A layout editor: move and resize every control and save named layouts for each mode.
* The game's HUD in proportion on wide screens, and an editor that moves its parts.
* Pads: Xbox, DualSense (with adaptive triggers) and GameSir, with vibration.
* An overlay menu in the game's languages, with the frame generator, an FPS limit and Vulkan driver import.

### Building by hand

The builder runs the same steps as the scripts in this repository: `work_lift.ps1` lists the translation
steps (`scripts/`), `android/` is a Gradle project (`gradlew assembleRelease`) that expects the Underground 2
port next to this one (`config/nfsu2_source.txt` names its commit). See
[docs/UPSTREAM_README.md](docs/UPSTREAM_README.md) for the details of the port, and `builder/` for the builder's
own source (`cmake -S builder -B builder/build -A x64`, then `cmake --build builder/build --config Release`).

### Credits

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): the recompilation, the Android runtime and launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): the static recompiler, used with the Underground 2 port's patches.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 on Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android branch](https://github.com/FrankBarretta/lsfg-vk-android)): the frame generator, run on the player's own Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): custom GPU drivers on Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): the proportional HUD ([notice](THIRD_PARTY_NOTICES.md)).
* Saira and Pirata One fonts (SIL Open Font License).

### Legal

Need for Speed, Most Wanted and all related names and materials belong to Electronic Arts Inc. This is an
unofficial, non-commercial project for owners of the game. It contains no game binaries, music, videos or
models; the builder only works with a copy you provide. The code written for this project is released under
the MIT License, the third-party components keep their own licenses.
