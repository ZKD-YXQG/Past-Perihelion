# 0.1.0 · 接力 / Relay

[简体中文](#简体中文) · [English](#english) · [版本记录 / Editions](releases.json)

## 简体中文

本地预览。请使用[试玩说明](../../unreal/RELEASE-010.md)列出的启动入口。当前实验保留相同的六卷长度，三项离坞检查和 30 秒断电由游戏时钟控制。旧版存档原件留在原目录。

### 核对画面

| 位置 | 可观察的行为 | 复查入口 |
| --- | --- | --- |
| 总装 1117–1296 帧 | CP-171 的六个凸耳轴向进入，锁环后转，锁紧才亮灯 | [接头几何](../../unreal/Art/Prologue/DockJoint.py) |
| 总装 1873–2016 帧 | 六列散热片绕各自的轴承展开，根部接到管路 | [转轴与管接头](../../unreal/Art/Prologue/ThermalJoint.py) |
| 离坞前 | 保压读数跟随剖面。推进测试依次覆盖主机、姿控、偏转。维生测试只显示供回路和工作设备 | [检查时序](../../unreal/Source/PastPerihelion/RelayFlight.h) |
| 连映 02:40.38–02:54.19 | 撞击越限、持续判定、唤醒、棱镜向外通电，最后回到舰桥 | [剪辑时钟](../../unreal/Tests/RelayEditorial.py) |
| 失推后 | 独立回路写入两个条件。按住 F 可提前关机。暂停期间不耗时，正常推进至 30 秒后强制断电 | [流程测试](../../unreal/Tests/RelayRules.cpp) |
| 连映 03:51 至 04:05 | 从曙光上空连续滑向大气，光照和热效应在入层前开始变化 | [机位与惯性](../../unreal/Art/Prologue/Descent.py) |

[气密](../relay/Pressure.png) · [点火](../relay/Drive.png) · [护场](../relay/Field.png) · [维生](../relay/Life.png) · [电池](../relay/Reserve.png)

### 检查范围

- [两个近景](../../unreal/Tests/RelayFits.py)共检查 324 个整数帧。13,132 次网格比较覆盖活动锁件、固定接头、翼根、机体与相邻翼阵。另有 81 组装配关系抽查。没有穷举装饰件之间和所有分数帧的接触。
- [护场检查](../../unreal/Tests/RelayEnvelope.py)逐一读取飞行状态下的舰壳、喷口和散热片。它核对几何包络。压力、气流、磁场和烧蚀是演示数据与视效。
- [规则测试](../../unreal/Tests/PrismRules.ps1)覆盖所有检查顺序、重看、不同帧率、读档和倒计时。[安装检查](../../unreal/Tests/PrismInstall.ps1)用隔离目录检查 Windows 打包后的六卷和交互状态。
- [实机录制](../../unreal/Tests/EchoWitness.inl)按 60 Hz 固定步长，使用检查点跳切和地表加速。倒计时没有加速。影片播放帧率与游戏在特定显卡上的性能不同。

## English

Local preview. Follow the [playtest notes](../../unreal/RELEASE-010.md#english) to use a separate profile. Six reel lengths remain unchanged. The game clock drives the three acceptance checks and emergency cutoff. Earlier saves stay in place.

### What to look for

| Where | Visible behaviour | Inspect |
| --- | --- | --- |
| Assembly frames 1117–1296 | The six CP-171 lugs slide through their slots. Rotation follows travel. The lamp confirms the lock. | [Connector geometry](../../unreal/Art/Prologue/DockJoint.py) |
| Assembly frames 1873–2016 | Six radiator banks rotate on individual bearings fed at the root. | [Shafts and unions](../../unreal/Art/Prologue/ThermalJoint.py) |
| Preflight | A pressure sweep exposes each section. Ignition leads to jet and coil tests. The life-support view isolates its circuits and equipment. | [Check timing](../../unreal/Source/PastPerihelion/RelayFlight.h) |
| Film 02:40.38–02:54.19 | Load trip, dwell, wake, prism activation and return to the bridge | [Edit clock](../../unreal/Tests/RelayEditorial.py) |
| After thrust loss | Two independent latches arm automatically. Hold F for early shutdown. Pause freezes the clock. Power cuts at 30 seconds. | [Tests](../../unreal/Tests/RelayRules.cpp) |
| Film 03:51–04:05 | The unpowered ship crosses the limb. Light and heat build ahead of atmospheric entry. | [Camera and inertia](../../unreal/Art/Prologue/Descent.py) |

[Pressure](../relay/Pressure.png) · [Drives](../relay/Drive.png) · [Field](../relay/Field.png) · [Air plant](../relay/Life.png) · [Battery](../relay/Reserve.png)

### Test scope

- [Close-up geometry checks](../../unreal/Tests/RelayFits.py) cover 324 integer frames with 13,132 mesh comparisons. They include the lugs, housing, wing roots, flight skin and adjacent banks. There are 81 additional assembly checks. Fractional frames and decorative contacts throughout the model have not been exhaustively checked.
- The [field test](../../unreal/Tests/RelayEnvelope.py) reads the in-flight hull, nozzles and deployed tiles to verify geometric coverage. Pressure, flow, fields and ablation use demonstration data and visual effects.
- [Rule tests](../../unreal/Tests/PrismRules.ps1) cover order, replays, timing, saves and shutdown. [Install verification](../../unreal/Tests/PrismInstall.ps1) uses a separate Windows profile to exercise the cooked game and its six reels.
- [Gameplay recording](../../unreal/Tests/EchoWitness.inl) uses 60 Hz simulation ticks with checkpoint cuts and accelerated surface simulation. The full countdown runs at its original rate. Video frame rate does not predict performance on any particular GPU.
