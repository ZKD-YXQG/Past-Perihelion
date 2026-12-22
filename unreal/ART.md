# 美术来源与复现

- 舱壁和甲板的底色、裸岩底色沿用项目内由本机 Z-Image Turbo 生成的三张图。Art 下保留原图和工作流。
- 舱壁、甲板使用 Poly Haven Metal Plate 02 的法线和通道打包纹理。休眠舱和维修终端还使用这组材质的底色。https://polyhaven.com/a/metal_plate_02
- 冰原使用 Poly Haven Snow 03 的底色、法线和通道打包纹理。https://polyhaven.com/a/snow_03
- Poly Haven 资产采用 CC0。https://polyhaven.com/license
- Art/PBR/sources.json 记录 6 张 2048 像素贴图的来源和校验值。导入脚本使用 DirectX 法线贴图，并按线性数据读取遮蔽、粗糙度和金属度。
- Deep Space 的程序化地形和扫描材质组合提供了思路。https://github.com/Eray114514/Deep-Space 。项目未引入该仓库代码或 Megascans 资产。
- Blender 5.1 休眠舱和终端为本次建模，Art/Frost.blend 可编辑。Art/Frost.py 从空场景生成并导出两个网格文件，重新执行前请另存手工修改。网格在 Content/Geometry 下，由虚幻随包加载。PPSurface.cpp 用固定坐标噪声生成局部地形，顶点红色通道决定坡面露岩比例，绿色通道控制远处雾色，PPCryo.cpp 加载设备并生成气态巨星。

## 0.0.3 · 坠毁区与动力舱

星舰 PP-07 的飞行态长约 503 米。使用 Blender 5.1 编辑 `Art/Asteria.blend`，内含共享骨架、飞行态、坠地态、歪斜甲板、破口和残骸集合。两种状态共用 07 号休眠舱段和推进器安装基准。飞行态主体 118,903 个三角面，坠地态 146,198 个三角面，左舷可断开的太阳翼单独导出。舱室与破口共用俯仰和侧倾，倾落的接环、断板及输送管延伸到冰面。

- `Art/Ark.py` 调用 `FlightDetail.py` 和 `TrimVolumes.py` 重建母工程。编辑后可以只运行 `Art/ExportArk.py`，导出 `Content/Geometry/ArkFlight.meshbin` 与 `ArkGround.meshbin`。
- `Art/Expedition.blend` 包含动力舱、隔板、旋转件、分离式太阳翼、野外设备和救生舱。生成脚本为 `Art/Expedition.py` 和 `DriveBay.py`，按对象原点导出使用 `ExportExpedition.py`。未放置的备用装饰件 SiteFuse 可省略。
- `Art/Rover.blend` 是含 187 个部件的六轮检修机，模型 39,236 个三角面。`Art/Skiff.blend` 为涵道无人机，`Art/Survivor.blend` 为三种职业共用的静态舱外服，`Art/Bolide.blend` 为陨石。旧版 `Wreck.blend` 保留装甲片与断环的来源，运行时改用 Asteria 主舰。
- 生成脚本从空场景起步，会写入同名工程与网格文件。手工改过的模型请先另存。单位为厘米。导出时请保留材质的 slot 字段。
- `RiftFracture.cpp` 生成局部凸形碎块，交由 Chaos 计算脱离后的运动和碰撞。受损装甲、太阳翼、冰脊、舱口冰塞和动力舱隔板各有触发点。星舰的整体航迹与摄影机由 `PPImpact.cpp` 驱动，坠地后切至预制的破损舰体。
- `PPSurface.cpp` 构建带碰撞的高度场，Windows 版 663,552 个三角面，Android 版 332,928 个。地表延伸至远山，可探索范围以坠毁区为中心，系留半径 365 米。`PPStorm.cpp` 负责风雪、扬雪和烟汽。`Art/RiftSky.ush` 和 `RiftFX.ush` 随材质编译，成品位于 `Content/FirstLight`。

## 声音与气态巨星

