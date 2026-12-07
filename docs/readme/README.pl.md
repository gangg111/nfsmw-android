<p align="center">
<a href="../../README.md">English</a> ·
<b>Polski</b> ·
<a href="README.es.md">Español</a> ·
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

### Need for Speed Most Wanted na Androida

Natywny port Need for Speed Most Wanted (2005) na Androida, budowany z Twojej własnej kopii gry na PC.
`speed.exe` (wersja 1.3) jest statycznie rekompilowany do C, więc gra działa jako natywny kod ARM64,
a Direct3D 9 jest tłumaczony na Vulkan przez DXVK. Bez emulatora, bez JIT.

To repozytorium jest forkiem [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled), w którym powstały rekompilacja i środowisko uruchomieniowe na Androida.
Ten fork dokłada przerobioną nakładkę dotykową oraz program dla Windows, który zamienia Twój folder z grą
w instalowalny APK. Budowanie korzysta też z [portu Underground 2](https://github.com/gangg111/nfsu2-android)
(DXVK na Androida, generator klatek i własne sterowniki GPU), który builder pobiera sam.

Nigdzie tutaj nie ma plików gry i żadne nie są pobierane. Potrzebujesz własnej kopii gry.

### Builder

Builder to jeden program dla Windows. Pobiera potrzebne narzędzia (Android SDK, JDK, Git, Python),
tłumaczy Twój `speed.exe`, kompiluje port i podpisuje APK Twoim własnym kluczem.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. Pobierz `NFSMW-Android-Builder.exe` z [Releases](https://github.com/gangg111/nfsmw-android/releases) (tagi `builder-vX.Y.Z`).
2. **Folder gry**: folder NFS Most Wanted z `speed.exe` w wersji 1.3. Inne wersje są odrzucane.
   Kod gry woła `d3dx9_26.dll` z DirectX 9, więc builder tłumaczy też tę bibliotekę, z kopii w Windows.
   Jeśli Windows jej nie ma, zainstaluj DirectX End-User Runtime: `dxwebsetup.exe` jest w folderze gry,
   w `Redist\DirectX`.
3. **Folder roboczy**: tu trafiają narzędzia i pliki budowania, ścieżka bez spacji. Pierwsze budowanie
   potrzebuje około 13 GB wolnego miejsca i trwa około 30 minut, kolejne około 10 GB (z danymi gry w APK
   około 6 GB więcej).
4. **Dane gry w APK**:
   * **Nie** (domyślnie): mały APK z samym portem. Pliki gry skopiuj sam do folderu `nfsmw` w pamięci
     wewnętrznej telefonu. To też właściwy wybór przy aktualizacjach: APK bez danych instaluje się na każdą
     wcześniejszą wersję i zostawia pliki, które już są na telefonie.
   * **Tak**: pliki gry trafiają do APK i są kopiowane na telefon przy pierwszym uruchomieniu.
     APK jest wtedy tak duży jak gra (około 3 GB).
5. **Klucz podpisu**: powstaje przy pierwszym budowaniu i jest przechowywany w `Dokumenty\NFSMW Android`.
   Zrób kopię (wiersz oferuje kopię zapasową). Android instaluje aktualizację tylko z tym samym podpisem,
   więc utrata klucza oznacza odinstalowanie gry przed następną instalacją.
6. **Ikona**: ikona portu albo Twój własny plik PNG.
7. **Diagnostyka**: wersja, która zapisuje log gry w `Download/NFSMW` na telefonie, do zgłaszania błędów.
8. **Lossless.dll**: dla generatora klatek w grze wskaż plik z własnej kopii Lossless Scaling
   (logo Steam na pasku tytułu otwiera jego stronę w sklepie). Taki APK jest tylko do Twojego użytku:
   Lossless Scaling to płatny program.
9. **Język gry**: język, w którym gra startuje, spośród tych, które ma Twoja kopia. **Język telefonu**
   (domyślnie) idzie za telefonem, a gdy go nie ma, wybiera angielski.

Naciśnij **Buduj**. APK zostaje zapisany w `Dokumenty\NFSMW Android`. Builder przy starcie sprawdza,
czy jest jego nowsza wersja.

Builder obsługuje mysz, klawiaturę i pada (Xbox, DualSense, DualShock 4, Switch Pro i pady DirectInput): krzyżak albo lewa gałka przesuwa,
A lub Krzyżyk zatwierdza, B lub Kółko cofa, Start buduje.

### Na telefonie

* Android 10 lub nowszy, 64-bit (arm64-v8a), Vulkan 1.1 lub nowszy.
* Przy pierwszym uruchomieniu gra prosi o dostęp do wszystkich plików: czyta grę z folderu `nfsmw` w pamięci wewnętrznej.
* Online: tryb online gry (EA Nation) łączy się z serwerem społeczności zamiast z wyłączonymi serwerami EA.
* Wyścigi LAN: dołączanie działa na każdym telefonie. Hostowanie wymaga `server.dll` z tej samej instalacji
  na PC co `speed.exe`, a ten plik jest na miejscu, gdy kopiujesz cały folder gry.

### Sterowanie dotykowe i nakładka

* Style sterowania: Klasyczny (strzałki i pedały), Xbox i PlayStation (kierownica i przyciski) oraz sterowanie przechyłem.
* Edytor układu: przesuwaj i zmieniaj rozmiar każdej kontrolki, zapisuj nazwane układy dla każdego trybu.
* HUD gry w proporcjach na szerokich ekranach i edytor, który przesuwa jego elementy.
* Pady: Xbox, DualSense (z adaptacyjnymi spustami) i GameSir, z wibracjami.
* Menu nakładki w językach gry, z generatorem klatek, limitem FPS i importem sterowników Vulkan.

### Budowanie ręczne

Builder wykonuje te same kroki co skrypty w tym repozytorium: `work_lift.ps1` wypisuje kroki tłumaczenia
(`scripts/`), a `android/` to projekt Gradle (`gradlew assembleRelease`), który oczekuje portu Underground 2
obok tego (`config/nfsu2_source.txt` podaje jego commit). Szczegóły portu są w
[docs/UPSTREAM_README.md](../UPSTREAM_README.md), a źródło samego buildera w `builder/`
(`cmake -S builder -B builder/build -A x64`, potem `cmake --build builder/build --config Release`).

### Podziękowania

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): rekompilacja, środowisko uruchomieniowe na Androida i launcher.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): statyczny rekompilator, z łatkami portu Underground 2.
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 na Vulkanie.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): generator klatek, działający na Twoim własnym Lossless.dll.
* [libadrenotools](https://github.com/bylaws/libadrenotools): własne sterowniki GPU na Adreno.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): proporcjonalny HUD ([informacja](../../THIRD_PARTY_NOTICES.md)).
* Czcionki Saira i Pirata One (SIL Open Font License).

### Kwestie prawne

Need for Speed, Most Wanted oraz wszystkie powiązane nazwy i materiały należą do Electronic Arts Inc.
To nieoficjalny, niekomercyjny projekt dla posiadaczy gry. Nie zawiera plików wykonywalnych gry, muzyki,
filmów ani modeli; builder działa wyłącznie z kopią, którą sam dostarczysz. Kod napisany dla tego projektu
jest udostępniony na licencji MIT, komponenty zewnętrzne zachowują własne licencje.
