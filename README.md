# 近日点之后 · Past Perihelion

**[简体中文](#简体中文) · [English](#english)**

## 简体中文

《近日点之后》源自「动态太阳系」，是一款开源太空探索游戏的原型。故事从一艘破损的飞船开始：你一点点修好它，踏上寻找失散爱人的旅程，逐渐揭开人类毁灭的真相。**这是暂定的游戏方向，尚未完整实现。**

### 现在可以体验什么

- **离线 2D 太阳系观览**：下载仓库，用浏览器打开 [`web/index.html`](web/index.html)，无需账号或服务器。拖动平移，滚轮或滑块缩放；触屏支持轻点选中和双指缩放。点击天体查看简介，也可以暂停或调速。轨道和比例仅作示意，天体资料为内置历史快照。轨道按实际帧间隔推进，切回页面时不会补算后台经过的时间。
- **3D 轨道预览**：新建一个团结引擎 2022.3 或 Unity 2022.3 空项目，把 [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs)、[`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs) 和 [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) 复制到 `Assets`。新建场景，给空物体挂上 `SolarOrbitPreview`，点击 Play。预览使用引擎基础球体生成太阳和八颗行星，不依赖原场景或美术。
- **原型源码**：[`tuanjie/Assets`](tuanjie/Assets) 包含原项目的剧情、航行、逐项画质校准、帧时间 HUD、体积雾等运行时脚本，以及自有着色器。编译整组模块需团结引擎 2022.3.62t10、对应 URP（原项目为 14.2.0-t1）和 UGUI。部分模块仍引用原场景和素材，因此这个仓库不能直接还原完整的五幕演出。

### 验证与开发

- **帧时间统计**：[`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) 保留最近 20,000 帧，以固定成本更新窗口和均值，忽略无效帧时。低帧指标按最慢一批帧的均值计算；HUD 刷新率是估算值，并非 GPU 硬件时间戳。在兼容 `UnityEngine` 的项目中，每帧调用 `Update(Time.unscaledDeltaTime)`，通过 `Evaluate()` 获取结果和推荐档位。
- **本地测试**：PowerShell 7 下运行 `./tests/probe.ps1`，用轻量数学适配器验证同一份 C# 源码。浏览器测试需要 Node.js、`playwright-core` 和 Chrome/Chromium；设置 `CHROME_BIN`，必要时设置 `PLAYWRIGHT_CORE` 模块路径，再运行 `node tests/web.cjs` 和 `node tests/web-input.cjs`。两项浏览器测试只访问本地文件。

### 发布范围与许可

本仓库的公开源码采用 [GNU GPL v3.0](LICENSE)（GPL-3.0-only）。不分发引擎、完整编辑器工程、第三方字体和贴图、私有配置、调试截图、签名资料或 APK/HAP 安装包。这里发布的是观览与技术原型，不是完整版游戏。

## English

*Past Perihelion* grew out of a dynamic solar system viewer and is now an open-source prototype for a space exploration game. The story begins aboard a damaged spacecraft. You repair it piece by piece, search for the person you love, and uncover what led to humanity’s downfall. **This is the planned direction, not a finished campaign.**

### What you can try today

- **Offline 2D solar system viewer:** Download the repository and open [`web/index.html`](web/index.html) in a browser. No account or server is required. Drag to pan, use the mouse wheel or slider to zoom, and select a body to read about it. On touchscreens, tap to select and pinch to zoom. You can also pause or change the simulation speed. Orbits and sizes are illustrative, and the reference data is a bundled historical snapshot. Orbits advance by elapsed frame time and do not jump ahead when you return to the tab.
- **3D orbit preview:** In a blank Tuanjie Engine 2022.3 or Unity 2022.3 project, copy [`SolarOrbitPreview.cs`](tuanjie/Assets/Scripts/SolarOrbitPreview.cs), [`SmokeOrbit.cs`](tuanjie/Assets/Scripts/SmokeOrbit.cs), and [`SmokeSpin.cs`](tuanjie/Assets/Scripts/SmokeSpin.cs) into `Assets`. In a new scene, attach `SolarOrbitPreview` to an empty GameObject and press Play. The preview creates the Sun and eight planets from built-in sphere primitives; it does not need the original scenes or artwork.
- **Prototype source:** [`tuanjie/Assets`](tuanjie/Assets) contains runtime scripts for story sequences, flight controls, per-setting quality calibration, a frame-time HUD, and volumetric fog, plus original shaders. To compile the full set of modules, use Tuanjie Engine 2022.3.62t10, the matching URP package (14.2.0-t1 in the original project), and UGUI. Some modules still reference unreleased scenes and assets, so this repository cannot recreate the full five-act demo on its own.

### Testing and development

- **Frame-time profiling:** [`PerformanceProbe.cs`](tuanjie/Assets/Scripts/PerformanceProbe.cs) keeps the most recent 20,000 frames, updates its window and rolling mean in constant time, and ignores invalid frame times. Low-FPS metrics use the average of the slowest frames; the HUD's refresh rate is an estimate, not a GPU hardware timestamp. In a `UnityEngine`-compatible project, call `Update(Time.unscaledDeltaTime)` each frame and use `Evaluate()` for metrics and a recommended quality tier.
- **Local tests:** Run `./tests/probe.ps1` in PowerShell 7 to check the same C# source with a lightweight math adapter. Browser tests require Node.js, `playwright-core`, and Chrome/Chromium. Set `CHROME_BIN` and, if needed, the `PLAYWRIGHT_CORE` module path, then run `node tests/web.cjs` and `node tests/web-input.cjs`. Both browser tests work against local files only.

### Release scope and license

The published source in this repository is licensed under the [GNU GPL v3.0](LICENSE) (GPL-3.0-only). This repository does not distribute the engine, a complete editor project, third-party fonts or textures, private configuration, debug screenshots, signing material, or APK/HAP installers. It ships a viewer and technical prototypes, not the full game.