《蓝色晨昏线》沿用 FL Studio 20 母工程的四段游戏混音。钢琴、弦乐、长号、合唱采用本机 FL Legacy Instruments 音色并结合程序合成。工程不包含 FL Studio 插件、母工程或独立乐器采样库。

`Audio/impact.py` 合成甲板、格栅和雪地各六种脚步及舱内警报。`Audio/Rift.py` 使用噪声、谐振器、非整数倍泛音和弦乐层合成开场、碎裂、金属受力、阵风和设备声。依次运行两个脚本需要 Python 3 与 NumPy。游戏读取已导入的 `Content/Acoustics`，无需额外音源。开场 MP4 的预混来自 `Audio/Descent-mix.wav`，使用游戏中相同的报警和撞击时间点。

气态巨星使用 `Art/Orbit/weather.py` 生成的 4096 × 2048 云层数据和 `Giant.ush` 实时着色器。已导入的材质与数据位于 `Content/FirstLight`。

## 0.0.5 · 冷启动

[镜头、渲染和音画合成说明](Art/Prologue/README.md)

- 摄影机按画面投影速度重新布置关键帧，发行版以 1280 × 536 的低采样画面和已完成的高分辨率片段为基础，保留 160∶67 的构图。2,428 个实渲画面在各自镜头内经双向光流补至 10,800 帧，以 60 fps 输出。超新星外景、休眠区紧急切电和飞行台信号劣化分别在独立镜头中演出。
- 舰体两侧的三排主翼采用后掠式热交换结构，冷却脊连接独立端板和两列石墨散热片，窄幅集光槽埋入承力件。飞行态主体 164,982 个三角面，坠毁态 193,142 个，左舷另外 18 个可脱离组件各有 1,624 个三角面。刚体碰撞体沿翼段后掠。Blender 脱落镜头与游戏内实时破碎读取同一份 SiteSail.meshbin。
- 模型编辑源为 Art/Asteria.blend 与 Art/Expedition.blend。若选择脚本重建，请先另存手工修改，依次执行 Art/Ark.py 与 Art/Expedition.py，再生成电影镜头。主体和脱落件都使用 Art/HeatExchange.py。脚本尺寸单位为厘米，电影场景使用米。
- 仪表由 Art/Prologue/Telemetry.py 生成每帧数据，贴在有金属包边和玻璃反射的实体控制台上。Audio/InstrumentPass.py 合成新的雷达尾音、拍频、继电器和低频余响。没有使用外部影片、图像生成服务或第三方音效。

- 维修装置、跨接线插头、手套、门锁和绞盘的可编辑模型见 Art/ColdStart.blend。生成入口为 Art/ColdStart.py，配合 Art/Muster.py 和 Art/BrokenGallery.py。电缆弯曲和手部动作由运行时根据插接进度控制。
- 开场使用低分辨率渲染与光流补帧。提示已写进画面。时间轴、音效和字幕以 Art/Prologue/Edit.py 为准。4K 原生采样流程保留用于制作。
- 鸿蒙移植参考 panedioic 的 OHUnrealEngine。感谢原作者提供 OHOS 平台、工具链与应用模板。

## 0.0.4 · 余温（历史版本）

- `Art/WatchSuit.blend` 保留 15 个关节和动作示例。编辑后在该文件中运行 `Art/ExportWatch.py` 导出 Watch.rig。运行时按职业着色，以脚下地面、走速和工作状态驱动姿态。维生区设备、苗床与热井见 `Art/Infirmary.blend`。若要从头运行 Infirmary.py，请先用 Photograph.ps1 的 `-Shots vault` 生成供它引用的休眠舱场景。
- `Art/Bedrock.py` 生成 2049 × 2049 高程数据。冰原远景和开场的山脊读取同一份 Vigil.topo。近处有风蚀、岩脊、裂隙和滑坠沟槽。重建材质使用 Materials.ps1。
- 0.0.4 原片头包含 16 个镜头，共 4,320 帧。旧版剪辑和构建脚本在 v0.0.4 标签下保留。
- 作品的许可范围见 [授权说明](../LICENSES/)。技术实现与镜头制作有 OpenAI GPT（Codex）辅助。
