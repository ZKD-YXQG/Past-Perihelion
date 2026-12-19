# 近日点之后 · Past Perihelion

**[简体中文](#简体中文) · [English](#english)**

## 简体中文

**[0.0.2 · 蓝色晨昏线](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.2)**　Windows x64 和 Android ARM64。沿坡道走上冰原，听管弦乐响起，抬头看气态巨星的风暴云带。

星舰坠毁在气态巨星的冰封卫星上。三名幸存者分散在损毁的舱段，你要恢复电力、穿过冰原并寻找飞行记录器。当前开发集中在 [虚幻引擎 5.8 独立工程](unreal/)。[下载发布版本](https://github.com/ZKD-YXQG/Past-Perihelion/releases)。

### 早期原型（网页端暂停开发）

- **离线 2D 太阳系观览**：下载仓库，用浏览器打开 [`web/index.html`](web/index.html)，无需账号或服务器。拖动平移，滚轮或滑块缩放；触屏支持轻点选中和双指缩放。点击天体查看简介，也可以暂停或调速。轨道和比例仅作示意，天体资料为内置历史快照。轨道按实际帧间隔推进，切回页面时不会补算后台经过的时间。
- **3D 轨道预览**：新建一个团结引擎 2022.3 或 Unity 2022.3 空项目，把 [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs)、[`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs) 和 [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) 复制到 `Assets`。新建场景，给空物体挂上 `SolarOrbitPreview`，点击 Play。预览使用引擎基础球体生成太阳和八颗行星，不依赖原场景或美术。
- **原型源码**：[`tuanjie/Assets`](tuanjie/Assets) 包含原项目的剧情、航行、逐项画质校准、帧时间 HUD、体积雾等运行时脚本，以及自有着色器。编译整组模块需团结引擎 2022.3.62t10、对应 URP（原项目为 14.2.0-t1）和 UGUI。部分模块仍引用原场景和素材，因此这个仓库不能直接还原完整的五幕演出。

### 验证与开发

- **帧时间统计**：[`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) 保留最近 20,000 帧，以固定成本更新窗口和均值，忽略无效帧时。低帧指标按最慢一批帧的均值计算；HUD 刷新率是估算值，并非 GPU 硬件时间戳。在兼容 `UnityEngine` 的项目中，每帧调用 `Update(Time.unscaledDeltaTime)`，通过 `Evaluate()` 获取结果和推荐档位。
- **本地测试**：PowerShell 7 下运行 `./tests/probe.ps1`，用轻量数学适配器验证同一份 C# 源码。浏览器测试需要 Node.js、`playwright-core` 和 Chrome/Chromium；设置 `CHROME_BIN`，必要时设置 `PLAYWRIGHT_CORE` 模块路径，再运行 `node tests/web.cjs` 和 `node tests/web-input.cjs`。两项浏览器测试只访问本地文件。

### 发布范围与许可

网页、团结引擎及其测试沿用 [GPL-3.0-only](LICENSE)。虚幻工程及其素材的授权范围见 [unreal/README.md](unreal/README.md)。

## English

**[0.0.2 · Blue Terminator](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.2)** for Windows x64 and Android ARM64 adds an adaptive score, spatial audio and a moving atmosphere on the gas giant.

A starship lies half buried on an icy moon. Restore power, explore the wreck and retrieve its flight recorder. Development is now focused on the [standalone Unreal Engine 5.8 project](unreal/). [Releases](https://github.com/ZKD-YXQG/Past-Perihelion/releases).

### What you can try today

- **Offline 2D solar system viewer:** Download the repository and open [`web/index.html`](web/index.html) in a browser. No account or server is required. Drag to pan, use the mouse wheel or slider to zoom, and select a body to read about it. On touchscreens, tap to select and pinch to zoom. You can also pause or change the simulation speed. Orbits and sizes are illustrative, and the reference data is a bundled historical snapshot. Orbits advance by elapsed frame time and do not jump ahead when you return to the tab.
- **3D orbit preview:** In a blank Tuanjie Engine 2022.3 or Unity 2022.3 project, copy [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs), [`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs), and [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) into `Assets`. In a new scene, attach `SolarOrbitPreview` to an empty GameObject and press Play. The preview creates the Sun and eight planets from built-in sphere primitives; it does not need the original scenes or artwork.
- **Prototype source:** [`tuanjie/Assets`](tuanjie/Assets) contains runtime scripts for story sequences, flight controls, per-setting quality calibration, a frame-time HUD, and volumetric fog, plus original shaders. To compile the full set of modules, use Tuanjie Engine 2022.3.62t10, the matching URP package (14.2.0-t1 in the original project), and UGUI. Some modules still reference unreleased scenes and assets, so this repository cannot recreate the full five-act demo on its own.

### Testing and development

- **Frame-time profiling:** [`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) keeps the most recent 20,000 frames, updates its window and rolling mean in constant time, and ignores invalid frame times. Low-FPS metrics use the average of the slowest frames; the HUD's refresh rate is an estimate, not a GPU hardware timestamp. In a `UnityEngine`-compatible project, call `Update(Time.unscaledDeltaTime)` each frame and use `Evaluate()` for metrics and a recommended quality tier.
- **Local tests:** Run `./tests/probe.ps1` in PowerShell 7 to check the same C# source with a lightweight math adapter. Browser tests require Node.js, `playwright-core`, and Chrome/Chromium. Set `CHROME_BIN` and, if needed, the `PLAYWRIGHT_CORE` module path, then run `node tests/web.cjs` and `node tests/web-input.cjs`. Both browser tests work against local files only.

### Release scope and license

The legacy web and Tuanjie projects and their tests remain [GPL-3.0-only](LICENSE). The standalone Unreal project and its assets are covered separately in [unreal/README.md](unreal/README.md).
