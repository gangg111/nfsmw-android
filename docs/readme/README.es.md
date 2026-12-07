<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<b>Español</b> ·
<a href="README.fr.md">Français</a> ·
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

### Need for Speed Most Wanted para Android

Un port nativo de Need for Speed Most Wanted (2005) para Android, construido a partir de tu propia copia del juego de PC.
`speed.exe` (versión 1.3) se recompila estáticamente a C, así que el juego corre como código ARM64 nativo,
y Direct3D 9 se traduce a Vulkan mediante DXVK. Sin emulador, sin JIT.

Este repositorio es un fork de [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), que hizo la recompilación y el entorno de ejecución para Android.
Este fork añade una superposición táctil rediseñada y un programa para Windows que convierte tu carpeta del juego
en un APK instalable. La compilación usa además el [port de Underground 2](https://github.com/gangg111/nfsu2-android)
(DXVK para Android, el generador de fotogramas y drivers de GPU propios), que el builder descarga solo.

Aquí no se incluye ningún archivo del juego y no se descarga ninguno. Necesitas tu propia copia del juego.

### Builder

El builder es un único programa para Windows. Descarga las herramientas que necesita (Android SDK, JDK, Git, Python),
traduce tu `speed.exe`, compila el port y firma el APK con una clave tuya.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Descarga `NFSMW-Android-Builder.exe` de [Releases](https://github.com/gangg111/nfsmw-android/releases) (etiquetas `builder-vX.Y.Z`).
2. **Carpeta del juego**: la carpeta de NFS Most Wanted con `speed.exe` versión 1.3. Otras versiones se rechazan.
   El código del juego llama a `d3dx9_26.dll` de DirectX 9, así que el builder también la traduce, desde la copia
   de Windows. Si Windows no la tiene, instala DirectX End-User Runtime: `dxwebsetup.exe` está en la carpeta del
   juego, en `Redist\DirectX`.
3. **Carpeta de trabajo**: donde van las herramientas y la compilación, una ruta sin espacios. La primera compilación
   necesita unos 13 GB libres y tarda unos 30 minutos, las siguientes unos 10 GB (unos 6 GB más con los datos del
   juego en el APK).
4. **Datos del juego en el APK**:
   * **No** (por defecto): un APK pequeño solo con el port. Copia tú la carpeta del juego a `nfsmw` en el
     almacenamiento interno del teléfono. Es también la opción correcta para actualizar: un APK sin datos se
     instala sobre cualquier versión anterior y conserva los archivos que ya están en el teléfono.
   * **Sí**: los archivos del juego van dentro del APK y se copian al teléfono en el primer inicio.
     El APK pesa entonces lo mismo que el juego (unos 3 GB).
5. **Clave de firma**: se crea en la primera compilación y se guarda en `Documentos\NFSMW Android`. Guarda una copia
   (la fila ofrece una copia de seguridad). Android solo instala una actualización firmada con la misma clave, así
   que perder la clave obliga a desinstalar el juego antes de la siguiente instalación.
6. **Icono**: el icono del port o un PNG tuyo.
7. **Diagnóstico**: una versión que escribe el registro del juego en `Download/NFSMW` del teléfono, para reportar errores.
8. **Lossless.dll**: para el generador de fotogramas del juego, indica tu propia copia de Lossless Scaling
   (el logo de Steam en la barra del título abre su página de la tienda). Un APK así es solo para tu uso:
   Lossless Scaling es un programa de pago.
9. **Idioma del juego**: el idioma en que arranca el juego, entre los que tiene tu copia. **Idioma del teléfono**
   (por defecto) sigue al teléfono y, si no está, usa el inglés.

Pulsa **Compilar**. El APK se guarda en `Documentos\NFSMW Android`. Al iniciarse, el builder comprueba si hay
una versión más nueva de sí mismo.

El builder funciona con ratón, teclado o mando (Xbox, DualSense, DualShock 4, Switch Pro y mandos DirectInput): la cruceta o el stick
izquierdo mueven, A o Cruz confirma, B o Círculo vuelve atrás, Start compila.

### En el teléfono

* Android 10 o posterior, 64 bits (arm64-v8a), Vulkan 1.1 o posterior.
* En el primer inicio el juego pide acceso a todos los archivos: lee el juego desde `nfsmw` en el almacenamiento interno.
* Online: el modo online del juego (EA Nation) se conecta a un servidor de la comunidad en lugar de los servidores de EA, ya cerrados.
* Carreras LAN: unirse funciona en cualquier teléfono. Para crear una hace falta el `server.dll` de la misma
  instalación de PC que `speed.exe`, que ya está si copias la carpeta entera del juego.

### Controles táctiles y superposición

* Estilos de control: Clásico (flechas y pedales), Xbox y PlayStation (volante y botones) y dirección por inclinación.
* Un editor de diseño: mueve y cambia el tamaño de cada control y guarda diseños con nombre para cada modo.
* El HUD del juego en proporción en pantallas anchas y un editor que mueve sus partes.
* Mandos: Xbox, DualSense (con gatillos adaptativos) y GameSir, con vibración.
* Un menú superpuesto en los idiomas del juego, con el generador de fotogramas, límite de FPS e importación de drivers Vulkan.

### Compilar a mano

El builder ejecuta los mismos pasos que los scripts de este repositorio: `work_lift.ps1` enumera los pasos de
traducción (`scripts/`) y `android/` es un proyecto Gradle (`gradlew assembleRelease`) que espera el port de
Underground 2 junto a este (`config/nfsu2_source.txt` indica su commit). Los detalles del port están en
[docs/UPSTREAM_README.md](../UPSTREAM_README.md) y el código del builder en `builder/`
(`cmake -S builder -B builder/build -A x64`, luego `cmake --build builder/build --config Release`).

### Créditos

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): la recompilación, el entorno de ejecución para Android y el launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): el recompilador estático, con los parches del port de Underground 2.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 sobre Vulkan.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): el generador de fotogramas, que funciona con tu propio Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): drivers de GPU propios en Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): el HUD proporcional ([aviso](../../THIRD_PARTY_NOTICES.md)).
* Fuentes Saira y Pirata One (SIL Open Font License).

### Aviso legal

Need for Speed, Most Wanted y todos los nombres y materiales relacionados pertenecen a Electronic Arts Inc. Este es
un proyecto no oficial y sin ánimo de lucro para quienes tienen el juego. No contiene binarios, música, vídeos ni
modelos del juego; el builder solo funciona con una copia que tú aportas. El código escrito para este proyecto se
publica con licencia MIT; los componentes de terceros conservan sus propias licencias.
