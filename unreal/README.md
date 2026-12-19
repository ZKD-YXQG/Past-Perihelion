# 近日点之后 · Unreal Engine 5.8

打开 PastPerihelion.uproject 编译 C++ 模块，在编辑器中运行。场景在游戏启动时生成，地图使用 /Engine/Maps/Entry。需要 UE 5.8、受支持的 C++ 工具链和目标平台 SDK。Blender 源文件与导出脚本在 Art 中，已生成的模型和材质位于 Content。打包时保留 Content/Geometry 的 UFS 配置。

本目录包含独立编写的 UE 项目，未合并旧 GPL 原型代码。根目录 GPL 许可仅适用于旧原型。本目录暂未授予额外的开源许可。引擎仍按 [Epic 的条款](https://www.unrealengine.com/eula/unreal) 提供。第三方素材及许可见 [ART.md](ART.md)。

This is a standalone UE 5.8 C++ project. The scene is generated at runtime. The legacy GPL prototypes are separate works. The root GPL license does not apply to this directory. See ART.md for third-party credits.

## 0.0.3 · 冰原回声

[下载 Windows、Android 和开场影片](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.3) · [操作与任务提示](试玩说明.txt) · [剧情](STORY.md) · [配乐与气态巨星](Orbit.md)

![半埋在冰原下的 07 号移民星舰](Icefield.png)

三座休眠舱还有心跳，电池只够打开一座。选择程序员兼机械师或地质学家，从变形的气闸出舱。在冰原上找回飞行记录器，平衡电芯负载，进入 05 号检修舱修复冷却旁路。接通主供电后，第二位船员的职业决定下一趟出舱的任务。第二章打通走廊后才能首次会合。

| 驾驶员 | 地质学家 | 机械师 |
| --- | --- | --- |
| 无人机高低空测绘，悬停挂索 | 取样判断岩层，寻找锚点 | 远程接通液压回路，抢修绞盘 |

| 破损的舱口 | 05 号检修舱 |
| --- | --- |
| ![破口外的断板、冰塞和泄漏的蒸汽](Breach.png) | ![舱内飞轮和联轴器](Gallery.png) |

第一章还可寻找四段散落在冰原上的留言。M 查看地形与留言，Esc 管理画质、自动存档和三个手动档。旧版进度保留在原有位置，本版不会载入旧档。对话使用字幕，同伴为静态模型。

## 构建

使用 PowerShell 7，在此目录执行下列命令。将 $ue 改为本机安装位置。Android 需要配置 UE 5.8 支持的 SDK、NDK 和 JDK。

```powershell
$ue = 'H:/Unreal/UE_5.8'
./Compile.ps1 -Engine $ue
./Package.ps1 Win64 -Engine $ue
./Bundle.ps1
./Package.ps1 Android -Engine $ue
```

平台产物位于 `ReleaseBuild/0.0.3`。Windows 便携包生成在工程根目录。默认 Android 配置为 ARM64、ASTC、横屏和内置数据，开发环境会用本机测试密钥签名。请保留 `Content/Geometry` 的 UFS 配置及 `/Game/Acoustics` 的打包设置。构建游戏用不到 Blender、FL Studio 或生图服务。

## 复现与检查

- `./Traverse.ps1 -Engine $ue` 使用连续移动、实际碰撞和按键时长跑三条路线。脚本有预设解谜操作，运行时间不代表初次游玩时长。
- `./CheckSignal.ps1 -Engine $ue` 检查开场、破碎、交互前置条件、读档、三位同伴和会合顺序。截图写入 `Saved/Screenshots`。两个脚本使用与玩家区分的存档名。
- `./Survey.ps1 -Engine $ue` 从预设机位拍摄冰原、破口和动力舱。场景与主角视角下的游戏环境共用几何和材质。
- `./Acoustics.ps1 -Engine $ue` 在立体声输出设备上检查方向与舱门遮挡。只记录 UE 内部混音。分析使用 Windows Python 启动器和 NumPy。
- 在工程目录依次运行 `py -3 Audio/impact.py` 和 `py -3 Audio/Rift.py`，生成音效和影片预混。随后用 `./Film.ps1 -Engine $ue -Blender 'F:/blender/blender.exe'` 离屏采集 816 帧并编码影片。需要 Python、NumPy、Blender 5.1 和足够的磁盘空间。
- 编辑外部模型和材质前请先另存。生成、导入脚本会覆盖同名工作文件，细节见 [ART.md](ART.md)。原始《蓝色晨昏线》FLP 与乐器分轨保留在本地。
