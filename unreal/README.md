# 近日点之后 · Past Perihelion / UE 5.8

[简体中文](#简体中文) · [English](#english) · [Build](#build) · [Checks](#checks)

[总装与舰体图册 / Shipyard and deck plans](Art/Prologue/Shipyard.md)

## 简体中文

本分支的系统预览请用 **Start-HD.cmd** 单独启动。主菜单「系统剖视」可旋转查看机电管路和六层舱室。试航按 V 切换舰背镜头和测距重建，D 令艏左、艉右喷口同时工作，放手后由另外两个喷口制动。碎石环事件自动衔接辐射前沿。高清序章长 4 分 46 秒，字幕默认关闭。

**[0.1.2「天穹」· 本地预览](RELEASE-012.md)**　「新的远航」从装配和序曲开始。「冰原开局」直接复苏船员。「子午线」从先遣船回电开始。远航和子午线分别自动保存。按 L 切换语言。「头盔记录」保留第一人称旧版。

[天穹机械与镜头](Art/Zenith/README.md) · [值班手册](试玩说明.txt) · [当前版本](RELEASE-012.md) · [故事](STORY.md) · [美术](ART.md) · [声音](Audio/README.md) · [鸿蒙移植](../harmony/Port.md)

![星舰主控接入应急电池舱](../docs/kepler/Power-zh.png)

### 工程入口

- [三舱监控](Source/PastPerihelion/PrismAftercare.cpp) 使用脚本与实机共用的 065、069、073 号舱。[数字排版](Source/PastPerihelion/PPGlyphRun.h)在绘制前确定字号。更改文字后运行 [TypeCase](Art/Prism/TypeCase.py) 检查字形。
- [结构与运动验证](Tests/KeplerContinuity.py) 检查压力门净空、泵舱破口、冰板、值守条件和镜头接缝。按[影片制作步骤](Art/Prologue/README.md)重建缓存。

- [游戏模式](Source/PastPerihelion/PPPilot.cpp) 默认启动 `APrismPawn` 和 `APrismHUD`。`-PPLegacy` 直接启动旧版。`-PPChinese`、`-PPEnglish` 可指定语言。
- [交互序章](Source/PastPerihelion/PrismJourney.h) 处理试航、受击、惯性导航和接线。影片段落之间的操作由玩家推进。游戏用片源不含烧录字幕。[剪辑表](Art/Prologue/PrismReel.py) 同时生成 Unreal 和 ArkTS 的字幕。
- [生存模拟](Source/PastPerihelion/PrismTide.cpp) 按每十分钟一拍计算资源、工时、天气和表决。[供暖推演](Source/PastPerihelion/PrismOutlook.h) 在状态副本中运行同一套规则，遇到新的船员决定即停止，玩家确认前不会更改档位。
- [冰原路线](Source/PastPerihelion/PrismRoutes.cpp) 避让地形和设施。[手动接驳](Source/PastPerihelion/PrismDrive.cpp) 验证车位及接近路线。[电池舱](Source/PastPerihelion/PrismReserve.cpp) 通过世界坐标投影让屏幕按钮与开关对齐。
- [存档](Source/PastPerihelion/PrismRecords.cpp) 使用 `PerihelionPrism009` 前缀，可回读同目录的旧版槽位。编辑器检查使用 `PrismVerificationOnly`。旧版只在自己的槽位里回读早期进度。
- [新场景制作](Art/Prism/README.md) · [开场影片制作](Art/Prologue/README.md)。编译已提交的资产无需安装 Blender、FL Studio 或生图模型。

### 编译与测试

Windows 使用 PowerShell 7、Visual Studio 2022 C++ 工具链和 UE 5.8。按下方 [Build](#build) 执行，将 `$ue` 设为本机引擎目录。Android 另需对应的 JDK、SDK 和 NDK。横屏 ARM64、ASTC 测试 APK 使用开发环境的测试签名。鸿蒙版本采用独立工程和原生播放器，详见[移植文档](../harmony/)。请保留 Geometry、Typography 的 UFS 目录以及 Acoustics、Prism 的 Cook 设置。

源码自带六段 1920 × 804 的 `*_HD.mp4` 和旧版 `Vigil.mp4`。预览只使用本次 HD 剪辑，不加载旧版 4K 包。高清预览在 Windows 上优先使用系统播放器，解码失败时可自动尝试一次 Electra。使用 `-PPElectra` 可直接指定 Electra。「设置 → 显示与语言 → 航行记录」可在自动、高清与文字之间选择。文字模式可自由翻页，在当前页存档后能从该页继续。完整版本运行时可加 `-PPCompact` 强制使用高清版。`-PPSystemVideo` 选择 Windows 系统播放器，供排障使用。输出在 `ReleaseBuild/0.1.2`，便携压缩包位于本目录。[打包脚本](PortableNotes.ps1)将[试玩指南](Playtest.md)放在解压目录最外层，保留离线署名和许可。

[Checks](#checks) 给出规则、工地、整局、触控、影片和画面验证命令。`PrismPhoto` 后期机位使用隔离的示例进度。`PrismWatch` 通过实际游戏指令从自检推进，分别尝试独自留守和唤醒林娜后南下。`PrismMedia` 逐段播放，`PrismTransport` 检查读档续播及手动试航。`PrismMeeting` 用预先修通的走廊，实际接通供电和生命维持、复苏后两名船员，抓取两次见面和南侧冰裂缝。触控检查使用投影后的按钮坐标，在编辑器内模拟接触，移动设备仍需单独验收。截图保存在 `Saved/Screenshots`。

测播放节奏时，把 `PrismMedia -Ink` 和 `PrismMedia -Timing` 分两次运行。前者会在每句字幕中间同步保存一张图，耗时会影响播放。后者关闭截图，按卷报告游戏更新间隔的中位数、95 和 99 百分位、峰值、超过 50 毫秒的次数以及两次媒体时钟更新之间的最大间隔，单位为毫秒。`wall` 和 `clock` 是片内实时时长和媒体时长，单位为秒，起播缓冲和交接另计。此项无法测量屏幕实际显示了多少张不同画面。

由 ZKD-YXQG 主导，OpenAI GPT（Codex）辅助开发。[授权范围](../LICENSES/) · [脱敏对话](../docs/dialogue/)

## English

Launch **Start-HD.cmd** for this study's independent profile. Open **Ship systems** to inspect the installed machinery, service circuits and six decks. V alternates between the dorsal lens and range reconstruction. D fires bow port and aft starboard, then the opposite pair fires on release. Debris handling leads directly into the radiation front. The HD prologue runs 4 min 46 s with captions off by default.

**[0.1.2 Zenith · Local preview](RELEASE-012.md#english)**　New voyage starts with assembly and the overture. Cold start opens crew revival. Meridian opens the pioneers’ call. Voyage and Meridian have independent autosaves. L changes language. Helmet archive retains the earlier first-person mode.

[Zenith cameras and machinery](Art/Zenith/README.md#english) · [Watch manual](Controls.en.txt) · [Release notes](RELEASE-012.md) · [Story](STORY.md) · [Art](ART.md) · [Sound](Audio/README.md) · [HarmonyOS](../harmony/README.md)

![The AI routes a reserve bank to cabin heat](../docs/kepler/Power-en.png)

### Entry points

- The [three-camera feed](Source/PastPerihelion/PrismAftercare.cpp) uses the same numbered berths as the film. [Glyph runs](Source/PastPerihelion/PPGlyphRun.h) resolve font size before rasterisation. Run [TypeCase](Art/Prism/TypeCase.py) after changing text.
- [Continuity checks](Tests/KeplerContinuity.py) cover interlock clearance, pump damage, displaced ice, wake conditions and camera splices. The [film guide](Art/Prologue/README.md) explains the cache rebuild.

- [Game mode](Source/PastPerihelion/PPPilot.cpp) starts `APrismPawn` and `APrismHUD`. `-PPLegacy` opens the older campaign directly. `-PPChinese` and `-PPEnglish` select the language.
- [Journey](Source/PastPerihelion/PrismJourney.h) covers trials, impacts, inertial guidance and routing. Player input advances the story between reels. The game draws captions separately. The [edit list](Art/Prologue/PrismReel.py) generates matching text for Unreal and ArkTS.
- [Simulation](Source/PastPerihelion/PrismTide.cpp) updates resources, work, weather and votes every ten local minutes. The [heat outlook](Source/PastPerihelion/PrismOutlook.h) advances a copy of the same state. It stops for decisions and leaves the real settings untouched until confirmation.
- [Routes](Source/PastPerihelion/PrismRoutes.cpp) avoid terrain and structures. [Direct control](Source/PastPerihelion/PrismDrive.cpp) checks parking places and approach lanes. [Reserve cells](Source/PastPerihelion/PrismReserve.cpp) project physical switches into the HUD for input.
- [Save files](Source/PastPerihelion/PrismRecords.cpp) use `PerihelionPrism009` and can read old slots in the same profile. Editor checks use `PrismVerificationOnly`. The older campaign reads earlier progress in its own slots.
- [New scene production](Art/Prism/README.md) · [Film production](Art/Prologue/README.md). Building the included assets requires no Blender, FL Studio or image generator.

### Building and testing

Use PowerShell 7, the Visual Studio 2022 C++ toolchain and UE 5.8 on Windows. Set `$ue` to your engine folder in [Build](#build). Android also requires compatible JDK, SDK and NDK installations. The landscape ARM64 ASTC preview APK uses a development test signature. [HarmonyOS](../harmony/) uses a separate project and native player. Keep Geometry and Typography staged as UFS and include Acoustics and Prism in the cook.

The source tree includes six 1920 × 804 `*_HD.mp4` reels plus `Vigil.mp4` for the archive. This preview uses the new HD cut. Keep old UHD packs separate. Windows uses Media Foundation for HD with a single fallback to Electra. Use `-PPElectra` to force Electra. Settings → Flight log lets you choose automatic, HD or text playback. The reader bookmarks the current page when you save. Use `-PPCompact` to force HD playback. `-PPSystemVideo` requests the Windows system backend for troubleshooting. The archive target is `ReleaseBuild/0.1.2`. The portable zip is written here. [Portable notes](PortableNotes.ps1) put the [playtest guide](Playtest.md) at the root of each archive with offline credits and licenses.

[Checks](#checks) covers the rules, worksites, complete campaigns, touch, playback and image checks. Late-game `PrismPhoto` shots use isolated fixtures. `PrismWatch` drives normal game orders from diagnostics, trying the solo outpost and a trek with Lina. `PrismMedia` plays all reels. `PrismTransport` checks resume and manual flight. `PrismMeeting` starts with a repaired corridor and connects Power and Life Support to wake the remaining crew. It captures both greetings and the southern ice fault. Touch checks exercise projected button positions in the editor. Physical device testing is separate. Screenshots go to `Saved/Screenshots`.

Run `PrismMedia -Ink` separately from `PrismMedia -Timing`. The first pass synchronously saves an image at the midpoint of each caption, which affects playback. The second disables captures and reports per-reel game tick intervals in milliseconds (median, 95th and 99th percentiles, maximum and count above 50 ms). It also reports the longest gap between media clock updates. The `wall` and `clock` spans are in seconds and exclude startup buffering and handoff. This check cannot count distinct pictures shown on a physical display.

Directed by ZKD-YXQG with development assistance from OpenAI GPT (Codex). [License scope](../LICENSES/) · [Redacted conversations](../docs/dialogue/README.en.md)

## Build

```powershell
$ue = 'D:/Unreal/UE_5.8'
./Compile.ps1 -Engine $ue
# 本地高清试玩输出 / Windows HD preview in ReleaseBuild/0.1.2/Win64
./Package.ps1 -Platform Win64 -Engine $ue -HDOnly
./Bundle.ps1 -HD
# Android is an experimental build target only.
# ./Package.ps1 -Platform Android -Engine $ue
```

## Checks

[子午线制作与验收 / Meridian checks](../docs/project/MERIDIAN.md) · [接力验收 / Relay](../docs/project/RELAY.md) · [镜头和装配 / Shot and assembly checks](Art/Prologue/Shipyard.md)


[资源检查](Tests/PrismAssets.py) 会核对两端字幕、几何文件、声效素材和高清片段。加 `--plates D:/Prism/External` 可校验外部美术输入。Windows [成品检查](Tests/PrismInstall.ps1) 从压缩包的实际启动器进入，检查 36 个离屏画面与媒体轨。加 `-Root` 可指定解压目录。脚本新建测试目录，停用存档读取和写入。工程自带高清片段。仅完整版需要 `-RequireMaster` 及 `--master`。

[Asset checks](Tests/PrismAssets.py) verify subtitles on both platforms, geometry, effect sources and compact reels. Use `--plates D:/Prism/External` for the optional original art inputs. The [Windows installation check](Tests/PrismInstall.ps1) exercises the real launcher, 36 offscreen views and all six streams. Pass `-Root` for an extracted build. This check uses a fresh profile with save slots disabled. Use `-RequireMaster` and `--master` only for the full version.

```powershell
python Tests/PrismAssets.py
python Tests/MeridianAssets.py
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Proof
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Branches
python Tests/KeplerContinuity.py
./Tests/PrismPlay.ps1 -Mode PrismPhoto -Gallery Cabin -Width 1280 -Height 720 -Ink -Large
python Tests/KeplerTypeAudit.py Saved/Cabin.log --strict
# 比较场景分辨率下的实际字形 / Compare text at two 3D resolutions (NumPy, Pillow).
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismPhoto -Gallery Native -Width 1920 -Height 1080 -Ink -English
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismPhoto -Gallery Half -Width 1920 -Height 1080 -Ink -English -ScenePercent 50
python Tests/KeplerPixels.py Saved/Native.log Saved/Half.log
./Tests/PrismPlay.ps1 -Mode PrismMedia -Gallery Readback -Width 1920 -Height 1080 -Ink -English -Compact
python Tests/KeplerTypeAudit.py Saved/Readback.log --strict --language en
./Tests/PrismRules.ps1
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismCheck -Gallery Commands
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismRoute -Gallery Docking
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Outpost
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Trek -Pair -English
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismTouch -Gallery Contact -Width 1400 -Height 1050 -English
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismBook -Gallery Transcripts -Ink -Large
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMeeting -Gallery Greetings -Ink -MobilePreview -Large
python Tests/KeplerTypeAudit.py Saved/Transcripts.log --strict --transcript zh
python Tests/KeplerTypeAudit.py Saved/Greetings.log --strict
# Optional, 696 new PNG frames in a fresh directory. Allow 3 GB.
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMeeting -Motion -Gallery FirstMeeting -Width 1920 -Height 1080
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismStereo -Gallery Panning
python Audio/CheckPrismStereo.py
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismPhoto -Gallery Scenes -Width 1920 -Height 1080
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismTransport -Gallery Resume -Compact -Audio
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery Reels -Width 3840 -Height 2160 -MediaRate 60 -Audio
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery MobileReels -Compact -English -Audio
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery CueSheet -Width 3840 -Height 2160 -MediaRate 60 -Large -Ink
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery Playback -Width 3840 -Height 2160 -MediaRate 60 -Large -Timing
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismMedia -Gallery HandheldTiming -Compact -English -Width 1280 -Height 720 -MediaRate 60 -Large -Timing
./Tests/PrismInstall.ps1 -Compact
./Tests/PrismInstall.ps1 -Compact -English
python Tests/PrismArchive.py PastPerihelion-0.1.2-Win64-HD.zip
./EquatorCheck.ps1 -Engine $ue
./Traverse.ps1 -Engine $ue
```
