# 天穹 · Zenith    /    0.1.2

[简体中文](#简体中文) · [English](#english) · [试玩与存档 / Play and saves](../../unreal/RELEASE-012.md)

## 简体中文

**先看飞行员眼前的东西。** 上排是轨道试航的同一片甲板。第二张摄于停止点火后。舰背热百叶比主机晚冷却。下排来自赤道转场。雾应该沿远山消失，不能在海面上截出一条直线。脱离背景云层后，四具升力舱伸出支腿，八只脚掌各有自己的落点。

| 开始试航 | 余热 | 到达赤道 | 降落 |
| --- | --- | --- | --- |
| ![地球](../zenith/Optics.jpg) | ![排热](../zenith/Cooling.jpg) | ![云层](../zenith/Arrival.jpg) | ![进场](../zenith/Pads.jpg) |

### 怎么对照三段影片

- **过场，4 分 46 秒**　开头是光圈打开和焊接。00:09 左右看夹具离开喷管。00:29 看热试和散热翼展开。00:58 开始离港。01:59、03:15 和 04:34 前后能分别看见正常、失去外部基准、坠毁后备用供电的舰钟。字幕默认关闭。
- **试航，55 秒**　00:09、00:16、00:26 分别开始气密、推进和维生验收。00:35 以后，先右拖环视，再给舰体转向输入，随后按 V 检查舰尾。00:45 按住点火，00:50 松开。注意舰体要过一段时间才能排完余热。
- **子午线实机，5 分钟**　00:22 开始扶正。00:31 安装升力舱，00:44 离地。01:56 把舰钟接入初阳港。02:22 切换白鹭，02:53 切换海燕。03:45 接入一条已经试跑过的航线，03:57 打开海图，之后手动与辅助驾驶交替取回记录。两段实机录像都使用固定仿真步长，声音来自独立游戏混音。

审片页提供 14 个跳转。片名上方的镜头号可链接到当前帧。按 A 固定参考帧，再拖动时间轴。按 N 可以写意见。两个镜头交叠时，导出的备注包含两个相机的相邻底片定位。意见只保存在当前页，关闭前导出。录制与演示均未读取私人的游戏进度。

### 读进近仪表

左上角的航时倍率说明两个时钟的关系。经过一秒操作，船上可能已经走了十几秒。航标倒计时使用操作时间，玩家仍然有完整的调整窗口。飞船在初阳港上空收油，以四具升力舱制动。接近地面后，地速是剩余距离对舰上时间的变化率。重新开局改变坠毁坐标，中段会调整，最后一公里仍与停机坪等距。

### 各站的物理目标

| 前哨 | 载具与任务 | 现场依据 |
| --- | --- | --- |
| 初阳港 | 岩獾送达舰钟 | [车载守时单元](../zenith/Clock.jpg)和光纤插接头 |
| 南风岬 | 白鹭对准轨道导频 | [受电阵列](../zenith/Orbit.jpg)，以授时和食季选择工作窗口 |
| 盐湾 | 海燕恢复水听器 | [浮标与养殖设施](../zenith/Sonar.jpg)，为海缆授时 |
| 垂园 | 岩獾校准种源库 | 温室和库门控制器之间的地面接驳 |
| 熔线 | 岩獾登记船坞信标 | [车道、泊位和冶炼设备](../zenith/Chart.jpg) |
| 长夜台 | 白鹭校准山脊时标 | 观测台的光学口径和高空扫描点 |

地表、建筑和任务使用同一份 [测量坐标](../../unreal/Source/PastPerihelion/MeridianMotion.cpp)。地图来自实机地形，已知的基础设施和到过的航线可以显示，未探测的第二采样点仍需扫描。各站是围绕前哨的独立驾驶区，跨站时切换到当地载具。

## English

**Start on the flight deck.** The first pair of stills above shows the same deck before the burn and during cooldown. Heat rejection continues after cutoff. The third and fourth show the transition to the equator. Distant terrain should fade without a hard line across the ocean. The four lift pods unfold eight independently placed shoes.

### What to compare

- **Film, 4 min 46 s**　The iris opens into a weld. Look for the withdrawing jig around 00:09, the heat test and deployment around 00:29, then departure at 00:58. At about 01:59, 03:15 and 04:34 the clock has an external reference, loses it, then wakes on local power. Captions are off initially.
- **Trial, 55 s**　Pressure, propulsion and life support start at 00:09, 00:16 and 00:26. After 00:35 the operator pans the lens, steers the hull, then presses V to inspect the back of the ship. The burn runs from 00:45 to 00:50. Watch the shutters after cutoff.
- **Meridian, 5 min**　The tugs take the weight at 00:22. Pod installation starts at 00:31 and lift-off at 00:44. The clock reaches Morrow at 01:56. Switch to Heron at 02:22 and Petrel at 02:53. Join the recorded fleet run at 03:45 and open the chart at 03:57. The pilot uses manual and assisted driving to recover a second field note. Both gameplay takes use fixed simulation steps and isolated game audio.

There are 14 shortcuts. The shot number above the title links to the current frame. Press A to pin a comparison frame, scrub and press N to take notes. During optical overlaps the notes reference the nearest exposure from both rolls. Export the notes before closing the page. Both gameplay recordings use a fresh test profile.

### Reading the approach instruments

Ship time shows how many seconds pass on board per second at the controls. Gate timers stay in player time. The ship cuts its stern engines and brakes on four lift pods. Ground speed is the rate of change of the measured distance in ship time. Each new voyage starts at a different crash site. The middle of the trajectory adapts and the final kilometre remains tied to the landing marks.

### Physical objectives

| Station | Craft and task | Local evidence |
| --- | --- | --- |
| Morrow | Badger delivers ship time | [Reference clock](../zenith/Clock.jpg) and optical service lead |
| Cape Auster | Heron aligns the orbital pilot | [Downlink array](../zenith/Orbit.jpg), beam availability changes around eclipses |
| Brinewater | Petrel reconnects the hydrophone | [Buoy and fish pens](../zenith/Sonar.jpg) on the cable route |
| The Terraces | Badger synchronises the seed bank | Ground terminal outside the environmental lock |
| Cinder | Badger registers the yard beacon | [Road, slips and foundry](../zenith/Chart.jpg) |
| Vigil | Heron calibrates the ridge reference | Observatory aperture and aerial survey point |

The [survey data](../../unreal/Source/PastPerihelion/MeridianMotion.cpp) defines terrain, buildings and tasks together. The chart contains permanent infrastructure and learned tracks. Unseen caches still require a sweep. Each outpost has a local operational area. Changing stations opens the corresponding local vehicle network.

## 验证与复现 / Checks and reproduction

[摄影与导出 / Photography and output](../../unreal/Art/Zenith/README.md) · [试玩手册 / Player guide](../../unreal/Playtest.md) · [原有混音 / Original mix](../../unreal/Audio/README.md)

在完整源码的 `unreal` 下运行。启动测试器前先构建本项目的 Win64 Development Editor。图像录制使用专用目录，以免碰到个人档。长录像留出至少 62 GiB 空间。

Run from `unreal` after building the Win64 Development Editor target. Capture in a dedicated directory, with at least 62 GiB free for the long take.

```powershell
$engine='D:/Unreal/UE_5.8'
$bl='D:/Blender/blender.exe'
python Tests/PrismAssets.py
python Tests/MeridianAssets.py
python Art/Zenith/Splice.py
& ./Tests/PrismRules.ps1
& ./Tests/MeridianRules.ps1 -Diary
& ./Tests/MeridianProfiles.ps1
& $bl -b --factory-startup --offline-mode --disable-autoexec --python-exit-code 17 -P Tests/ZenithClearance.py -- "$PWD/Content/Geometry/Flotilla.m11"
& $bl -b --factory-startup --offline-mode --disable-autoexec --python-exit-code 17 -P Tests/ZenithInterfaces.py -- "$PWD/Content/Geometry/Flotilla.m11"
& ./Tests/MeridianPlay.ps1 -Engine $engine -Mode Samples
& ./Tests/MeridianPlay.ps1 -Engine $engine -Mode Movie
& ./Tests/PrismInstall.ps1 -Compact
& ./Tests/PrismInstall.ps1 -Compact -English
```

编辑器可用 `-game -PrismPhoto -RenderOffscreen -UseFixedTimeStep -FPS=30` 分别搭配 `-ZenithProof`、`-ZenithDock` 和 `-ZenithPorts`。请给每次试验分配新的绝对 `-UserDir`。三项分别观察天空与输入、安装与接地、全站驾驶与本地海图。开发时的独立目录不随源码提供。安装检查在虚幻视口内部发送模拟鼠标事件，测试三种载具的独立环视、Alt、回正和开关海图，实际鼠标手感和不同机器的性能需要分别体验。

Run the editor with `-game -PrismPhoto -RenderOffscreen -UseFixedTimeStep -FPS=30` and one of `-ZenithProof`, `-ZenithDock` or `-ZenithPorts`. Supply a new absolute `-UserDir` on each run. The three fixtures cover the sky and controls, refit and contact, then every vehicle and local chart. The test profiles remain separate from the source. The install check sends synthetic events through the UE viewport to test independent pan, Alt, re-centring and the chart for all three craft. Hardware feel and performance still depend on the physical machine.
