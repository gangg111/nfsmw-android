<p align="center">
<a href="../../README.md">English</a> ·
<a href="README.pl.md">Polski</a> ·
<a href="README.es.md">Español</a> ·
<a href="README.fr.md">Français</a> ·
<a href="README.de.md">Deutsch</a> ·
<a href="README.it.md">Italiano</a> ·
<a href="README.nl.md">Nederlands</a> ·
<a href="README.sv.md">Svenska</a> ·
<a href="README.da.md">Dansk</a> ·
<a href="README.ja.md">日本語</a> ·
<b>한국어</b> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Android용 Need for Speed Most Wanted

Need for Speed Most Wanted (2005)의 Android 네이티브 포트로, 직접 가진 PC판 게임으로 빌드합니다.
`speed.exe` (버전 1.3)를 C로 정적 재컴파일하므로 게임은 네이티브 ARM64 코드로 실행되고,
Direct3D 9은 DXVK를 통해 Vulkan으로 변환됩니다. 에뮬레이터도 JIT도 없습니다.

이 저장소는 [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled)의 포크로, 재컴파일과 Android 런타임은 그곳에서 만들어졌습니다.
이 포크는 새로 만든 터치 오버레이와 게임 폴더를 설치 가능한 APK로 바꿔 주는 Windows 프로그램을 더합니다.
빌드에는 [Underground 2 포트](https://github.com/gangg111/nfsu2-android)(Android용 DXVK, 프레임 생성기,
사용자 GPU 드라이버)도 쓰이며, 빌더가 직접 가져옵니다.

이곳에는 게임 파일이 전혀 포함되어 있지 않으며 다운로드되지도 않습니다. 게임은 직접 갖고 있어야 합니다.

### 빌더

