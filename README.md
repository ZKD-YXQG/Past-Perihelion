# 近日点之后 · Past Perihelion

**[简体中文](#简体中文)　·　[English](#english)**

## 简体中文

**[下载 0.0.7 · 棱镜](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7)**　单人科幻生存策略游戏，使用 [Unreal Engine 5.8](unreal/)。**L** 随时切换中英文。请从「新的远航」开始，想先试调度可以选「冰原开局」。[版本说明](unreal/RELEASE-007.md) · [操作指南](unreal/试玩说明.txt) · [构建方法](unreal/README.md)

![地球同步轨道上的总装船坞。开场影片画面](docs/prism/Yard.jpg)

### 我是这艘船

你是 07 号星舰的主控智能。驾驶舱的控制台通过自检，一个球形光场在投射器上方展开。那是你。你从船坞的总装记录里看见了第一道焊缝，亲眼看着最后一位船员进入休眠舱。检查舰体、操纵星舰离坞、选定曙光上的目标区域，把漫长的巡航交给基础航控。

气态巨行星埃吉尔的碎石环触发了护盾。连续撞击把你唤醒时，超新星的辐射前沿也到了。你只来得及做最后一次变轨，写好触地重启的指令，然后亲手关停主机。

| 地球轨道试航 | 主控处理护盾回波 |
| --- | --- |
| ![试航时将航向圈移到准星](docs/prism/Flight.png) | ![棱镜空间内的主控与偏转线圈](docs/prism/Prism.png) |

### 雪掩住半截舰身

自检还剩三道心跳。沈牧会修配电和服务器，叶乔懂钻井与育种，贺岚能驾驶吊索无人机。第一位复苏者和一台检修机是全部人手。先派谁去拆回合金，谁去抢修断路站？恢复供电后，第二人可以从另一舱段协作。直到第二章修通走廊，幸存者才能见面。

| 重新供电后的工地 | 接管六轮检修机 |
| --- | --- |
| ![已投入运行的冰原设备和管网](docs/prism/Outpost.png) | ![对准接收器，伸出对接臂](docs/prism/Tool.png) |

- **指挥冰原。** 从救生舱向 16 处工地派人或机器。调节供暖，分配合金和食水，给结冰的管道除冰。值班章程需要过半数支持，主控强制执行会失去信任。
- **在不同位置接手。** 按 **P** 进入主机，穿过棱镜桥重新连接六套系统。按 **I** 切到应急电池舱，用两只拨杆把电压配到 48 V 或 36 V。每只应急匣只能向电网或供暖放电一次。
- **决定机架留给谁。** 林娜默认休眠。修复机房后，可以保留重载检修机，或按 **M** 查看唤醒条件。林娜启动耗电 8 kWh，持续占用 2 条线程和 2.6 kW。她能把寒潮预警延长到 21 小时。自动调暖和除冰需单独授权。两条结局都能全程独自指挥。
- **赶在第 144 小时前决定去留。** 按 **N** 比较不同供暖档位，预演遇到船员决定时会停下。第三次寒潮过后，可以建设残舰据点，也可以拆下主机随队南下。

| 应急电池舱 | 下一班的温度 |
| --- | --- |
| ![拨杆与供暖回路](docs/prism/Power.png) | ![根据当前指令比较储电和舱温](docs/prism/Outlook.png) |

图中的工地和预报使用后期进度示例。实机截图含中文界面，游戏内可切换英文。主菜单的「头盔记录」保留 0.0.6 的船员第一人称玩法，使用独立存档。

### 制作与下载

- [六段序章](unreal/Art/Prologue/README.md) 的纯影片时长为 3 分 47 秒。玩家控制的试航、护盾和关机操作穿插其间。Windows 加装 4K 影片包后包含 3840 × 1608、60 fps 的宽银幕影片和高清回退版，移动端和源码使用 1920 × 804、60 fps。开场有短暂强光和撞击声，可逐段跳过。也可以在 **设置 → 航行记录 → 文字记录** 翻阅 40 条记录，保留全部接管操作。
- 原创设计与制作方向由 **ZKD-YXQG** 主导，**OpenAI GPT（Codex）** 辅助程序开发、Blender 建模与运镜、声音剪辑、测试和整理。[脱敏开发对话](docs/dialogue/) · [剧情](unreal/STORY.md) · [美术清单](unreal/ART.md) · [声音来源](unreal/Audio/README.md) · [可编辑的球形主控](unreal/Art/Prism/Primary.blend)。
- 本版配乐和音效由 **OpenAI Sound** 生成。六段器乐和七组音效的[无损原件](unreal/Audio/PrismStage/)与[混音脚本](unreal/Audio/PrismStage.py)随源码提供。驾驶舱的第二次震动触发唤醒，系统恢复时计数器跳到五。七次小撞击、推进核心破裂、再入和触地分别配了不同的声音。往期工程 [《蓝色晨昏线》](unreal/Audio/BlueTerminator/) 和 [《纬度》](unreal/Audio/EquatorScore.py) 中使用过的采样包含 [Versilian Studios VSCO 2 CE](https://versilian-studios.com/vsco-community/)。
- [鸿蒙移植步骤](harmony/Port.md) · [构建和中国大陆提审准备](harmony/)。感谢 [panedioic](https://github.com/panedioic) 提供 [OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine)。上游需要 Epic 引擎源码权限。实验 HAP 为未签名的 ARM64 包，需要匹配的签名，尚未上架。[华为平板实测](harmony/Build.md)使用独立的本地调试签名。

[Windows 高清版](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-Win64-HD.zip) · [可选 4K 影片包](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-Win64-4K-Upgrade.zip) · [Android ARM64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-Android-arm64-ASTC.apk) · [鸿蒙未签名 HAP](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-HarmonyOS-arm64-unsigned.hap) · [高清片头](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/Prism-0.0.7-HD60.mp4) · [4K 片头](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/Prism-0.0.7-4K60.mp4) · [SHA-256](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/SHA256SUMS-v0.0.7.txt)

先解压 Windows 高清版，运行最外层的 `PastPerihelion.exe`。要用原生 4K 片源，请将可选影片包解压到同一目录，合并同名文件夹。两版共用存档。0.0.6「赤道航线」只做本地预览，公开版本从 0.0.5 直接升级。

[项目看板](docs/project/) · [构建与验收](docs/project/RELEASE.md) · [测试记录](docs/project/VALIDATION-007.md) · [版本沿革](CHANGELOG.md) · [贡献指南](CONTRIBUTING.md)

下方保留中文旧版，其三分钟开场使用低分辨率渲染和光流补帧。

**[已发布的 0.0.5 · 冷启动](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5)**　[Windows x64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Win64.zip) · [Android ARM64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Android-arm64-ASTC.apk) · [鸿蒙 ARM64 未签名 HAP](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-HarmonyOS-arm64-unsigned.hap) · [开场影片](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Opening.mp4)

### 早期原型（网页端暂停开发）

- **离线 2D 太阳系观览**　下载仓库，用浏览器打开 [`web/index.html`](web/index.html)，无需账号或服务器。拖动平移，滚轮或滑块缩放。触屏支持轻点选中和双指缩放。点击天体查看简介，也可以暂停或调速。轨道和比例仅作示意，天体资料为内置历史快照。轨道按实际帧间隔推进，切回页面时不会补算后台经过的时间。
- **3D 轨道预览**　新建一个团结引擎 2022.3 或 Unity 2022.3 空项目，把 [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs)、[`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs) 和 [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) 复制到 `Assets`。新建场景，给空物体挂上 `SolarOrbitPreview`，点击 Play。预览使用引擎基础球体生成太阳和八颗行星，不依赖原场景或美术。
- **原型源码**　[`tuanjie/Assets`](tuanjie/Assets) 包含原项目的剧情、航行、逐项画质校准、帧时间 HUD、体积雾等运行时脚本，以及自有着色器。编译整组模块需团结引擎 2022.3.62t10、对应 URP（原项目为 14.2.0-t1）和 UGUI。部分模块仍引用原场景和素材，因此这个仓库不能直接还原完整的五幕演出。

### 验证与开发

- **帧时间统计**　[`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) 保留最近 20,000 帧，以固定成本更新窗口和均值，忽略无效帧时。低帧指标按最慢一批帧的均值计算。HUD 刷新率是估算值，并非 GPU 硬件时间戳。在兼容 `UnityEngine` 的项目中，每帧调用 `Update(Time.unscaledDeltaTime)`，通过 `Evaluate()` 获取结果和推荐档位。
- **本地测试**　PowerShell 7 下运行 `./tests/probe.ps1`，用轻量数学适配器验证同一份 C# 源码。浏览器测试需要 Node.js、`playwright-core` 和 Chrome/Chromium。设置 `CHROME_BIN`，必要时设置 `PLAYWRIGHT_CORE` 模块路径，再运行 `node tests/web.cjs` 和 `node tests/web-input.cjs`。两项浏览器测试只访问本地文件。

### 发布范围与许可

虚幻和鸿蒙自有代码采用 [MIT](LICENSES/MIT.txt)，原创美术、音乐和脱敏对话采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。早期网页、团结引擎原型和对应测试沿用 [GPL-3.0-only](LICENSE)。第三方与引擎适用各自条款，详见[授权范围](LICENSES/)。

## English

**[Past Perihelion 0.0.7 · Prism](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7)** is a single-player science fiction survival strategy game built in [Unreal Engine 5.8](unreal/). Press **L** to change languages. Choose **New voyage** for the full story or **Cold start** to try commanding the crash site straight away. [Release notes](unreal/RELEASE-007.md) · [Controls](unreal/Controls.en.txt) · [Build instructions](unreal/README.md)

![The assembly yard in geostationary orbit, from the opening film](docs/prism/Yard.jpg)

### I am this ship

You are the primary AI of Asteria 07. When the bridge console passes its self-test, a sphere of light unfolds above the projector. That is you. The yard cameras show you the first weld. You see the last crew member enter stasis for yourself. Inspect the hull, steer clear of the yard, choose a target on Eos and hand the long cruise to basic flight control.

Debris orbiting the gas giant Aegir triggers the deflectors. Repeated impacts wake you just as radiation from a supernova reaches the ship. You have time for one final course correction. You program a restart on ground contact and shut down your own computer.

| Flight trials above Earth | Handling shield contacts |
| --- | --- |
| ![Align the target ring in a flight trial](docs/prism/Flight.png) | ![The primary AI in prism space with deflector controls](docs/prism/Prism.png) |

### Half the hull lies under snow

Diagnostics return three heartbeats. Mu Shen repairs power and computers. Qiao Ye knows drilling and cultivation. Lan He can fly the sling drone. You have one survivor awake and one maintenance rig. Who will salvage alloy and who will restore power? Once electricity returns, a second survivor can help from a separate compartment. Nobody can meet face to face until you reopen the corridor in Chapter Two.

| Worksites after power returns | Taking control of a six-wheel rig |
| --- | --- |
| ![Live equipment and utility runs across the ice](docs/prism/Outpost.png) | ![Align the receiver and extend the coupling arm](docs/prism/Tool.png) |

- **Command the ice field.** Send people or machines from the berth gallery to 16 worksites. Balance heat, alloy, water and rations. Clear ice from pipes. Watch charters require a majority. Overriding a vote costs trust.
- **Step in anywhere.** Press **P** to cross prism bridges inside the computer and reconnect six systems. Press **I** to see the reserve cells. Set two switches to total 48 V or 36 V. Each bank can power the grid or heat the cabin once.
- **Choose who gets the rack.** Lina starts dormant. After repairing the server vault, keep the heavy rig or press **M** to review activation. Starting Lina costs 8 kWh. She needs two threads and a continuous 2.6 kW, and extends storm warnings to 21 hours. Heating and de-icing automation require separate consent. You can reach either ending alone.
- **Decide before hour 144.** Press **N** to compare heat settings. The projection stops for crew decisions. After the third storm, settle at the wreck or remove the mainframe and travel south with the crew.

| Reserve battery room | The next watch |
| --- | --- |
| ![Physical switches and cabin heat circuit](docs/prism/Power.png) | ![Comparing charge and cabin temperature for current orders](docs/prism/Outlook.png) |

The outpost and forecast images use a late-game example. The screenshots show the Chinese UI. English is available in the game. The **Helmet archive** preserves the first-person crew campaign from 0.0.6 with separate saves.

### Production and downloads

- [The six opening sequences](unreal/Art/Prologue/README.md) contain 3 minutes and 47 seconds of film. Flight trials, shield control and shutdown happen between sequences. Windows with the optional film pack includes 3840 × 1608 at 60 fps and an HD fallback. Mobile and source builds use 1920 × 804 at 60 fps. The opening includes flashes and impact sounds. Each reel can be skipped separately. **Settings → Flight log → Text only** puts the same 40 entries on player-paced pages and preserves all control handoffs.
- **ZKD-YXQG** directs the game's design and production. **OpenAI GPT (Codex)** assisted with code, Blender modelling and cinematography, audio editing, testing and packaging. [Redacted conversations in English](docs/dialogue/README.en.md) · [Story](unreal/STORY.md) · [Art credits](unreal/ART.md) · [Sound sources](unreal/Audio/README.md) · [Editable spherical primary](unreal/Art/Prism/Primary.blend).
- **OpenAI Sound** generated this version’s music and effects. The source includes [lossless audio](unreal/Audio/PrismStage/) for six instrumental pieces and seven effects sessions plus the [editing scripts](unreal/Audio/PrismStage.py). The second shock on the bridge triggers wake-up. The counter reads five when the primary recovers. Seven glancing hits, the drive breach, re-entry and ground contact have distinct cues. Earlier [Blue Terminator](unreal/Audio/BlueTerminator/) and [Latitude](unreal/Audio/EquatorScore.py) sessions used samples including [Versilian Studios VSCO 2 CE](https://versilian-studios.com/vsco-community/).
- [HarmonyOS port](harmony/Port.md) · [Builds and mainland China submission preparation](harmony/). Thanks to [panedioic](https://github.com/panedioic) for [OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine). Upstream access requires Epic engine source permissions. The experimental unsigned ARM64 HAP needs a matching signature. No store release has been submitted. [Huawei tablet tests](harmony/Build.md) use a separate local debug signature.

[Windows HD](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-Win64-HD.zip) · [4K film upgrade](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-Win64-4K-Upgrade.zip) · [Android ARM64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-Android-arm64-ASTC.apk) · [Unsigned HarmonyOS HAP](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/PastPerihelion-0.0.7-HarmonyOS-arm64-unsigned.hap) · [Full film in HD](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/Prism-0.0.7-HD60.mp4) · [Full film in 4K](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/Prism-0.0.7-4K60.mp4) · [SHA-256](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.7/SHA256SUMS-v0.0.7.txt)

Extract Windows HD and run the top-level `PastPerihelion.exe`. For native 4K video, extract the optional film pack into the same directory and merge the folders. Both editions share saves. Version 0.0.6, Equator, was a local preview. The public upgrade goes directly from 0.0.5 to 0.0.7.

[Project board](docs/project/#english) · [Build and verification](docs/project/RELEASE.md#english) · [Playtest report](docs/project/VALIDATION-007.md#english) · [Version history](CHANGELOG.md) · [Contributing](CONTRIBUTING.md#english)

The older Chinese edition below uses lower-resolution rendering and optical-flow interpolation for its three-minute opening.

**[Published 0.0.5 · Cold Start](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5)**　[Windows x64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Win64.zip) · [Android ARM64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Android-arm64-ASTC.apk) · [Unsigned HarmonyOS ARM64 HAP](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-HarmonyOS-arm64-unsigned.hap) · [Opening film](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Opening.mp4)

### Earlier prototypes (web development paused)

- **Offline 2D solar system viewer**  Download the repository and open [`web/index.html`](web/index.html) in a browser. No account or server is required. Drag to pan, use the mouse wheel or slider to zoom, and select a body to read about it. On touchscreens, tap to select and pinch to zoom. You can also pause or change the simulation speed. Orbits and sizes are illustrative, and the reference data is a bundled historical snapshot. Orbits advance by elapsed frame time and do not jump ahead when you return to the tab.
- **3D orbit preview**  In a blank Tuanjie Engine 2022.3 or Unity 2022.3 project, copy [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs), [`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs), and [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) into `Assets`. In a new scene, attach `SolarOrbitPreview` to an empty GameObject and press Play. The preview creates the Sun and eight planets from built-in sphere primitives. It does not need the original scenes or artwork.
- **Prototype source**  [`tuanjie/Assets`](tuanjie/Assets) contains runtime scripts for story sequences, flight controls, per-setting quality calibration, a frame-time HUD, and volumetric fog, plus original shaders. To compile the full set of modules, use Tuanjie Engine 2022.3.62t10, the matching URP package (14.2.0-t1 in the original project), and UGUI. Some modules still reference unreleased scenes and assets, so this repository cannot recreate the full five-act demo on its own.

### Testing and development

- **Frame-time profiling**  [`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) keeps the most recent 20,000 frames, updates its window and rolling mean in constant time, and ignores invalid frame times. Low-FPS metrics use the average of the slowest frames. The HUD's refresh rate is an estimate derived from frame times. In a `UnityEngine`-compatible project, call `Update(Time.unscaledDeltaTime)` each frame and use `Evaluate()` for metrics and a recommended quality tier.
- **Local tests**  Run `./tests/probe.ps1` in PowerShell 7 to check the same C# source with a lightweight math adapter. Browser tests require Node.js, `playwright-core`, and Chrome/Chromium. Set `CHROME_BIN` and, if needed, the `PLAYWRIGHT_CORE` module path, then run `node tests/web.cjs` and `node tests/web-input.cjs`. Both browser tests work against local files only.

### Release scope and licensing

Project-owned Unreal and HarmonyOS code uses [MIT](LICENSES/MIT.txt). Original art, music and redacted conversations use [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The web and Tuanjie prototypes and their tests retain [GPL-3.0-only](LICENSE). Engine components and other third-party works retain their own terms. See [scope and exceptions](LICENSES/).
