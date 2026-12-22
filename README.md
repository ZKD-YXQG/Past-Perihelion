# 近日点之后 · Past Perihelion

**[简体中文](#简体中文) · [English](#english)**

## 简体中文

**[0.0.5 · 冷启动](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5)**　[Windows x64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Win64.zip) · [Android ARM64](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Android-arm64-ASTC.apk) · [鸿蒙 ARM64 未签名 HAP](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-HarmonyOS-arm64-unsigned.hap) · [开场影片](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Opening.mp4)

![半埋在冰原上的 07 号星舰](unreal/Icefield.png)

三座休眠舱仍有心跳，备用电池只能唤醒一个人。窗外的气态巨星慢慢转过，舱里只剩下你和舰载 AI。

先拉下烧坏的隔离开关，从抽屉里找出跨接线。三安的电流刚够带动循环泵和门锁。手指冻得发麻，可一接上加热器，保护开关就会跳闸。

| 01 号配电台，手动接通应急电路 | 绞盘升起，第一次看见同伴 |
| --- | --- |
| ![将跨接线插入循环泵回路](unreal/ColdCircuit.png) | ![驾驶员站在变形的隔板另一侧](unreal/Hoist.png) |

在冰原上找回记录器。机械师能把小车送到隔板背后，地质学家能听出哪一侧的冰更薄。回到观测台，有三份记录要救，电芯的余量却只够读一份。修好主供电后才能唤醒第二人，第二章修通走廊后才能见面。

三分钟开场影片包含 17 个镜头，采用低分辨率渲染和光流补帧，按 60 fps 播放。快速运动可能有重影。含短暂强光和警报，按空格或点「跳过」可直接进入苏醒流程。

**鸿蒙安装前需签名。** 感谢 [panedioic 的 OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine) 提供平台支持。[移植步骤、工具源码与签名说明](harmony/Port.md)随本版公开。上游仓库需要 Epic 引擎源码访问权限。

[操作与任务提示](unreal/试玩说明.txt) · [UE 5.8 工程](unreal/) · [鸿蒙适配与大陆提审准备](harmony/)

| 两个人，一条供热回路 | 出舱后，同伴接手上游阀 |
| --- | --- |
| ![维生区](unreal/Ward.png) | ![冰原协作](unreal/Assist.png) |

### 创作与开发

ZKD-YXQG 主导设定、玩法与美术方向。**OpenAI GPT（Codex）** 辅助完成 C++ 开发、Blender 建模与镜头脚本、声音设计、测试和发行整理。可在[脱敏开发对话](docs/dialogue/)中追溯设计取舍，或下载[《蓝色晨昏线》21 轨编辑谱](unreal/Audio/BlueTerminator/)。

### 早期原型（网页端暂停开发）

- **离线 2D 太阳系观览**：下载仓库，用浏览器打开 [`web/index.html`](web/index.html)，无需账号或服务器。拖动平移，滚轮或滑块缩放；触屏支持轻点选中和双指缩放。点击天体查看简介，也可以暂停或调速。轨道和比例仅作示意，天体资料为内置历史快照。轨道按实际帧间隔推进，切回页面时不会补算后台经过的时间。
- **3D 轨道预览**：新建一个团结引擎 2022.3 或 Unity 2022.3 空项目，把 [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs)、[`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs) 和 [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) 复制到 `Assets`。新建场景，给空物体挂上 `SolarOrbitPreview`，点击 Play。预览使用引擎基础球体生成太阳和八颗行星，不依赖原场景或美术。
- **原型源码**：[`tuanjie/Assets`](tuanjie/Assets) 包含原项目的剧情、航行、逐项画质校准、帧时间 HUD、体积雾等运行时脚本，以及自有着色器。编译整组模块需团结引擎 2022.3.62t10、对应 URP（原项目为 14.2.0-t1）和 UGUI。部分模块仍引用原场景和素材，因此这个仓库不能直接还原完整的五幕演出。

### 验证与开发

- **帧时间统计**：[`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) 保留最近 20,000 帧，以固定成本更新窗口和均值，忽略无效帧时。低帧指标按最慢一批帧的均值计算；HUD 刷新率是估算值，并非 GPU 硬件时间戳。在兼容 `UnityEngine` 的项目中，每帧调用 `Update(Time.unscaledDeltaTime)`，通过 `Evaluate()` 获取结果和推荐档位。
- **本地测试**：PowerShell 7 下运行 `./tests/probe.ps1`，用轻量数学适配器验证同一份 C# 源码。浏览器测试需要 Node.js、`playwright-core` 和 Chrome/Chromium；设置 `CHROME_BIN`，必要时设置 `PLAYWRIGHT_CORE` 模块路径，再运行 `node tests/web.cjs` 和 `node tests/web-input.cjs`。两项浏览器测试只访问本地文件。

### 发布范围与许可

虚幻及鸿蒙自有代码采用 [MIT](LICENSES/MIT.txt)，原创美术、音乐及脱敏对话采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。早期网页、团结引擎原型和对应测试沿用 [GPL-3.0-only](LICENSE)。第三方和引擎按各自条款提供，详见[授权范围](LICENSES/)。

## English

**[0.0.5 · Cold Start](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5)** for Windows x64 and Android ARM64 includes a standalone [three-minute opening film](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-Opening.mp4). The game interface and dialogue are in Simplified Chinese.

Climb out of a wreck on an icy moon, salvage a power cell and guide a maintenance rover through the frozen drive bay. Wake a second survivor to unlock drone reconnaissance, geological fieldwork or hydraulic repair. In Chapter 2 you meet your partner, synchronize two valves, retrieve a heat exchanger and decide whether the last watts go to seedlings or a long-range beacon. Development focuses on the [standalone Unreal Engine 5.8 project](unreal/).

The opening runs at 60 fps using low-resolution renders and optical flow interpolation. Fast motion may show ghosting. The film includes flashes and alarms. Press Space to skip it.

[Experimental unsigned HarmonyOS ARM64 HAP](https://github.com/ZKD-YXQG/Past-Perihelion/releases/download/v0.0.5/PastPerihelion-0.0.5-HarmonyOS-arm64-unsigned.hap) · [Porting and signing guide in Chinese](harmony/Port.md). Sign the HAP for your own device before installation. Thanks to [panedioic](https://github.com/panedioic) for [OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine), the Unreal Engine port used by this project. The upstream repository requires Unreal Engine source access.

### What you can try today

- **Offline 2D solar system viewer:** Download the repository and open [`web/index.html`](web/index.html) in a browser. No account or server is required. Drag to pan, use the mouse wheel or slider to zoom, and select a body to read about it. On touchscreens, tap to select and pinch to zoom. You can also pause or change the simulation speed. Orbits and sizes are illustrative, and the reference data is a bundled historical snapshot. Orbits advance by elapsed frame time and do not jump ahead when you return to the tab.
- **3D orbit preview:** In a blank Tuanjie Engine 2022.3 or Unity 2022.3 project, copy [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs), [`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs), and [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) into `Assets`. In a new scene, attach `SolarOrbitPreview` to an empty GameObject and press Play. The preview creates the Sun and eight planets from built-in sphere primitives; it does not need the original scenes or artwork.
- **Prototype source:** [`tuanjie/Assets`](tuanjie/Assets) contains runtime scripts for story sequences, flight controls, per-setting quality calibration, a frame-time HUD, and volumetric fog, plus original shaders. To compile the full set of modules, use Tuanjie Engine 2022.3.62t10, the matching URP package (14.2.0-t1 in the original project), and UGUI. Some modules still reference unreleased scenes and assets, so this repository cannot recreate the full five-act demo on its own.

### Testing and development

- **Frame-time profiling:** [`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) keeps the most recent 20,000 frames, updates its window and rolling mean in constant time, and ignores invalid frame times. Low-FPS metrics use the average of the slowest frames; the HUD's refresh rate is an estimate, not a GPU hardware timestamp. In a `UnityEngine`-compatible project, call `Update(Time.unscaledDeltaTime)` each frame and use `Evaluate()` for metrics and a recommended quality tier.
- **Local tests:** Run `./tests/probe.ps1` in PowerShell 7 to check the same C# source with a lightweight math adapter. Browser tests require Node.js, `playwright-core`, and Chrome/Chromium. Set `CHROME_BIN` and, if needed, the `PLAYWRIGHT_CORE` module path, then run `node tests/web.cjs` and `node tests/web-input.cjs`. Both browser tests work against local files only.

### Release scope and license

Developed by ZKD-YXQG with assistance from **OpenAI GPT (Codex)**. [Redacted project conversations in Chinese](docs/dialogue/) · [HarmonyOS port status](harmony/). Project-owned game code is MIT licensed, original art, music and redacted conversations are CC BY 4.0. Legacy web and Tuanjie prototypes and their tests remain GPL-3.0-only. [License scope and exceptions](LICENSES/).
