# 近日点之后 · Past Perihelion

《近日点之后》源自「动态太阳系」项目，是一款开源太空探索游戏的原型。

**暂定方向（尚未实现）**：从一艘破损飞船出发，一点点修好自己的船，寻找失散的爱人，并探索人类毁灭的真相。下面是当前可用的观览与技术原型，不是完整游戏。

- **离线 2D 观览**：[web/index.html](web/index.html)。下载后直接用浏览器打开，无需账户或服务器。拖动平移，滚轮或滑块缩放；点击天体可看简介。控制台可暂停或调速。轨道与比例是可视化示意，天体资料是内置历史快照。
- **3D 跑分组件**：[tuanjie/Assets/Scripts/PerformanceProbe.cs](tuanjie/Assets/Scripts/PerformanceProbe.cs)。这是团结引擎剧情演示实际使用的帧时间统计类，不是完整的 3D 游戏。在兼容 UnityEngine 的项目中，逐帧调用 `Update(Time.unscaledDeltaTime)`，再用 `Evaluate()` 取得帧时、低帧和推荐档位。面板刷新率为估计值，不是 GPU 硬件时间戳。

## 改进与验证

轨道按实际帧间隔推进，30/60/120 Hz 的显示器在相同速率下转得一样快；从后台返回不补算离开期间的轨道。3D 统计模块保留最近 20,000 帧，以固定成本更新窗口及均值，忽略非正常帧时。低帧百分位仍采用最慢一批帧的均值。

PowerShell 7：`./tests/probe.ps1` 用轻量数学适配器验证同一份 C# 源码。浏览器测试：准备 Node.js、playwright-core 和 Chrome/Chromium，设置 `CHROME_BIN` 和可选的 `PLAYWRIGHT_CORE` 模块路径，执行 `node tests/web.cjs`。仅访问本地文件。

## 发布范围与许可

使用 [GNU GPL v3.0](LICENSE)（GPL-3.0-only）。不包含第三方字体/贴图、完整团结编辑器工程、设备和签名资料或 APK/HAP 安装包。引擎不在本仓内分发。
### 团结引擎源码

[tuanjie/Assets](tuanjie/Assets) 包含原项目的剧情、航行与操作、逐项画质校准、帧时 HUD、体积雾等运行时代码，以及自有着色器。它们保留了对原场景和美术素材的引用，不等于可直接复现完整五幕演出的工程。第三方资源、引擎库、私有配置与调试截图未随库发布。

另附不需要原美术或场景的 **3D 轨道预览**：在新建的团结 2022.3 / Unity 2022.3 空项目内，仅复制 `SolarOrbitPreview.cs`、`SmokeOrbit.cs` 和 `SmokeSpin.cs` 到 Assets；打开全新场景，给一个空物体挂上 SolarOrbitPreview 并点击 Play。它使用引擎基础球体生成太阳与八颗行星。若要编译整组原项目模块，使用团结 2022.3.62t10、对应 URP（原项目 14.2.0-t1）和 UGUI。未提供一键导出鸿蒙版或新的真机跑分。