빌더는 하나의 Windows 프로그램입니다. 필요한 도구(Android SDK, JDK, Git, Python)를 내려받고,
`speed.exe`를 변환하고, 포트를 컴파일한 뒤 사용자 고유의 키로 APK에 서명합니다.

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. [Releases](https://github.com/gangg111/nfsmw-android/releases)에서 `NFSMW-Android-Builder.exe`를 내려받습니다 (태그 `builder-vX.Y.Z`).
2. **게임 폴더**: `speed.exe` 버전 1.3이 있는 NFS Most Wanted 폴더. 다른 버전은 거부됩니다.
   게임 코드는 DirectX 9의 `d3dx9_26.dll`을 호출하므로, 빌더가 Windows에 있는 사본으로 이것도 변환합니다.
   Windows에 없다면 DirectX End-User Runtime을 설치하세요: `dxwebsetup.exe`는 게임 폴더의 `Redist\DirectX`에 있습니다.
3. **작업 폴더**: 도구와 빌드가 들어가는 곳으로, 공백 없는 경로여야 합니다. 첫 빌드는 약 13 GB의 여유 공간이
   필요하고 약 30분 걸리며, 이후에는 약 10 GB입니다 (게임 데이터를 APK에 넣으면 약 6 GB 더).
4. **APK에 게임 데이터**:
   * **아니요** (기본값): 포트만 담은 작은 APK. 게임 폴더는 직접 휴대폰 내부 저장소의 `nfsmw`에 복사하세요.
     업데이트에도 알맞습니다: 데이터 없는 APK는 이전 어느 빌드 위에도 설치되며 휴대폰에 있는 파일을 그대로 둡니다.
   * **예**: 게임 파일이 APK에 들어가고 처음 실행할 때 휴대폰으로 복사됩니다.
     APK는 게임만큼 커집니다 (약 3 GB).
5. **서명 키**: 첫 빌드 때 만들어져 `문서\NFSMW Android`에 보관됩니다. 사본을 보관하세요 (이 항목에서 백업할 수
   있습니다). Android는 같은 키로 서명된 업데이트만 설치하므로, 키를 잃으면 다음 설치 전에 게임을 제거해야 합니다.
6. **아이콘**: 포트의 아이콘 또는 직접 만든 PNG.
7. **진단**: 게임 로그를 휴대폰의 `Download/NFSMW`에 기록하는 빌드로, 버그 신고용입니다.
8. **Lossless.dll**: 게임 내 프레임 생성기를 쓰려면 직접 가진 Lossless Scaling의 파일을 지정하세요
   (제목 표시줄의 Steam 로고를 누르면 스토어 페이지가 열립니다). 이런 APK는 개인용으로만 써야 합니다:
   Lossless Scaling은 유료 프로그램입니다.
9. **게임 언어**: 게임이 시작할 때의 언어로, 가진 사본에 있는 언어 중에서 고릅니다. **휴대폰 언어**
   (기본값)는 휴대폰을 따르고, 없으면 영어를 씁니다.

**빌드**를 누르세요. APK는 `문서\NFSMW Android`에 저장됩니다. 빌더는 시작할 때 새 버전이 있는지 확인합니다.

빌더는 마우스, 키보드, 컨트롤러(Xbox, DualSense, DualShock 4, Switch Pro, DirectInput 컨트롤러)로 조작할 수 있습니다:
방향 패드나 왼쪽 스틱으로 이동, A 또는 X(크로스)로 확인, B 또는 원으로 뒤로, Start로 빌드.

### 휴대폰에서

* Android 10 이상, 64비트 (arm64-v8a), Vulkan 1.1 이상.
* 처음 실행할 때 모든 파일에 대한 접근 권한을 요청합니다: 내부 저장소의 `nfsmw`에서 게임을 읽습니다.
* 온라인: 게임의 온라인 모드(EA Nation)는 종료된 EA 서버 대신 커뮤니티 서버에 연결됩니다.
* LAN 레이스: 참가는 모든 휴대폰에서 됩니다. 방을 만들려면 `speed.exe`와 같은 PC 설치본의 `server.dll`이
  필요하며, 게임 폴더 전체를 복사하면 함께 들어갑니다.

### 터치 조작과 오버레이

* 조작 방식: 클래식(화살표와 페달), Xbox와 PlayStation(핸들과 버튼), 기울여서 조향.
* 레이아웃 편집기: 모든 조작 버튼을 옮기고 크기를 바꾸며, 모드마다 이름 붙인 레이아웃을 저장합니다.
* 와이드 화면에서도 비율이 맞는 게임 HUD와, 그 요소를 옮기는 편집기.
* 컨트롤러: Xbox, DualSense(적응형 트리거 지원), GameSir, 진동 지원.
* 게임 언어로 된 오버레이 메뉴. 프레임 생성기, FPS 제한, Vulkan 드라이버 가져오기.

### 직접 빌드하기

빌더는 이 저장소의 스크립트와 같은 단계를 실행합니다: `work_lift.ps1`이 변환 단계(`scripts/`)를 나열하고,
`android/`는 이 포트 옆에 Underground 2 포트가 있다고 가정하는 Gradle 프로젝트(`gradlew assembleRelease`)입니다
(`config/nfsu2_source.txt`에 커밋이 적혀 있습니다). 포트의 자세한 내용은
[docs/UPSTREAM_README.md](../UPSTREAM_README.md)에, 빌더 소스는 `builder/`에 있습니다
(`cmake -S builder -B builder/build -A x64` 다음 `cmake --build builder/build --config Release`).

### 감사의 말

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): 재컴파일, Android 런타임, 런처.
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): 정적 재컴파일러. Underground 2 포트의 패치와 함께 사용.
* [DXVK](https://github.com/doitsujin/dxvk): Vulkan 위의 Direct3D 9.
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): 프레임 생성기. 직접 가진 Lossless.dll로 동작합니다.
* [libadrenotools](https://github.com/bylaws/libadrenotools): Adreno용 사용자 GPU 드라이버.
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): 비율을 맞춘 HUD ([고지](../../THIRD_PARTY_NOTICES.md)).
* Saira와 Pirata One 글꼴 (SIL Open Font License).

### 법적 고지

Need for Speed, Most Wanted 및 관련된 모든 이름과 자료는 Electronic Arts Inc.에 속합니다. 이 프로젝트는
게임 소유자를 위한 비공식 비상업 프로젝트입니다. 게임 실행 파일, 음악, 영상, 모델을 포함하지 않으며,
빌더는 사용자가 직접 제공한 사본으로만 동작합니다. 이 프로젝트를 위해 작성된 코드는 MIT 라이선스로
배포되며, 제3자 구성 요소는 각자의 라이선스를 따릅니다.
