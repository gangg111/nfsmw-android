<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<b>Français</b> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.it.md">Italiano</a> ·
<a href="README.nl.md">Nederlands</a> ·
<a href="README.sv.md">Svenska</a> ·
<a href="README.da.md">Dansk</a> ·
<a href="README.ja.md">日本語</a> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Need for Speed Most Wanted pour Android

Un portage Android natif de Need for Speed Most Wanted (2005), construit à partir de ta propre copie du jeu PC.
`speed.exe` (version 1.3) est recompilé statiquement en C : le jeu tourne en code ARM64 natif,
et Direct3D 9 est traduit en Vulkan par DXVK. Pas d'émulateur, pas de JIT.

Ce dépôt est un fork de [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), qui a réalisé la recompilation et l'environnement d'exécution Android.
Ce fork y ajoute une surcouche tactile retravaillée et un programme Windows qui transforme ton dossier de jeu
en APK installable. La compilation utilise aussi le [portage d'Underground 2](https://github.com/gangg111/nfsu2-android)
(DXVK pour Android, le générateur d'images et les pilotes GPU personnalisés), que le builder récupère lui-même.

Aucun fichier du jeu n'est inclus ici, et aucun n'est téléchargé. Il te faut ta propre copie du jeu.

### Builder

Le builder est un seul programme Windows. Il télécharge les outils nécessaires (Android SDK, JDK, Git, Python),
traduit ton `speed.exe`, compile le portage et signe l'APK avec ta propre clé.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Télécharge `NFSMW-Android-Builder.exe` depuis [Releases](https://github.com/gangg111/nfsmw-android/releases) (tags `builder-vX.Y.Z`).
2. **Dossier du jeu** : le dossier de NFS Most Wanted avec `speed.exe` en version 1.3. Les autres versions sont refusées.
   Le code du jeu appelle `d3dx9_26.dll` de DirectX 9 ; le builder la traduit donc aussi, depuis la copie de Windows.
   Si Windows ne l'a pas, installe DirectX End-User Runtime : `dxwebsetup.exe` se trouve dans le dossier du jeu,
   dans `Redist\DirectX`.
3. **Dossier de travail** : là où vont les outils et la compilation, un chemin sans espaces. La première compilation
   demande environ 13 Go libres et dure environ 30 minutes, les suivantes environ 10 Go (environ 6 Go de plus avec
   les données du jeu dans l'APK).
4. **Données du jeu dans l'APK** :
   * **Non** (par défaut) : un petit APK avec le portage seul. Copie toi-même le dossier du jeu dans `nfsmw` de la
     mémoire interne du téléphone. C'est aussi le bon choix pour les mises à jour : un APK sans données s'installe
     par-dessus toute version précédente et garde les fichiers déjà présents sur le téléphone.
   * **Oui** : les fichiers du jeu sont placés dans l'APK et copiés sur le téléphone au premier lancement.
     L'APK est alors aussi gros que le jeu (environ 3 Go).
5. **Clé de signature** : créée à la première compilation et conservée dans `Documents\NFSMW Android`. Garde-en une
   copie (la ligne propose une sauvegarde). Android n'installe une mise à jour que si elle est signée avec la même clé :
   une clé perdue oblige à désinstaller le jeu avant l'installation suivante.
6. **Icône** : l'icône du portage, ou un PNG de ton choix.
7. **Diagnostic** : une version qui écrit le journal du jeu dans `Download/NFSMW` sur le téléphone, pour signaler des bugs.
8. **Lossless.dll** : pour le générateur d'images du jeu, indique ta propre copie de Lossless Scaling
   (le logo Steam dans la barre de titre ouvre sa page sur le magasin). Un tel APK est réservé à ton usage :
   Lossless Scaling est un programme payant.
9. **Langue du jeu** : la langue au démarrage du jeu, parmi celles de ta copie. **Langue du téléphone**
   (par défaut) suit le téléphone et, à défaut, prend l'anglais.

Appuie sur **Compiler**. L'APK est enregistré dans `Documents\NFSMW Android`. Au démarrage, le builder vérifie
s'il existe une version plus récente de lui-même.

Le builder se pilote à la souris, au clavier ou à la manette (Xbox, DualSense, DualShock 4, Switch Pro et manettes DirectInput) : la croix
ou le stick gauche déplace, A ou Croix valide, B ou Rond revient, Start compile.

### Sur le téléphone

* Android 10 ou plus récent, 64 bits (arm64-v8a), Vulkan 1.1 ou plus récent.
* Au premier lancement, le jeu demande l'accès à tous les fichiers : il lit le jeu dans `nfsmw` de la mémoire interne.
* En ligne : le mode en ligne du jeu (EA Nation) se connecte à un serveur communautaire au lieu des serveurs fermés d'EA.
* Courses LAN : rejoindre fonctionne sur tous les téléphones. Pour héberger, il faut le `server.dll` de la même
  installation PC que `speed.exe`, présent si tu copies tout le dossier du jeu.

### Commandes tactiles et surcouche

* Styles de commandes : Classique (flèches et pédales), Xbox et PlayStation (volant et boutons) et direction par inclinaison.
* Un éditeur de disposition : déplace et redimensionne chaque commande et enregistre des dispositions nommées pour chaque mode.
* Le HUD du jeu en proportion sur les écrans larges, et un éditeur qui déplace ses éléments.
* Manettes : Xbox, DualSense (avec gâchettes adaptatives) et GameSir, avec vibrations.
* Un menu en surcouche dans les langues du jeu, avec le générateur d'images, une limite de FPS et l'import de pilotes Vulkan.

### Compiler à la main

Le builder exécute les mêmes étapes que les scripts de ce dépôt : `work_lift.ps1` liste les étapes de traduction
(`scripts/`), et `android/` est un projet Gradle (`gradlew assembleRelease`) qui attend le portage d'Underground 2
à côté de celui-ci (`config/nfsu2_source.txt` en donne le commit). Les détails du portage sont dans
[docs/UPSTREAM_README.md](../UPSTREAM_README.md), et le code du builder dans `builder/`
(`cmake -S builder -B builder/build -A x64`, puis `cmake --build builder/build --config Release`).

### Remerciements

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled) : la recompilation, l'environnement d'exécution Android et le launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp) : le recompilateur statique, avec les correctifs du portage d'Underground 2.
* [DXVK](https://github.com/doitsujin/dxvk) : Direct3D 9 sur Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)) : le générateur d'images, qui tourne sur ton propre Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools) : pilotes GPU personnalisés sur Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack) : le HUD proportionnel ([notice](../../THIRD_PARTY_NOTICES.md)).
* Polices Saira et Pirata One (SIL Open Font License).

### Mentions légales

Need for Speed, Most Wanted et tous les noms et éléments associés appartiennent à Electronic Arts Inc. Ceci est
un projet non officiel et non commercial destiné aux possesseurs du jeu. Il ne contient ni binaires, ni musique, ni
vidéos, ni modèles du jeu ; le builder fonctionne uniquement avec une copie que tu fournis. Le code écrit pour ce
projet est publié sous licence MIT ; les composants tiers gardent leurs propres licences.
