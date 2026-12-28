# 回声 · Echo　0.0.9

[简体中文](#简体中文)　[English](#english)　[试玩说明 / Playtest](../../unreal/RELEASE-009.md)

| 轨道测距 · Ranging | 遥测失真 · Signal loss | 现场勘察 · Survey |
| --- | --- | --- |
| ![第一次扫描](../echo/Ranging.png) | ![最后变轨](../echo/SignalLoss.png) | ![有限视野](../echo/Survey.png) |

## 简体中文

**使用独立的预览目录。** 0.0.8 是公开基线。0.0.9 没有发布标签。随附的高清影片可直接打包，新片头无需旧版 4K 影片包。摄像头、探索记录和主机声音都由游戏状态控制。检查镜头前，先分清影片和实机的时钟。

| 入口 | 应当观察到的结果 |
| --- | --- |
| 影片 00:00–00:36 | 焊车沿梁移动，工装托住推进器。耐压舱垂直落位后收紧。D07 双扇门退入侧墙。 |
| 首卷 00:58 后 | 蓝图扫入、舷侧着色、行星亮起，三句英文来自游戏混音。接管时间由玩家决定。 |
| 主控变轨 | V 在舰背镜头和重建图间切换。飞石击中外板，六台主机依次失推。故障干扰场景，操作标志保留。 |
| 触地自检 | 能量、供暖、水、口粮、合金、信任、线程逐项亮起。失电区域保留粗略轮廓。 |
| 失联与重连 | 未勘察地点在地图、日志和底部提示中只显示回波编号。派维修机勘察，失联后上次画面带时间。存档只记轮廓、观测时间和合闸者。 |
| 恢复电压 | 维修机可装好发电机。必须由船员到场合闸，再在棱镜中接通电力。电压稳定后无人值守区仍缺少现场画面。 |

[装配测试](../../unreal/Tests/EchoFits.py)使用 Blender 工程实际曲线，采样六台主机、九个耐压段、两舷设备、外板和滑门。对压合面保留设计接触。检测采用基础三角形，未穷举装饰件与工具。相机净空、管路和舱门另有[独立测试](../../unreal/Art/Prologue/Shipyard.md)。

[规则测试](../../unreal/Tests/EchoRules.cpp)覆盖三种首醒、失推、回收、交接、保存和过期观测。下方编辑器测试会新建独立用户目录。Signals 生成 18 张关键画面，Samples 生成 29 张画面和游戏混音，Movie 在 60 Hz 固定时钟下录制 4,500 帧。声音来自游戏离线混音器。录制约需 10 GiB 临时 PNG 空间，请预留额外余量。实机片段中途切换检查点。地图坐标随开局变化，制作验证比较时序和状态。

录制中断后可以保留开头连续的 PNG。补录使用新的目录，重放全部输入并重新生成整条声音。复用的画面截止在随机着陆之前，最多 2,190 帧。请保留复用段之后的 12 帧供重叠比对。编号不连续、分辨率不符或画面差异过大时不会封装。

## English

**Use a separate preview folder.** 0.0.8 remains the public baseline. The 0.0.9 preview has no release tag. The included HD reels are ready to package. Keep earlier 4K packs separate. Game state controls cameras, discovery and the system voice. Check which clock drives each shot before comparing timings.

| Entry | What to check |
| --- | --- |
| Film 00:00–00:36 | The welder travels the beam. Carriages hold the drives. Pressure drums descend before pulling together. The D07 leaves slide into wall pockets. |
| First reel at 00:58 | The drawing sweeps in, hull panels gain colour and the planet appears. Three English lines play on the game mixer. The player controls the next handoff. |
| Last burn | V alternates between dorsal optics and a reconstruction. Debris hits the skin. Six drives lose thrust in sequence. The controls remain readable over a deteriorating feed. |
| Impact checks | Power, heat, water, food, alloy, trust and threads come online in turn. Areas without feeds retain coarse outlines. |
| Contact lost | Unknown sites have echo IDs on the map, in the log and on the status strip. Send a crawler. A timestamp replaces the live indicator on departure. The sensor record stores contours, contact times and the breaker operator. |
| Voltage restored | A crawler can build the generator. Send a crew member to close its breaker and route Power in the Prism. Unattended sectors remain without live imagery. |

[Assembly tests](../../unreal/Tests/EchoFits.py) sample Blender animation curves for six drives, nine pressure drums, equipment on both sides, jackets and the sliding doors. Mating surfaces can touch by design. The test uses base triangles and does not cover every trim part or tool. There are [additional checks](../../unreal/Art/Prologue/Shipyard.md#english) for the lens, pipework and doorways.

[Rule tests](../../unreal/Tests/EchoRules.cpp) cover three initial survivors, drive loss, recall, the physical switch, saves and stale views. The following editor checks create a fresh profile per run. Signals captures 18 states. Samples captures 29 representative images and the game mixer. Movie records 4,500 frames at a fixed 60 Hz. Audio comes from the offline game mixer. A complete PNG take uses about 10 GiB before encoding. Leave extra space. The video cuts between checkpoints. Landing co-ordinates change between starts, so the tests compare timing and state.

After an interruption, retain the continuous opening PNGs. The next take uses a fresh folder and replays the inputs and the entire mixer. The reused prefix is limited to 2,190 frames before the random landing. Keep the next 12 PNGs for overlap comparison. Missing frames, resolution changes or a mismatched scene stop encoding.

## PowerShell 7 · UE 5.8

Run in `unreal` after building the editor target. Use a new path for each profile. / 编译编辑器目标后从 `unreal` 执行。每次运行选择新目录。

```powershell
$ue = 'D:/Unreal/UE_5.8'
./Tests/PrismRules.ps1
./Tests/EchoPlay.ps1 -Engine $ue -Output 'D:/Echo/zh'
./Tests/EchoPlay.ps1 -Engine $ue -Output 'D:/Echo/en' -English -Large -Width 1280 -Height 720
./Tests/EchoPlay.ps1 -Engine $ue -Output 'D:/Echo/samples' -Mode Samples
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Solo
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismWatch -Gallery Pair -Pair
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismServiceProof -Gallery Migration -Compact
python Tests/PrismAssets.py
./Package.ps1 -Engine $ue -Platform Win64 -HDOnly
./Bundle.ps1 -HD
python Tests/PrismArchive.py PastPerihelion-0.0.9-Win64-HD.zip
./Tests/PrismInstall.ps1 -Compact
./Tests/PrismInstall.ps1 -Compact -English
```

Optional / 可选　FFmpeg, Python, PyAV, NumPy, Pillow, pyloudnorm

```powershell
./Tests/EchoPlay.ps1 -Engine $ue -Mode Movie -Output 'D:/Echo/take'
python Art/Prologue/CutRoom.py D:/Echo/Preview --preview -o D:/Echo/Preview/Echo-0.0.9-Review.html
python Tests/KeplerCutMap.py D:/Echo/Preview/Echo-0.0.9-Review.html
```

Only for a pickup with 612 or more complete frames in the previous profile / 仅在上次录制保留了至少 612 张完整连续画面时使用以下补录示例

```powershell
./Tests/EchoPlay.ps1 -Engine $ue -Mode Movie -Output 'D:/Echo/pickup' -PreviousProfile 'D:/Echo/take' -ReuseFrames 600
```

审片页构建前将两个 MP4 按[清单](releases.json)中的名称放入 Preview。 / Before rebuilding the viewer, place both MP4s in Preview under the names in the [registry](releases.json).
