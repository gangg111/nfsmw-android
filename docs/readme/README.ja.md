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
<b>日本語</b> ·
<a href="README.ko.md">한국어</a> ·
<a href="README.zh.md">中文</a> ·
<a href="README.th.md">ไทย</a>
</p>

### Android 版 Need for Speed Most Wanted

Need for Speed Most Wanted (2005) の Android ネイティブ移植版です。お手持ちの PC 版ゲームからビルドします。
`speed.exe` (バージョン 1.3) を C へ静的に再コンパイルするため、ゲームはネイティブの ARM64 コードとして動作し、
Direct3D 9 は DXVK で Vulkan に変換されます。エミュレーターも JIT も使いません。

このリポジトリは [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled) のフォークで、再コンパイルと Android ランタイムはそちらで作られました。
このフォークでは、作り直したタッチオーバーレイと、ゲームフォルダーをインストール可能な APK に変える
Windows 用プログラムを追加しています。ビルドには [Underground 2 の移植版](https://github.com/gangg111/nfsu2-android)
(Android 用 DXVK、フレーム生成、カスタム GPU ドライバー) も使い、ビルダーが自動で取得します。

ゲームファイルはここに一切含まれず、ダウンロードもされません。ゲームはご自身でお持ちのものが必要です。

### ビルダー

ビルダーは Windows 用の単一プログラムです。必要なツール (Android SDK、JDK、Git、Python) をダウンロードし、
お手持ちの `speed.exe` を変換して移植版をコンパイルし、ご自身の鍵で APK に署名します。

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. [Releases](https://github.com/gangg111/nfsmw-android/releases) から `NFSMW-Android-Builder.exe` をダウンロードします (タグ `builder-vX.Y.Z`)。
2. **ゲームフォルダー**: `speed.exe` バージョン 1.3 がある NFS Most Wanted のフォルダー。他のバージョンは受け付けません。
   ゲームのコードは DirectX 9 の `d3dx9_26.dll` を呼び出すため、ビルダーは Windows 内のコピーからこれも変換します。
   Windows にない場合は DirectX End-User Runtime をインストールしてください: `dxwebsetup.exe` はゲームフォルダーの
   `Redist\DirectX` にあります。
3. **作業フォルダー**: ツールとビルドの置き場所で、スペースを含まないパスにします。初回ビルドは約 13 GB の空きが必要で
   約 30 分かかり、2 回目以降は約 10 GB です (ゲームデータを APK に入れる場合はさらに約 6 GB)。
4. **APK にゲームデータ**:
   * **いいえ** (既定): 移植版だけの小さな APK。ゲームフォルダーはご自身でスマートフォン内部ストレージの `nfsmw`
     にコピーしてください。更新にもこちらが適しています: データなしの APK は以前のどのビルドにも上書きでき、
     スマートフォンにあるファイルはそのまま残ります。
   * **はい**: ゲームファイルを APK に入れ、初回起動時にスマートフォンへコピーします。
     APK はゲームと同じ大きさ (約 3 GB) になります。
5. **署名鍵**: 初回ビルドで作成され、`ドキュメント\NFSMW Android` に保存されます。コピーを取っておいてください
   (この行からバックアップできます)。Android は同じ鍵で署名された更新しかインストールしないため、
   鍵をなくすと次のインストール前にゲームをアンインストールする必要があります。
6. **アイコン**: 移植版のアイコン、またはご自身の PNG。
7. **診断**: ゲームのログをスマートフォンの `Download/NFSMW` に書き出すビルドで、不具合報告用です。
8. **Lossless.dll**: ゲーム内のフレーム生成には、ご自身の Lossless Scaling のファイルを指定します
   (タイトルバーの Steam ロゴでストアページが開きます)。このような APK は個人利用専用です:
   Lossless Scaling は有料ソフトです。
9. **ゲームの言語**: ゲーム起動時の言語を、お手持ちのコピーにある言語から選びます。**スマートフォンの言語**
   (既定) はスマートフォンに合わせ、ない場合は英語になります。

**ビルド** を押します。APK は `ドキュメント\NFSMW Android` に保存されます。ビルダーは起動時に新しいバージョンの
有無を確認します。

ビルダーはマウス、キーボード、コントローラー (Xbox, DualSense, DualShock 4, Switch Pro、DirectInput コントローラー) で操作できます:
十字キーか左スティックで移動、A か × で決定、B か ○ で戻る、Start でビルド。

### スマートフォン側

* Android 10 以降、64 ビット (arm64-v8a)、Vulkan 1.1 以降。
* 初回起動時にすべてのファイルへのアクセスを求めます: 内部ストレージの `nfsmw` からゲームを読み込みます。
* オンライン: ゲームのオンラインモード (EA Nation) は、終了した EA のサーバーではなくコミュニティサーバーに接続します。
* LAN レース: 参加はどのスマートフォンでもできます。ホストするには `speed.exe` と同じ PC インストールの
  `server.dll` が必要で、ゲームフォルダーを丸ごとコピーすれば含まれます。

### タッチ操作とオーバーレイ

* 操作スタイル: クラシック (矢印とペダル)、Xbox と PlayStation (ハンドルとボタン)、傾けて操作。
* レイアウトエディター: すべての操作ボタンを移動・拡大縮小し、モードごとに名前を付けて保存できます。
* ワイド画面でも比率が崩れないゲームの HUD と、その各部分を動かすエディター。
* コントローラー: Xbox、DualSense (アダプティブトリガー対応)、GameSir、振動対応。
* ゲームの言語で表示されるオーバーレイメニュー。フレーム生成、FPS 上限、Vulkan ドライバーの取り込み。

### 手動でビルドする

ビルダーはこのリポジトリのスクリプトと同じ手順を実行します: `work_lift.ps1` が変換手順 (`scripts/`) を並べ、
`android/` は Gradle プロジェクト (`gradlew assembleRelease`) で、隣に Underground 2 の移植版があることを前提と
します (`config/nfsu2_source.txt` にコミットを記載)。移植版の詳細は
[docs/UPSTREAM_README.md](../UPSTREAM_README.md)、ビルダーのソースは `builder/` にあります
(`cmake -S builder -B builder/build -A x64` の後に `cmake --build builder/build --config Release`)。

### クレジット

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): 再コンパイル、Android ランタイム、ランチャー。
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): 静的再コンパイラー。Underground 2 移植版のパッチを適用して使用。
* [DXVK](https://github.com/doitsujin/dxvk): Vulkan 上の Direct3D 9。
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): フレーム生成。ご自身の Lossless.dll で動作します。
* [libadrenotools](https://github.com/bylaws/libadrenotools): Adreno 向けカスタム GPU ドライバー。
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): 比率を保つ HUD ([通知](../../THIRD_PARTY_NOTICES.md))。
* Saira と Pirata One フォント (SIL Open Font License)。

### 法的事項

Need for Speed、Most Wanted、および関連するすべての名称と素材は Electronic Arts Inc. に帰属します。
本プロジェクトはゲーム所有者向けの非公式・非営利プロジェクトです。ゲームの実行ファイル、音楽、映像、モデルは
含まれず、ビルダーはご自身が用意したコピーでのみ動作します。本プロジェクトのために書かれたコードは MIT
ライセンスで公開され、第三者のコンポーネントはそれぞれのライセンスに従います。
