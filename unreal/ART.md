# 美术来源与复现

- 舱壁和甲板的底色、裸岩底色沿用项目内由本机 Z-Image Turbo 生成的三张图。Art 下保留原图和工作流。
- 舱壁、甲板使用 Poly Haven Metal Plate 02 的法线和通道打包纹理。休眠舱和维修终端还使用这组材质的底色。https://polyhaven.com/a/metal_plate_02
- 冰原使用 Poly Haven Snow 03 的底色、法线和通道打包纹理。https://polyhaven.com/a/snow_03
- Poly Haven 资产采用 CC0。https://polyhaven.com/license
- Art/PBR/sources.json 记录 6 张 2048 像素贴图的来源和校验值。导入脚本使用 DirectX 法线贴图，并按线性数据读取遮蔽、粗糙度和金属度。
- Deep Space 的程序化地形和扫描材质组合提供了思路。https://github.com/Eray114514/Deep-Space 。项目未引入该仓库代码或 Megascans 资产。
- Blender 5.1 休眠舱和终端为本次建模，Art/Frost.blend 可编辑。Art/Frost.py 从空场景生成并导出两个网格文件，重新执行前请另存手工修改。网格在 Content/Geometry 下，由虚幻随包加载。PPSurface.cpp 用固定坐标噪声生成局部地形，顶点红色通道决定坡面露岩比例，绿色通道控制远处雾色，PPCryo.cpp 加载设备并生成气态巨星。


## 坠毁区域

Art/Wreck.blend 为 Blender 5.1 制作的倾斜舰体、工程舱外壳、推进器、断翼、供能管线和散落组件。Art/Wreck.py 从空场景重建模型，并将三组网格导出到 Content/Geometry。重复执行会覆盖同名导出文件与 Blender 工程，请把手工调整另存。主模型共 103,304 个三角面。残骸中的装甲片与断裂接环分别使用 972 和 2,040 个三角面，运行时按固定随机种子分布。

PPWreck.cpp 负责几何加载和撞击区残骸布置。PPSurface.cpp 构建含碰撞的 460,800 个三角面地表，在舰艏一端抬升冰层，舰尾后方下压并堆起两侧雪脊。天空使用跟随玩家的球形网格，环向闭合，气态巨星随天空一起移动。


## 冰原复苏

舰体新增与气闸相接的加固通道、遮棚、扶栏及坡道。Art/Rover.blend 是六轮检修机器人的可编辑模型，含 187 个部件、39,236 个三角面。Art/Rover.py 会重建工程并覆盖 Content/Geometry/Rover.meshbin。机器人采用整体刚性网格。PPStorm.cpp 生成岩群与飘雪，PPSurface.cpp 在高度场上刻出冰裂沟。

## 0.0.2 · 蓝色晨昏线

《蓝色晨昏线》使用 FL Studio 20 编曲和渲染。钢琴、弦乐、长号、合唱采用本机 FL Legacy Instruments 音色并结合程序合成。游戏使用四段成品音乐与独立合成的环境声和交互音效。工程不包含 FL Studio 插件、母工程或独立乐器采样库。

气态巨星使用 Art/Orbit/weather.py 生成的 4096 × 2048 云层数据和 Giant.ush 实时着色器。已导入的材质与数据位于 Content/FirstLight，可直接随游戏打包。
