# 天穹 · Zenith   /   0.1.2

[光圈、离港、舰钟与大气制作笔记](Art/Zenith/README.md)记录三部新摄影工程的帧号、光照、传动装置、散射材质和底片要求。三台载具、六站地标和起落架采用同一部件库。地球表面与云图沿用 Solar System Scope 的署名素材。

[Production notes](Art/Zenith/README.md#english) list the three camera masters, frame ranges, mechanical parts, light transport, atmospheric materials and source requirements. All vehicles, six landmarks and the recovery legs use a shared parts library. The Earth maps and clouds retain their Solar System Scope credits.

新章的三种载具、两艘拖船使用的同型机、腹部升力架、港区及联合设施使用本项目的 [Blender 母工程](Art/Meridian/Flotilla.blend)。[制作记录](Art/Meridian/README.md)说明网格、轴心、地貌、海面和风场。沿岸使用的 [12 张贴图](Art/Meridian/Samples/sources.json)来自 [Poly Haven](https://polyhaven.com/license)，CC0 1.0。作者见 [署名](NOTICE.txt)。其余图像和影片的来源如下。

The three vehicles, tug design, retrofit pods, ports and joint works share an [editable Blender scene](Art/Meridian/Flotilla.blend). [Production notes](Art/Meridian/README.md) cover meshes, pivots, terrain, waves and wind. The [12 source maps](Art/Meridian/Samples/sources.json) are [Poly Haven CC0](https://polyhaven.com/license) with individual [credits](NOTICE.txt). Earlier film and image credits follow.

## 接力 · Relay   /   0.1.0

0.1.0 的 CP-171、散热翼、实机剖面和棱镜脉冲均为这个项目制作。三维结构来自 [Blender 总装](Art/Prologue/Shipyard.md)，飞行和诊断共用同一组喷口。主菜单用新外壳重新渲染。

The CP-171 coupling, radiator wings, playable cutaway and prism pulse were created for this project. The [Blender assembly](Art/Prologue/Shipyard.md) provides the geometry. Flight and diagnostics use the same nozzles. The title image is a new render of the revised hull.


**回声 / Echo**　船坞的轨道焊车、推进器夹具、耐压壳落位和合壳装置由 Blender 工程生成。测距图、着色接入、故障和有限视野使用 UE 的场景深度、舱体高度表和单位实时回传。以下历史记录保留各代工艺与署名。

The rail welder, drive supports, pressure drum lifts and panel closure come from the Blender build. Ranging, material acquisition, loss of signal and limited sight use scene depth, hull elevations and unit telemetry in UE. The notes below preserve the history of the assets and their credits.

[制作源文件 / Blender files](Art/Prism/README.md) · [开场镜头 / Film](Art/Prologue/README.md) · [署名 / Credits](NOTICE.txt)

### 简体中文

[工作室工程](Art/Prism/README.md)提供承力骨架、合成材料内衬、清洁车和隔离舱。[坠地重建](Art/Prism/Salvage.py)把影片里的动力舱与冰板导出给实机。[影片文档](Art/Prologue/README.md)记录造型参考和制作步骤。

星舰追加了地球同步轨道船坞的桁架、焊接臂、推进器与点火羽流。休眠区的远景和近景共享同一排倾斜舱体。舰桥上的球形主控由发光节点、遮光薄片与六组数据弧构成。六道门熄灭后，玩家仍能在计算机内操控同一颗球，重接断开的系统。游戏场景拆分了门体、光桥、机具、工地、服装装备和接触器，交互状态决定哪些部件显示和运动。

推进舱的[弯叶和锁块](Art/Prologue/Impeller.py)、[磁场导向叶片](Art/Prologue/FluxCollar.py)、[泄压歧管](Art/Prologue/Quench.py)和[陶瓷面板纹理](Art/Prologue/MillFinish.py)均由项目脚本生成。制作过程中参考了 [arjun988 的 Blender 工作流](https://github.com/arjun988/blender-skills)，用 [Siddharth Ahuja 的 MCP for Blender](https://github.com/ahujasid/mcp-for-blender) 在隔离工程中试制回流泵。重建过程可直接运行 Blender，无需安装这些工具或访问模型生成平台。

以下贴图和基模用于图像、影片或模型的制作。改编由 ZKD-YXQG 与项目贡献者完成，保留 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 署名。重建时在制作目录的 `External` 下放置四份原始输入，见[文件名和校验值](Art/Prism/Plates.json)。

- [Solar System Scope · Textures](https://www.solarsystemscope.com/textures/) 的 8K Earth Day Map、Earth Night Map、Earth Clouds。对原图做了分辨率调整、投影、调色及昼夜和云层混合。[Terra.py](Art/Prologue/Terra.py) 用于影片，[BlueMarble.ush](Art/Prism/BlueMarble.ush) 用于实时视图。
- [Julien Kaspar / Blender Studio · Use of Base Meshes](https://studio.blender.org/training/realistic-human-research/use-of-base-meshes/) 的 Realistic Human Base Mesh。[Crew.py](Art/Prologue/Crew.py) 取头部拓扑与基础绘色，调整轮廓、五官、肤色、发型和装备。这里使用该文件的网格，不执行其脚本。
- [Noto Sans SC 和 Noto Serif SC](https://github.com/notofonts/noto-cjk) 依照 [SIL OFL 1.1](Content/Typography/OFL.txt) 取固定字重及子集，分别更名为 Prism Deck、Prism DeckStrong 与 Prism Display。

### English

The [workshop](Art/Prism/README.md) includes the load-bearing frame, composite liner, cleaner and isolation bays. [Salvage](Art/Prism/Salvage.py) exports the pump and ice from the film into the game. See the [film guide](Art/Prologue/README.md) for design references and rebuild steps.

The orbital yard adds trusses, welding arms, drive assemblies and exhaust. The wide and close views use the same row of inclined berths. Light nodes, optical baffles and six sets of data arcs form the spherical projection on the bridge. After the six gates go dark, players steer that same core inside the computer to restore the links. In gameplay, movable gate segments, light bridges, tool heads, district installations, expedition equipment and a sliding contactor respond to the simulation.

Project scripts build the [return pump](Art/Prologue/Impeller.py), [field vanes](Art/Prologue/FluxCollar.py), [pressure manifold](Art/Prologue/Quench.py) and [panel maps](Art/Prologue/MillFinish.py). Development drew on [arjun988’s Blender workflows](https://github.com/arjun988/blender-skills) and used [MCP for Blender by Siddharth Ahuja](https://github.com/ahujasid/mcp-for-blender) to test the pump in an isolated session. Blender can rebuild the ship without these tools or an external generator.

ZKD-YXQG and project contributors adapted the following source works. The images and base mesh retain their [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) attribution. For an art rebuild place the four original files in `External` under the production directory. [Input names and hashes](Art/Prism/Plates.json) identify the versions.

- [Solar System Scope](https://www.solarsystemscope.com/textures/) supplied the 8K Earth Day Map, Earth Night Map and Earth Clouds. [Terra](Art/Prologue/Terra.py) and [BlueMarble](Art/Prism/BlueMarble.ush) rescale, project, grade and blend these layers for the film and real-time Earth.
- [Julien Kaspar / Blender Studio](https://studio.blender.org/training/realistic-human-research/use-of-base-meshes/) supplied the Realistic Human Base Mesh. [Crew](Art/Prologue/Crew.py) crops head topology and adapts the original paint, features and silhouette. Hairstyles, visors and equipment complete the cast. The importer loads mesh data only.
- [Noto Sans SC and Noto Serif SC](https://github.com/notofonts/noto-cjk) supplied the glyphs. Static subsets are renamed Prism Deck, Prism DeckStrong and Prism Display under the [SIL Open Font License 1.1](Content/Typography/OFL.txt).

---

## 早期版本的美术来源与复现 / Earlier versions

- 舱壁和甲板的底色、裸岩底色沿用项目内由本机 Z-Image Turbo 生成的三张图。Art 下保留原图和工作流。
- 舱壁、甲板使用 Poly Haven Metal Plate 02 的法线和通道打包纹理。休眠舱和维修终端还使用这组材质的底色。https://polyhaven.com/a/metal_plate_02
- 冰原使用 Poly Haven Snow 03 的底色、法线和通道打包纹理。https://polyhaven.com/a/snow_03
- Poly Haven 资产采用 CC0。https://polyhaven.com/license
- Art/PBR/sources.json 记录 6 张 2048 像素贴图的来源和校验值。导入脚本使用 DirectX 法线贴图，并按线性数据读取遮蔽、粗糙度和金属度。
- Deep Space 的程序化地形和扫描材质组合提供了思路。https://github.com/Eray114514/Deep-Space 。项目未引入该仓库代码或 Megascans 资产。
- Blender 5.1 休眠舱和终端为本次建模，Art/Frost.blend 可编辑。Art/Frost.py 从空场景生成并导出两个网格文件，重新执行前请另存手工修改。网格在 Content/Geometry 下，由虚幻随包加载。PPSurface.cpp 用固定坐标噪声生成局部地形，顶点红色通道决定坡面露岩比例，绿色通道控制远处雾色，PPCryo.cpp 加载设备并生成气态巨星。

## 0.0.6 · 赤道航线 / Equator

- [DriftWreck.blend](Art/DriftWreck.blend) 保存七组脱落设备，分别为救生舱残段、收发器、储能罐、断桅、液压阀、探测箱和断钻头。[生成与导出脚本](Art/DriftWreck.py) 按部件批量导出网格。所有原点都以摔落位置为基准。
- [Rover.blend](Art/Rover.blend) 中的车架和轮毂由 [Rover.py](Art/Rover.py) 分别导出。六个轮子按两侧行程转动，车身随地形俯仰。移动端保留高度雾和粒子，桌面端另有体积雾。
- [影片制作](Art/Prologue/README.md) · [配乐与音效](Audio/README.md) · [采样清单](Audio/VSCO-manifest.json)。新片头不含光流插值。实录乐器来自 [Versilian Studios](https://versilian-studios.com/vsco-community/) 的 [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE/tree/440300901dfe9275fd84e0b7763af1f8443ae62e)，原采样以 CC0 提供。
- The seven groups in DriftWreck are an escape pod section, a transceiver, a cold stack, a fallen mast, a hydraulic valve, a probe case and a broken drill. The rover chassis and wheel hubs export separately. Mobile uses height fog and particles. Desktop adds volumetric fog. The [opening](Art/Prologue/README.md) uses native motion. The [score and effects](Audio/README.md) include recorded VSCO 2 CE performances under CC0.
- The project retains locally generated Z-Image Turbo base colors and the CC0 [Metal Plate 02](https://polyhaven.com/a/metal_plate_02) and [Snow 03](https://polyhaven.com/a/snow_03) surface maps. [Deep Space](https://github.com/Eray114514/Deep-Space) informed the terrain workflow. The game uses original terrain code. The project includes neither Deep Space source nor Megascans files.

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
