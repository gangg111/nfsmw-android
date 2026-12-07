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
<a href="README.ko.md">한국어</a> ·
<b>中文</b> ·
<a href="README.th.md">ไทย</a>
</p>

### Android 版 Need for Speed Most Wanted

Need for Speed Most Wanted (2005) 的 Android 原生移植版，由你自己的 PC 版遊戲建置而成。
`speed.exe` (1.3 版) 會靜態重新編譯為 C，因此遊戲以原生 ARM64 程式碼執行，
Direct3D 9 則透過 DXVK 轉譯為 Vulkan。沒有模擬器，也沒有 JIT。

本儲存庫是 [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled) 的分支，重新編譯與 Android 執行環境都出自該專案。
本分支加入了重新設計的觸控覆蓋層，以及一個把你的遊戲資料夾轉成可安裝 APK 的 Windows 程式。
建置時還會用到 [Underground 2 移植版](https://github.com/gangg111/nfsu2-android)
(Android 版 DXVK、影格生成器與自訂 GPU 驅動程式)，由建置工具自行取得。

這裡不包含任何遊戲檔案，也不會下載任何遊戲檔案。你需要擁有自己的遊戲副本。

### 建置工具

建置工具是單一的 Windows 程式。它會下載所需工具 (Android SDK、JDK、Git、Python)，
轉譯你的 `speed.exe`、編譯移植版，並用你自己的金鑰簽署 APK。

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. 從 [Releases](https://github.com/gangg111/nfsmw-android/releases) 下載 `NFSMW-Android-Builder.exe` (標籤 `builder-vX.Y.Z`)。
2. **遊戲資料夾**：含有 1.3 版 `speed.exe` 的 NFS Most Wanted 資料夾。其他版本會被拒絕。
   遊戲程式碼會呼叫 DirectX 9 的 `d3dx9_26.dll`，因此建置工具也會從 Windows 內的副本轉譯它。
   若 Windows 沒有此檔，請安裝 DirectX End-User Runtime：`dxwebsetup.exe` 位於遊戲資料夾的 `Redist\DirectX`。
3. **工作資料夾**：存放工具與建置結果的位置，路徑不可含空格。首次建置約需 13 GB 可用空間、約 30 分鐘，
   之後約 10 GB (若把遊戲資料放進 APK，約再多 6 GB)。
4. **APK 內含遊戲資料**：
   * **否** (預設)：只有移植版的小型 APK。請自行把遊戲資料夾複製到手機內部儲存空間的 `nfsmw`。
     這也是更新時的正確選擇：不含資料的 APK 可覆蓋安裝在任何舊版上，並保留手機上已有的檔案。
   * **是**：遊戲檔案會放進 APK，並在首次啟動時複製到手機。
     APK 會和遊戲一樣大 (約 3 GB)。
5. **簽署金鑰**：首次建置時產生，保存在 `文件\NFSMW Android`。請保留一份副本 (此列提供備份)。
   Android 只會安裝以相同金鑰簽署的更新，遺失金鑰就必須先解除安裝遊戲才能再次安裝。
6. **圖示**：移植版的圖示，或你自己的 PNG。
7. **診斷**：會把遊戲記錄寫到手機 `Download/NFSMW` 的建置版本，用於回報錯誤。
8. **Lossless.dll**：要使用遊戲內的影格生成器，請指定你自己的 Lossless Scaling 檔案
   (標題列的 Steam 標誌會開啟其商店頁面)。這樣的 APK 僅供個人使用：
   Lossless Scaling 是付費軟體。
9. **遊戲語言**：遊戲啟動時的語言，從你的副本所含的語言中選擇。**手機語言**
   (預設) 會跟隨手機，若沒有則使用英文。

按下 **建置**。APK 會存到 `文件\NFSMW Android`。建置工具啟動時會檢查是否有新版本。

建置工具可用滑鼠、鍵盤或手把操作 (Xbox, DualSense, DualShock 4, Switch Pro 與 DirectInput 手把)：方向鍵或左搖桿移動，
A 或叉鍵確認，B 或圓圈鍵返回，Start 開始建置。

### 手機端

* Android 10 或更新版本，64 位元 (arm64-v8a)，Vulkan 1.1 或更新版本。
* 首次啟動時遊戲會要求存取所有檔案：它會從內部儲存空間的 `nfsmw` 讀取遊戲。
* 線上：遊戲的線上模式 (EA Nation) 會連到社群伺服器，而不是已關閉的 EA 伺服器。
* 區域網路賽：任何手機都能加入。要主持比賽，需要與 `speed.exe` 同一份 PC 安裝的 `server.dll`，
  只要複製整個遊戲資料夾就會有。

### 觸控操作與覆蓋層

* 操作風格：經典 (方向鍵與踏板)、Xbox 與 PlayStation (方向盤與按鈕)，以及傾斜轉向。
* 版面編輯器：移動並縮放每個操作元件，並為每種模式儲存具名版面。
* 在寬螢幕上保持比例的遊戲 HUD，以及可移動其各部分的編輯器。
* 手把：Xbox、DualSense (支援自適應扳機) 與 GameSir，支援震動。
* 以遊戲語言顯示的覆蓋選單，含影格生成器、FPS 上限與 Vulkan 驅動程式匯入。

### 手動建置

建置工具執行的步驟與本儲存庫中的腳本相同：`work_lift.ps1` 列出轉譯步驟 (`scripts/`)，`android/` 是 Gradle
專案 (`gradlew assembleRelease`)，並預期 Underground 2 移植版就放在旁邊 (`config/nfsu2_source.txt` 寫明其提交)。
移植版的詳細說明見 [docs/UPSTREAM_README.md](../UPSTREAM_README.md)，建置工具的原始碼在 `builder/`
(`cmake -S builder -B builder/build -A x64`，接著 `cmake --build builder/build --config Release`)。

### 致謝

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled)：重新編譯、Android 執行環境與啟動器。
* [pcrecomp](https://github.com/sp00nznet/pcrecomp)：靜態重新編譯器，搭配 Underground 2 移植版的修補程式使用。
* [DXVK](https://github.com/doitsujin/dxvk)：在 Vulkan 上執行的 Direct3D 9。
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android))：影格生成器，使用你自己的 Lossless.dll 執行。
* [libadrenotools](https://github.com/bylaws/libadrenotools)：Adreno 上的自訂 GPU 驅動程式。
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack)：等比例 HUD ([聲明](../../THIRD_PARTY_NOTICES.md))。
* Saira 與 Pirata One 字型 (SIL Open Font License)。

### 法律聲明

Need for Speed、Most Wanted 以及所有相關名稱與素材皆屬於 Electronic Arts Inc.。本專案是為遊戲擁有者製作的
非官方、非商業專案，不包含任何遊戲執行檔、音樂、影片或模型；建置工具只會使用你自行提供的副本。
為本專案撰寫的程式碼以 MIT 授權釋出，第三方元件保留其各自的授權。
