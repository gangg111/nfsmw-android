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
<a href="README.zh.md">中文</a> ·
<b>ไทย</b>
</p>

### Need for Speed Most Wanted สำหรับ Android

พอร์ตแบบเนทีฟของ Need for Speed Most Wanted (2005) สำหรับ Android ที่สร้างจากเกม PC ชุดของคุณเอง
`speed.exe` (เวอร์ชัน 1.3) ถูกคอมไพล์ใหม่แบบสแตติกเป็น C เกมจึงทำงานเป็นโค้ด ARM64 แบบเนทีฟ
และ Direct3D 9 ถูกแปลเป็น Vulkan ผ่าน DXVK ไม่มีอีมูเลเตอร์ ไม่มี JIT

รีโพนี้เป็น fork ของ [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled) ซึ่งเป็นผู้ทำการคอมไพล์ใหม่และสภาพแวดล้อมการทำงานบน Android
fork นี้เพิ่มโอเวอร์เลย์ระบบสัมผัสที่ปรับปรุงใหม่ และโปรแกรม Windows ที่เปลี่ยนโฟลเดอร์เกมของคุณให้เป็น APK
ที่ติดตั้งได้ การบิลด์ยังใช้ [พอร์ต Underground 2](https://github.com/gangg111/nfsu2-android)
(DXVK สำหรับ Android ตัวสร้างเฟรม และไดรเวอร์ GPU แบบกำหนดเอง) ซึ่งตัวบิลด์ดาวน์โหลดเอง

ที่นี่ไม่มีไฟล์เกมใด ๆ และไม่มีการดาวน์โหลดไฟล์เกม คุณต้องมีเกมชุดของคุณเอง

### ตัวบิลด์

ตัวบิลด์เป็นโปรแกรม Windows ตัวเดียว มันดาวน์โหลดเครื่องมือที่ต้องใช้ (Android SDK, JDK, Git, Python)
แปล `speed.exe` ของคุณ คอมไพล์พอร์ต และเซ็น APK ด้วยกุญแจของคุณเอง

<p align="center">
<img src="../images/builder-ui.png" alt="NFSMW Android Builder" width="560"/>
</p>

1. ดาวน์โหลด `NFSMW-Android-Builder.exe` จาก [Releases](https://github.com/gangg111/nfsmw-android/releases) (แท็ก `builder-vX.Y.Z`)
2. **โฟลเดอร์เกม**: โฟลเดอร์ NFS Most Wanted ที่มี `speed.exe` เวอร์ชัน 1.3 เวอร์ชันอื่นจะถูกปฏิเสธ
   โค้ดเกมเรียกใช้ `d3dx9_26.dll` ของ DirectX 9 ตัวบิลด์จึงแปลไฟล์นี้ด้วย จากสำเนาใน Windows
   ถ้า Windows ไม่มี ให้ติดตั้ง DirectX End-User Runtime: `dxwebsetup.exe` อยู่ในโฟลเดอร์เกม ใน `Redist\DirectX`
3. **โฟลเดอร์ทำงาน**: ที่เก็บเครื่องมือและผลการบิลด์ ต้องเป็นพาธที่ไม่มีช่องว่าง การบิลด์ครั้งแรกต้องมีพื้นที่ว่างประมาณ
   13 GB และใช้เวลาประมาณ 30 นาที ครั้งต่อไปประมาณ 10 GB (ถ้าใส่ข้อมูลเกมใน APK ต้องเพิ่มอีกประมาณ 6 GB)
4. **ข้อมูลเกมใน APK**:
   * **ไม่** (ค่าเริ่มต้น): APK ขนาดเล็กที่มีแค่พอร์ต คัดลอกโฟลเดอร์เกมไปที่ `nfsmw` ในหน่วยความจำภายใน
     ของโทรศัพท์เอง ตัวเลือกนี้เหมาะกับการอัปเดตด้วย: APK ที่ไม่มีข้อมูลติดตั้งทับบิลด์เก่าได้ทุกตัว
     และเก็บไฟล์ที่อยู่ในโทรศัพท์ไว้
   * **ใช่**: ไฟล์เกมถูกใส่ไว้ใน APK และคัดลอกไปยังโทรศัพท์เมื่อเปิดครั้งแรก
     APK จะใหญ่เท่าเกม (ประมาณ 3 GB)
5. **กุญแจเซ็น**: สร้างขึ้นตอนบิลด์ครั้งแรกและเก็บไว้ใน `เอกสาร\NFSMW Android` เก็บสำเนาไว้ด้วย
   (แถวนี้มีตัวเลือกสำรอง) Android ติดตั้งอัปเดตได้เฉพาะเมื่อเซ็นด้วยกุญแจเดียวกัน
   ถ้ากุญแจหายต้องถอนการติดตั้งเกมก่อนติดตั้งครั้งต่อไป
6. **ไอคอน**: ไอคอนของพอร์ต หรือไฟล์ PNG ของคุณเอง
7. **การวินิจฉัย**: บิลด์ที่เขียนบันทึกของเกมไว้ที่ `Download/NFSMW` ในโทรศัพท์ สำหรับรายงานปัญหา
8. **Lossless.dll**: สำหรับตัวสร้างเฟรมในเกม ให้ชี้ไปที่ไฟล์จาก Lossless Scaling ของคุณเอง
   (โลโก้ Steam ในแถบชื่อจะเปิดหน้าร้านค้า) APK แบบนี้ใช้ได้เฉพาะตัวคุณเอง:
   Lossless Scaling เป็นโปรแกรมที่ต้องซื้อ
9. **ภาษาของเกม**: ภาษาที่เกมเริ่มทำงาน เลือกจากภาษาที่สำเนาของคุณมี **ภาษาของโทรศัพท์**
   (ค่าเริ่มต้น) ใช้ตามโทรศัพท์ และถ้าไม่มีจะใช้ภาษาอังกฤษ

กด **บิลด์** APK จะถูกบันทึกไว้ที่ `เอกสาร\NFSMW Android` เมื่อเริ่มทำงาน ตัวบิลด์จะตรวจว่ามีเวอร์ชันใหม่กว่าหรือไม่

ใช้งานตัวบิลด์ได้ด้วยเมาส์ คีย์บอร์ด หรือจอย (Xbox, DualSense, DualShock 4, Switch Pro และจอย DirectInput): ปุ่มทิศทางหรือก้านซ้ายใช้เลื่อน
A หรือกากบาทเพื่อยืนยัน B หรือวงกลมเพื่อย้อนกลับ Start เพื่อบิลด์

### บนโทรศัพท์

* Android 10 ขึ้นไป 64 บิต (arm64-v8a) Vulkan 1.1 ขึ้นไป
* เมื่อเปิดครั้งแรก เกมจะขอสิทธิ์เข้าถึงไฟล์ทั้งหมด: เกมอ่านข้อมูลจาก `nfsmw` ในหน่วยความจำภายใน
* ออนไลน์: โหมดออนไลน์ของเกม (EA Nation) เชื่อมต่อกับเซิร์ฟเวอร์ของชุมชนแทนเซิร์ฟเวอร์ของ EA ที่ปิดไปแล้ว
* การแข่ง LAN: เข้าร่วมได้บนทุกโทรศัพท์ การเป็นเจ้าภาพต้องใช้ `server.dll` จากการติดตั้งบน PC ชุดเดียวกับ
  `speed.exe` ซึ่งจะมีอยู่แล้วถ้าคัดลอกทั้งโฟลเดอร์เกม

### การควบคุมแบบสัมผัสและโอเวอร์เลย์

* รูปแบบการควบคุม: คลาสสิก (ลูกศรและแป้น) Xbox และ PlayStation (พวงมาลัยและปุ่ม) และการเลี้ยวด้วยการเอียง
* ตัวแก้ไขเลย์เอาต์: ย้ายและปรับขนาดปุ่มควบคุมทุกปุ่ม และบันทึกเลย์เอาต์ที่ตั้งชื่อไว้สำหรับแต่ละโหมด
* HUD ของเกมที่คงสัดส่วนบนจอกว้าง และตัวแก้ไขที่ย้ายส่วนต่าง ๆ ของมัน
* จอยเกม: Xbox, DualSense (รองรับทริกเกอร์แบบปรับได้) และ GameSir พร้อมการสั่น
* เมนูโอเวอร์เลย์ในภาษาของเกม มีตัวสร้างเฟรม การจำกัด FPS และการนำเข้าไดรเวอร์ Vulkan

### บิลด์ด้วยตัวเอง

ตัวบิลด์ทำขั้นตอนเดียวกับสคริปต์ในรีโพนี้: `work_lift.ps1` แสดงขั้นตอนการแปล (`scripts/`) และ `android/`
เป็นโปรเจกต์ Gradle (`gradlew assembleRelease`) ที่ต้องมีพอร์ต Underground 2 วางอยู่ข้าง ๆ
(`config/nfsu2_source.txt` ระบุคอมมิตของมัน) รายละเอียดของพอร์ตอยู่ที่
[docs/UPSTREAM_README.md](../UPSTREAM_README.md) และซอร์สของตัวบิลด์อยู่ใน `builder/`
(`cmake -S builder -B builder/build -A x64` แล้วตามด้วย `cmake --build builder/build --config Release`)

### ขอบคุณ

* [codepdbh/nfsmwpc-recompiled](https://github.com/codepdbh/nfsmwpc-recompiled): การคอมไพล์ใหม่ สภาพแวดล้อมการทำงานบน Android และตัวเปิดเกม
* [pcrecomp](https://github.com/sp00nznet/pcrecomp): ตัวคอมไพล์ใหม่แบบสแตติก ใช้ร่วมกับแพตช์ของพอร์ต Underground 2
* [DXVK](https://github.com/doitsujin/dxvk): Direct3D 9 บน Vulkan
* [lsfg-vk](https://github.com/PancakeTAS/lsfg-vk) ([Android](https://github.com/FrankBarretta/lsfg-vk-android)): ตัวสร้างเฟรม ทำงานด้วย Lossless.dll ของคุณเอง
* [libadrenotools](https://github.com/bylaws/libadrenotools): ไดรเวอร์ GPU แบบกำหนดเองบน Adreno
* [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack): HUD แบบคงสัดส่วน ([ประกาศ](../../THIRD_PARTY_NOTICES.md))
* ฟอนต์ Saira และ Pirata One (SIL Open Font License)

### ข้อกฎหมาย

Need for Speed, Most Wanted และชื่อและเนื้อหาที่เกี่ยวข้องทั้งหมดเป็นของ Electronic Arts Inc. นี่เป็นโปรเจกต์
ที่ไม่เป็นทางการและไม่แสวงหากำไรสำหรับผู้ที่มีเกม ไม่มีไฟล์โปรแกรม เพลง วิดีโอ หรือโมเดลของเกม
ตัวบิลด์ทำงานกับสำเนาที่คุณจัดหาเองเท่านั้น โค้ดที่เขียนขึ้นสำหรับโปรเจกต์นี้เผยแพร่ภายใต้สัญญาอนุญาต MIT
ส่วนประกอบของบุคคลที่สามใช้สัญญาอนุญาตของตนเอง
