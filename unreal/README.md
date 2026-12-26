# 近日点之后 · Past Perihelion / UE 5.8

[简体中文](#简体中文) · [English](#english) · [Build](#build) · [Checks](#checks)

## 简体中文

**[0.0.7 棱镜](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7)** 是公开测试版。玩家扮演星舰主控智能。首轮建议从「新的远航」进入，想直接调度资源可选「冰原开局」。按 **L** 切换语言。原来的第一人称任务保留在「头盔记录」。两种玩法分开保存进度。

[值班手册](试玩说明.txt) · [当前版本](RELEASE-007.md) · [故事](STORY.md) · [美术](ART.md) · [声音](Audio/README.md) · [鸿蒙移植](../harmony/Port.md)

![星舰主控接入应急电池舱](../docs/prism/Power.png)

### 工程入口

- [游戏模式](Source/PastPerihelion/PPPilot.cpp) 默认启动 `APrismPawn` 和 `APrismHUD`。`-PPLegacy` 直接启动旧版。`-PPChinese`、`-PPEnglish` 可指定语言。
- [交互序章](Source/PastPerihelion/PrismJourney.h) 处理试航、受击、惯性导航和接线。影片段落之间的操作由玩家推进。游戏用片源不含烧录字幕。[剪辑表](Art/Prologue/PrismReel.py) 同时生成 Unreal 和 ArkTS 的字幕。
- [生存模拟](Source/PastPerihelion/PrismTide.cpp) 按每十分钟一拍计算资源、工时、天气和表决。[供暖推演](Source/PastPerihelion/PrismOutlook.h) 在状态副本中运行同一套规则，遇到新的船员决定即停止，玩家确认前不会更改档位。
- [冰原路线](Source/PastPerihelion/PrismRoutes.cpp) 避让地形和设施。[手动接驳](Source/PastPerihelion/PrismDrive.cpp) 验证车位及接近路线。[电池舱](Source/PastPerihelion/PrismReserve.cpp) 通过世界坐标投影让屏幕按钮与开关对齐。
- [存档](Source/PastPerihelion/PrismRecords.cpp) 使用 `PerihelionPrism007` 前缀。编辑器检查使用 `PrismVerificationOnly`。旧版只在自己的槽位里回读早期进度。
- [新场景制作](Art/Prism/README.md) · [开场影片制作](Art/Prologue/README.md)。编译已提交的资产无需安装 Blender、FL Studio 或生图模型。

### 编译与测试

Windows 使用 PowerShell 7、Visual Studio 2022 C++ 工具链和 UE 5.8。按下方 [Build](#build) 执行，将 `$ue` 设为本机引擎目录。Android 另需对应的 JDK、SDK 和 NDK。横屏 ARM64、ASTC 测试 APK 使用开发环境的测试签名。鸿蒙版本采用独立工程和原生播放器，详见[移植文档](../harmony/)。请保留 Geometry、Typography 的 UFS 目录以及 Acoustics、Prism 的 Cook 设置。

源码自带六段 1920 × 804 的 `*_HD.mp4` 和旧版 `Vigil.mp4`。Windows 完整版制作时，将六段对应的 `*_4K.mp4` 放入 `Saved/PrismReels`，用 `-RequireMaster` 要求打包前确认齐全。「设置 → 航行记录」可在自动、高清与文字之间选择。文字模式可自由翻页，在当前页存档后能从该页继续。完整版本运行时可加 `-PPCompact` 强制使用高清版。`-PPSystemVideo` 选择 Windows 系统播放器，供排障使用。输出在 `ReleaseBuild/0.0.7`，便携压缩包位于本目录。

[Checks](#checks) 给出规则、工地、整局、触控、影片和画面验证命令。`PrismPhoto` 后期机位使用隔离的示例进度。`PrismWatch` 通过实际游戏指令从自检推进，分别尝试独自留守和唤醒林娜后南下。`PrismMedia` 逐段播放，`PrismTransport` 检查读档续播及手动试航。触控检查使用投影后的按钮坐标，在编辑器内模拟接触，移动设备仍需单独验收。截图保存在 `Saved/Screenshots`。

由 ZKD-YXQG 主导，OpenAI GPT（Codex）辅助开发。[授权范围](../LICENSES/) · [脱敏对话](../docs/dialogue/)

## English

**[0.0.7 Prism](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7)** is a public playtest. Play as the primary AI of a starship. Choose **New voyage** for the story or **Cold start** to command the crash site immediately. **L** switches language. **Helmet archive** keeps the original first-person campaign in separate save slots.

[Watch manual](Controls.en.txt) · [Release notes](RELEASE-007.md) · [Story](STORY.md) · [Art](ART.md) · [Sound](Audio/README.md) · [HarmonyOS](../harmony/README.md)

![The AI routes a reserve bank to cabin heat](../docs/prism/Power.png)

### Entry points

- [Game mode](Source/PastPerihelion/PPPilot.cpp) starts `APrismPawn` and `APrismHUD`. `-PPLegacy` opens the older campaign directly. `-PPChinese` and `-PPEnglish` select the language.
- [Journey](Source/PastPerihelion/PrismJourney.h) covers trials, impacts, inertial guidance and routing. Player input advances the story between reels. The game draws captions separately. The [edit list](Art/Prologue/PrismReel.py) generates matching text for Unreal and ArkTS.
- [Simulation](Source/PastPerihelion/PrismTide.cpp) updates resources, work, weather and votes every ten local minutes. The [heat outlook](Source/PastPerihelion/PrismOutlook.h) advances a copy of the same state. It stops for decisions and leaves the real settings untouched until confirmation.
- [Routes](Source/PastPerihelion/PrismRoutes.cpp) avoid terrain and structures. [Direct control](Source/PastPerihelion/PrismDrive.cpp) checks parking places and approach lanes. [Reserve cells](Source/PastPerihelion/PrismReserve.cpp) project physical switches into the HUD for input.
- [Save files](Source/PastPerihelion/PrismRecords.cpp) use `PerihelionPrism007`. Editor checks use `PrismVerificationOnly`. The older campaign reads earlier progress in its own slots.
- [New scene production](Art/Prism/README.md) · [Film production](Art/Prologue/README.md). Building the included assets requires no Blender, FL Studio or image generator.

### Building and testing

Use PowerShell 7, the Visual Studio 2022 C++ toolchain and UE 5.8 on Windows. Set `$ue` to your engine folder in [Build](#build). Android also requires compatible JDK, SDK and NDK installations. The landscape ARM64 ASTC preview APK uses a development test signature. [HarmonyOS](../harmony/) uses a separate project and native player. Keep Geometry and Typography staged as UFS and include Acoustics and Prism in the cook.

The source tree includes six 1920 × 804 `*_HD.mp4` reels plus `Vigil.mp4` for the archive. For the full Windows build, put all six matching `*_4K.mp4` files in `Saved/PrismReels` and require them with `-RequireMaster`. Settings → Flight log lets you choose automatic, HD or text playback. The reader bookmarks the current page when you save. Use `-PPCompact` to force HD playback. `-PPSystemVideo` requests the Windows system backend for troubleshooting. The archive target is `ReleaseBuild/0.0.7`. The portable zip is written here.

[Checks](#checks) covers the rules, worksites, complete campaigns, touch, playback and image checks. Late-game `PrismPhoto` shots use isolated fixtures. `PrismWatch` drives normal game orders from diagnostics, trying the solo outpost and a trek with Lina. `PrismMedia` plays all reels. `PrismTransport` checks resume and manual flight. Touch checks exercise projected button positions in the editor. Physical device testing is separate. Screenshots go to `Saved/Screenshots`.

Directed by ZKD-YXQG with development assistance from OpenAI GPT (Codex). [License scope](../LICENSES/) · [Redacted conversations](../docs/dialogue/README.en.md)

## Build

```powershell
$ue = 'D:/Unreal/UE_5.8'
./Compile.ps1 -Engine $ue
# Full local Windows build. Omit -RequireMaster for source builds with HD only.
./Package.ps1 -Platform Win64 -Engine $ue -RequireMaster
./Bundle.ps1
# Optional second, smaller archive built from the same directory.
./Bundle.ps1 -HD
./Package.ps1 -Platform Android -Engine $ue
```

## Checks

[资源检查](Tests/PrismAssets.py) 会核对两端字幕、几何文件、声效素材和高清片段。加 `--plates D:/Prism/External` 可校验外部美术输入。Windows [成品检查](Tests/PrismInstall.ps1) 从压缩包的实际启动器进入，检查 11 个离屏画面与媒体轨。加 `-Root` 可指定解压目录。脚本新建测试目录，停用存档读取和写入。工程自带高清片段。仅完整版需要 `-RequireMaster` 及 `--master`。

[Asset checks](Tests/PrismAssets.py) verify subtitles on both platforms, geometry, effect sources and compact reels. Use `--plates D:/Prism/External` for the optional original art inputs. The [Windows installation check](Tests/PrismInstall.ps1) exercises the real launcher, eleven offscreen views and all six streams. Pass `-Root` for an extracted build. This check uses a fresh profile with save slots disabled. Use `-RequireMaster` and `--master` only for the full version.

```powershell
python Tests/PrismAssets.py
./Tests/PrismRules.ps1
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismCheck -Gallery Commands
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismRoute -Gallery Docking
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Outpost
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Trek -Pair -English
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismTouch -Gallery Contact -Width 1400 -Height 1050 -English
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismBook -Gallery Transcripts
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismStereo -Gallery Panning
python Audio/CheckPrismStereo.py
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismPhoto -Gallery Scenes -Width 1920 -Height 1080
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismTransport -Gallery Resume -Compact -Audio
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery Reels -Width 3840 -Height 2160 -MediaRate 60 -Audio
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery MobileReels -Compact -English -Audio
./Tests/PrismInstall.ps1 -RequireMaster
./Tests/PrismInstall.ps1 -Compact -English
python Tests/PrismArchive.py PastPerihelion-0.0.7-Win64.zip --master
python Tests/PrismArchive.py PastPerihelion-0.0.7-Win64-HD.zip
./EquatorCheck.ps1 -Engine $ue
./Traverse.ps1 -Engine $ue
```
