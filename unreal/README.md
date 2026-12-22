# 近日点之后 · Unreal Engine 5.8

打开 PastPerihelion.uproject 编译 C++ 模块，在编辑器中运行。场景在游戏启动时生成，地图使用 /Engine/Maps/Entry。需要 UE 5.8、受支持的 C++ 工具链和目标平台 SDK。Blender 源文件与导出脚本在 Art 中，已生成的模型和材质位于 Content。打包时保留 Content/Geometry 的 UFS 配置。

本工程由 ZKD-YXQG 主导，OpenAI GPT（Codex）辅助开发。自有代码 MIT，原创美术、音乐和脱敏对话 CC BY 4.0。[授权边界](../LICENSES/) · [对话](../docs/dialogue/) · [鸿蒙构建](../harmony/)

## 0.0.5 · 冷启动

[拍摄脚本与重建步骤](Art/Prologue/README.md) · [新舰翼模型](Art/HeatExchange.py) · [鸿蒙移植与构建指南](../harmony/Port.md)

先借三安应急电流把两座休眠舱留在低温，再调平舱压。配电台每根跨接线、门旁的压力表和冰原上的测量结果都随进度保存。第一次出舱还要进入断廊，带回保温箱。观测台抢救的记录会改变设备能力，也可能让同伴认出自己的留言。

三分钟片头使用低分辨率渲染和光流补帧。仓库中的 `Content/Movies/Vigil.mp4` 为紧凑编码，运行包内含相同剪辑的高码率 1920 × 804 版。独立影片是上下留黑的 1920 × 1080 版，给播放器添加了 17 个章节标记。两种画幅均为 60 fps。请勿把带黑边版直接放到电影纹理上。

[下载 Windows、Android、鸿蒙未签名 HAP 和开场影片](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5) · [操作与任务提示](试玩说明.txt) · [剧情](STORY.md) · [配乐与气态巨星](Orbit.md)

![半埋在冰原下的 07 号移民星舰](Icefield.png)

三座休眠舱还有心跳，电池只够打开一座。选择程序员兼机械师或地质学家，从变形的气闸出舱。在冰原上找回飞行记录器，平衡电芯负载，进入 05 号检修舱修复冷却旁路。接通主供电后，第二位船员的职业决定下一趟出舱的任务。第二章打通走廊后才能首次会合。

| 驾驶员 | 地质学家 | 机械师 |
| --- | --- | --- |
| 无人机高低空测绘，悬停挂索 | 取样判断岩层，寻找锚点 | 远程接通液压回路，抢修绞盘 |

| 破损的舱口 | 05 号检修舱 |
| --- | --- |
| ![破口外的断板、冰塞和泄漏的蒸汽](Breach.png) | ![舱内飞轮和联轴器](Gallery.png) |

会合后按 T 让同伴留守或归队。回到维生区，指派同伴守住一侧稳压阀，按脉冲接通另一侧。再一起出舱修理热井，选择供暖苗床或点亮信标。M 查看地形、四段留言与抢救的记录，Esc 管理画质与存档。空槽可回读 0.0.4 或 0.0.3 进度，写回使用新槽。角色对话采用字幕。

![抬手示意的驾驶员](Greeting.png)

## 构建

使用 PowerShell 7，在此目录执行下列命令。将 $ue 改为本机安装位置。Android 需要配置 UE 5.8 支持的 SDK、NDK 和 JDK。

```powershell
$ue = 'H:/Unreal/UE_5.8'
./Compile.ps1 -Engine $ue
./Package.ps1 Win64 -Engine $ue
./Bundle.ps1
./Package.ps1 Android -Engine $ue
```

平台产物位于 `ReleaseBuild/0.0.5`。Windows 便携包生成在工程根目录。默认 Android 配置为 ARM64、ASTC、横屏和内置数据，开发环境会用本机测试密钥签名。请保留 `Content/Geometry` 的 UFS 配置及 `/Game/Acoustics` 的打包设置。构建游戏用不到 Blender、FL Studio 或生图服务。

## 复现与检查

- `./Traverse.ps1 -Engine $ue` 使用连续移动、实际碰撞和按键时长跑四种主角与同伴组合。脚本有预设解谜操作，运行时间不代表初次游玩时长。
- `./CheckSignal.ps1 -Engine $ue` 检查开场、破碎、交互前置条件、读档、三位同伴和会合顺序。截图写入 `Saved/Screenshots`。两个脚本使用与玩家区分的存档名。
- `./Survey.ps1 -Engine $ue` 从预设机位拍摄冰原、破口和动力舱。场景与主角视角下的游戏环境共用几何和材质。
- `./Acoustics.ps1 -Engine $ue` 在立体声输出设备上检查方向与舱门遮挡。只记录 UE 内部混音。分析使用 Windows Python 启动器和 NumPy。
- `./ScreenCheck.ps1` 验证三分钟影片、暂停、恢复、完整结尾及苏醒。加 `-Quick` 测试跳过。使用 `-Mode WatchLens -Route 3` 在固定机位检查角色与光照。使用 `-Mode VigilRecord` 在专用槽中测试旧版字段、留守、稳压、野外作业和两种分配结果。
- 重建三分钟影片见 [ART.md](ART.md)。原有 Film.ps1 保留用于较短的实时模拟。
- 编辑外部模型和材质前请先另存。生成、导入脚本会覆盖同名工作文件，细节见 [ART.md](ART.md)。[《蓝色晨昏线》21 轨编辑谱](Audio/BlueTerminator/)包含 668 个音符。FLP 所需的第三方音色和个人工程保留在本地。
