# 0.0.7 棱镜 · Prism playtest report

2026-12-26 · [简体中文](#简体中文) · [English](#english) · [复现步骤 / Reproduction](RELEASE.md)

## 简体中文

当前版将「新的远航」和「冰原开局」接入同一套生存规则。「头盔记录」保留原先的独立进度。以下按测试方式区分覆盖范围。

| 测试方式 | 已检查的内容 | 结果 |
| --- | --- | --- |
| [独立 C++ 规则](../../unreal/Tests/PrismRules.cpp) | 96 条可通关流程、失败及边界条件 | 407,193 次断言通过。模拟运行不包含渲染和音频 |
| [UE 编辑器操作](../../unreal/Tests/PrismPlay.ps1) | 默认留守、唤醒林娜后南下 | 两条路线各通过 493 步检查，覆盖存读与尾声 |
| [UE 触控回归](../../unreal/Source/PastPerihelion/PrismTap.inc) | 1520 × 960 英文移动预览、1400 × 920 中文移动预览、1920 × 1080 中文桌面 | 各 59 步。包含短按、长按取消、双指旋转、缩放后抬手、工地名称与相机按钮避让 |
| Windows 解压启动 | 完整版、高清版、高清版叠加 4K 影片包 | 三次各 11 步。读取实际媒体的分辨率、音轨和首帧，经过自检到达船员选择。使用独立测试档 |
| [片头](../../unreal/Tests/PrismPresentation.py) | 两种放映版及 6 段游戏影片 | 每部放映版完整解码 13,620 帧。3 分 47 秒，60 fps。逐条核对中英文各 40 条字幕。游戏两档均验证六段自动结束和续播 |
| [声音](../../unreal/Tests/PrismSound.py) | 6 段配乐、7 组效果录音、循环与空间声源 | 检查 89 个不同的游戏音频和 21 个循环。另附 5 分钟组曲 |
| Android | 包名、版本号、ARM64 ASTC、APK 签名、OBB 和 7 个影片文件 | 安装包检查。需要 Android 真机验证启动、解码和触控 |
| HarmonyOS | 独立本地签名调试版和公开未签名 HAP | 见[真机过程和性能记录](../../harmony/Build.md)。安装使用匹配的开发者配置，未上架 |

### 播放与操作

片头的 6 段影片依次长 21、47、60、26、22、51 秒。时钟累计 227 秒，游戏还会等待玩家完成试航、切换扇区和关停主机。两次编辑器播放的六段平均游戏更新频率分别落在 54.28–59.42 Hz（4K）和 57.75–59.81 Hz（高清）。这是该机器当前测试的游戏更新频率。片源帧率、解码帧数和显示设备的刷新率各有不同。

在平板上用清晨存档打开断路站时，缩放按钮曾挡住「尾段拆解场」。[地图布局](../../unreal/Source/PastPerihelion/PrismMap.cpp)改为给整块工具栏留出空间，按中英文名称的实际占位移动工地标记，同时调整点击区域。触控回归会核对相交情况，再按加号并复核目标和调度状态。原始存档、未裁剪系统画面和设备编号不随报告发布。

## English

**New voyage** and **Cold start** share the survival simulation. **Helmet archive** retains independent progress. Each row names the test environment so that the results can be interpreted in context.

| Test environment | Coverage | Result |
| --- | --- | --- |
| [Standalone C++ rules](../../unreal/Tests/PrismRules.cpp) | 96 winnable campaigns, failure and boundary cases | 407,193 passing assertions. The simulation excludes rendering and sound |
| [UE editor commands](../../unreal/Tests/PrismPlay.ps1) | Stay at the wreck alone, or take the southern route with Lina awake | 493 checks per route, including saves, reloads and epilogues |
| [UE touch regression](../../unreal/Source/PastPerihelion/PrismTap.inc) | English mobile preview at 1520 × 960, Chinese mobile preview at 1400 × 920 and Chinese desktop at 1920 × 1080 | 59 steps each, covering early release, cancelled holds, rotation, pinch release, site labels and camera controls |
| Windows installs | Full, HD, and HD with the optional 4K upgrade applied | 11 steps each. Checked actual reel dimensions, audio tracks and visible frames through diagnostics and crew selection in isolated profiles |
| [Opening](../../unreal/Tests/PrismPresentation.py) | Two screenings and six interactive reels | Each continuous print decoded all 13,620 frames. Duration 3 min 47 s at 60 fps. Verified 40 captions per language. Tested natural ends and resuming with both sets of game reels |
| [Sound](../../unreal/Tests/PrismSound.py) | Six music takes, seven effects sessions, loops and point sources | Checked 89 distinct game audio files and 21 loops. A five-minute suite is also available |
| Android | Package identity, version, ARM64 ASTC, APK signature, OBB and seven movie files | Package checks. Startup, decoding and controls still need Android hardware |
| HarmonyOS | Separately signed local debug build and public unsigned HAP | See [device and performance notes](../../harmony/Build.md). Installation needs a matching developer profile. No store submission |

### Playback and controls

The six reels last 21, 47, 60, 26, 22 and 51 seconds. They total 227 seconds. Interactive time spent flying, switching sectors and shutting down the core extends the in-game runtime. Mean game update rates per reel ranged from 54.28 to 59.42 Hz at 4K and 57.75 to 59.81 Hz in HD on the test workstation. Source frame rate, decoded frames, game updates and panel refresh measure different things.

On a tablet, opening the bus coupler from the dawn save could place **Tail salvage** behind the zoom controls. The [map layout](../../unreal/Source/PastPerihelion/PrismMap.cpp) now reserves the full toolbar footprint and moves the localized label with its touch target. The regression checks rectangle intersections, presses zoom and checks the selected site and simulation state. Raw saves, uncropped system views and device IDs are private.
