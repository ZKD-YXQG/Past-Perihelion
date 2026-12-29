# ASTERIA 07  /  舰体图册

## 简体中文

**接头**　CP-171 的两端都有通孔。接头沿轴线前进，六个凸耳穿过相应槽口，锁圈才转到止挡。绿灯确认锁紧。近景可在总装第 1117 帧附近开始看。

**散热翼**　六个固定轴承座连接两侧配管。每个转轴携带一列散热片和支承件。管道留在各自组件上，撞击后可分离。总装第 1851 帧附近可以看展开。检查脚本只覆盖指定运动副和帧区间，未验证全船每一对静态装饰件。

**0.1.0 接力 · 36 秒总装**　观察移动焊车、六台推进器托架和分段吊装。早期配图用于说明舱位。新版镜头见母工程和审片页。总装动画与舱内自检共 58 秒。

![合壳前的两舷设备、龙骨与耐压舱](../../../docs/kepler/BeforeCloseout.jpg)

[船坞验收时的完整外形](../../../docs/kepler/Assembly.jpg)

从 Windows 包的 **Start-HD.cmd** 启动。主菜单选 **系统剖视**，拖动旋转，滚轮或双指缩放。Q、E 切换系统，R 复位。先在「总装」看左右两列设备，点部件名拉近。切到「逐层剖视」，用箭头换层和肋位。若已在图册选过舱号，点「三维剖视」会直接定位。

**从一扇门检查三条线路**

从 D07 的 07 左舷开始，打开 **通道 H**。点绿色的 `R 07-08-P` 经过救援旁通道，到达计算机房。金色舱号沿中央走廊通向前后舱，X 指向对舷。蓝色标牌通往上一层或下一层梯口。切到 **配电 B**，可以沿供电线查到舷侧反应堆，点舱号放大接线端。**送回风 T** 分别标出新风与回风管的长度。再点原按钮收起线路。触摸屏可直接点右下方的三个按钮。

每间舱室可以追查三条线路。D08 检修廊与 D09 回收滑台各有入口，共用一处供电及一对风口。所有长度均沿建模使用的管线中心线测量。同一处通道的往返方向分别计入可选路径。

「总装」移除了外壳。其他页面只显示选定设备和管路。亮点演示管线图中的 13 条代表性路径。实际飞行时，喷口、灯光、阀门声和姿态响应由同一组阀门开度控制。剖视展示建造构型，不模拟坠毁后的实时流体压力。

| 位置 | 怎么检查 |
| --- | --- |
| 反应堆 RX、转换机 GEN、整流柜 INVERTER | 从整流柜沿高压母排 HV 找到 15 个肋位的分电箱。各舱室有独立取电端，主控另有两路遥测。 |
| 燃料匣 PELLET、工质储罐 T1 / T2 | 两只独立燃料匣供给反应堆。两舷四只储罐各配增压瓶，另经输送泵及联通管给主机送工质。主管 CP 171 的套筒推进后才旋入锁止位。 |
| 姿态控制 | 打开「姿态控制」看一次右转。艏左 FP 向左喷气，艉右 AS 向右喷气，松手后 FS 与 AP 反推。俯仰使用成对的上下喷口，差动控制滚转。 |
| 散热翼 | 六台主机和两座反应堆接入两舷换热器。跟随热、冷两条线路查看六组翼根和 48 片散热板。 |
| 舱内生命保障 | 左侧送风、右侧回风，分区接口接入全部舱室。储水罐、净化泵、培养筒和用水点另有水路。 |

母工程视图层 03 按 11 类管路分组，04 按甲板和肋位分组。在对象自定义属性中查找 Address 和 Socket，可在内嵌的 Services.json 与 Propulsion.json 中找到首末端和喷口数据。九段耐压舱的八个接口由相邻舱段分别携带半副接头。检查时可隐藏界面外侧的一个集合，看另一半的压紧面。

试航按 V 切换传感器，WASD 控制姿态。小金菱形预示松手后的朝向，待转速下降再按空格点火。主机与姿态喷口按模型上的位置和朝向计算力矩。质量、惯量、推力与阀门时间均为游戏参数。碎石由值守程序处理。读到旧版拦截阶段的存档时，游戏从辐射前沿续播。

在主菜单或暂停菜单打开 **舰体图册**。上方纵剖面按实际分段长度绘制，下方按钮等宽，方便在小屏幕上选舱。先选 D05 至 D10，再选左舷 P 或右舷 S。图册会标出舱号、纵向范围和附近的梯井。坠毁后的设备状态取自主控当前读数。只有已映射到据点的设备才显示通断情况。

打开 `Asteria-Assembly.blend`，第 1513 帧在合壳之前，第 2160 帧为合拢状态。视图层 **02 / Cutaway** 隐藏外壳、散热翼、船坞和天体。按甲板和肋位展开集合即可单独查看舱室。全舰坐标采用米，艏向为 +X，左舷为 −Y，D07 地板为 Z=0。394 米指中央耐压段的长度。外部推进器与艏部整流结构另计。

| 位置 | 建造用途和剧情入口 |
| --- | --- |
| 07-06-P | 分电间，连接应急供电回路与救援通道 |
| 07-07-P / S | 036 至 079 号休眠舱。065、069、073 属于同一排，左舷经旁通道连接 LOCK-P |
| 07-08-P | 独立机房，恢复计算资源 |
| 05-09-P | 种源培养室，关联育种舱 |
| 08 / 09-13-P | 上层检修廊与下层滑台共用一个回收船坞，外闸为 BAY-P，运行状态关联无人机坞 |

[舱室表](FramesPlan.py)是 Blender、离线 `Decks.json` 和[游戏图册](../../Source/PastPerihelion/PrismDecks.cpp)共用的数据源。179 间舱室、90 段中央走廊、两处舷外接口由 293 条边连接。通达性检查只验证图结构。船坞镜头使用总装模型，走廊和休眠区近景使用带设备与磨损细节的专用布景。现阶段没有把 179 间舱室全部做成可步行关卡。

每局在曙光北纬 48° 至 71°59′ 范围内产生一个随机坠点。预定目标是赤道附近的无冰温带。航向确认不会选择坠点。同一航程的存档与重试沿用原坐标，旧存档按原始环境类型匹配北侧坐标。当前地表仍为同一张手工布局的冰原地图。

## English

**Coupling**　Both ends of CP-171 have open bores. Six lugs travel through their slots before the collar turns to its stop. The green indicator confirms the lock. Start near assembly frame 1117.

**Radiators**　Six bearings meet the coolant plumbing. Each shaft carries its own bank of tiles and fittings. Pipe segments belong to the appropriate detachable assembly. See the deployment around frame 1851. The checks cover selected moving pairs and intervals. Static trim throughout the entire vessel has not been exhaustively tested.

**0.1.0 Relay · 36-second assembly**　Look for the rail welder, six drive cradles and pressure drum lifts. Earlier stills illustrate the layout. Use the Blender master and viewer for the new shots. The first reel, including boot, runs 58 seconds.

![Machinery, keel and pressure hulls before closeout](../../../docs/kepler/BeforeCloseout.jpg)

[Completed ship at acceptance](../../../docs/kepler/Assembly.jpg)

Launch **Start-HD.cmd**. Open **Ship systems**, drag to orbit, scroll or pinch to zoom, use Q and E to browse and R to reset. Click a part name to focus. The deck view has controls for deck, frame and side. **Inspect in 3D** jumps to the room selected in **Deck plans**.

**Follow a hatch and trace the utilities**

Select D07 frame 07 port and choose **Access H**. Select the green `R 07-08-P` tag to follow the rescue bypass to the computer room. Amber tags follow the central passage and X crosses to the opposite side. Blue tags follow a ladder. **Power B** traces the feed back to the reactor. Select the room number to zoom to its terminal. **Airflow T** shows the supply and return lengths. Choose the active control again to hide the traces. All three controls sit on the lower right on touchscreens.

Each of the 179 rooms has three traces. The D08 gallery and D09 cradle use separate entrances but share the same electrical connection and vent pair. Lengths follow modelled pipe centrelines. Navigation links count both directions through a hatch.

Assembly removes the outer shell. Other pages isolate components and service lines. Markers illustrate 13 directed paths through the as-built networks. In flight, the valve state controls plume, light, sound and torque. The cutaway depicts connections at construction time. It does not calculate post-crash fluid pressures.

| Location | Inspection |
| --- | --- |
| Reactor RX, converter GEN and rectifier INVERTER | Follow HV to the distribution panels at 15 stations. Each room has a power tap. The core also has two telemetry paths. |
| Fuel cassette PELLET, tanks T1 / T2 | Two independent cassettes feed the reactors. Four pressurised propellant tanks feed the drives through pumps and a cross-tie. The CP 171 sleeve extends before the locking collar turns. |
| Attitude control | Bow port FP exhausts to port and aft starboard AS to starboard to turn right. FS and AP brake on release. Dorsal and ventral jets combine for pitch and operate differentially for roll. |
| Radiators | Six drives and two reactors connect to the heat exchangers. Follow hot and cold lines to six roots and 48 radiator leaves. |
| Life support | Supply on the port side and return on the starboard side serve each compartment. Water lines connect reservoirs, filters, nursery drums and taps. |

View layer 03 separates 11 circuits. Layer 04 groups interiors by deck and frame. Match the Address and Socket properties with the embedded Services.json and Propulsion.json files. At all eight interfaces, each pressure section carries its own half of the coupling. Hide a neighbouring section to inspect the mating face.

V switches between sensor feeds during the trial. Steer with WASD. The small gold diamond predicts the heading after release. Wait for rotation to settle before holding Space. Forces and torques use the actual outlet positions and normals. Mass, inertia, thrust and valve timing are fictional gameplay values. Guidance handles the debris. A save from the retired interception phase resumes at the radiation front.

Open **Deck plans** from the title or pause menu. The profile is scaled by frame length. The controls underneath use evenly sized targets for touch screens. Pick D05 through D10, then port (P) or starboard (S). The readout shows the room address, longitudinal extent and nearby ladder trunk. Only equipment mapped to a field order reports live power state after the crash.

Open `Asteria-Assembly.blend` at frame 1513 before closeout or 2160 to see the assembled ship. The **02 / Cutaway** view layer hides both outer hulls, radiators, gantry and sky. Collections branch by deck and frame. Distances are in metres. The bow faces +X, port is −Y, and the floor of D07 is at Z=0. The pressure core spans 394 m, excluding the propulsion section and nose.

| Address | Equipment and story connection |
| --- | --- |
| 07-06-P | Distribution board, backup power and rescue bypass |
| 07-07-P / S | Berths 036–079. The three surviving berths 065, 069 and 073 share one row. The port bypass leads to LOCK-P. |
| 07-08-P | Server vault and compute recovery |
| 05-09-P | Seed laboratory, linked to the nursery |
| 08 / 09-13-P | One two-level recovery dock, with inspection gallery, transfer skid and BAY-P outer shutter. Telemetry comes from the drone bay. |

[FramesPlan.py](FramesPlan.py) drives Blender, the offline `Decks.json` and the [in-game registry](../../Source/PastPerihelion/PrismDecks.cpp). The graph connects 179 rooms, 90 passage segments and two external gates with 293 edges. Graph reachability is checked separately from geometry. The wide shot uses the assembly rig. Corridor and ward close-ups use dedicated higher-detail sets. The six cut decks are inspectable models. The game has no continuous walkable level for all 179 rooms.

The planned destination is the temperate, ice-free equator. Each new voyage rolls one impact coordinate between 48° and 71°59′ N. Retrying and loading retain the site. Older saves match their former region to a northern coordinate. The surface still uses the same authored ice-field layout.

## Rebuild / 复现

在 `unreal` 目录运行。使用 PowerShell 7、Blender 5.1、FFmpeg、项目的 Python 环境和本地 Kepler 输入。给新剪辑指定独立工作目录。快速重建时，`--reuse-hd` 从 0.0.8 的 Work/Picture 取回总装以外的 24 个高清镜头。重做其中失效与断联的信号处理。以下命令需要相应的制作底片。试玩包和源码里已包含可直接播放的六卷成片。不同时间轴的影片包请分开安装。

Run from `unreal` with PowerShell 7, Blender 5.1, FFmpeg and the project Python environment. Use a new studio directory. The example needs the 24 non-assembly HD camera clips from the 0.0.8 Work/Picture folder. The failure and disconnect clips are reprocessed. The game and source already contain the six finished reels.

```powershell
$w='D:/Studio/Relay010'
$archive='D:/Studio/Kepler008'
$master="$w/Review/Asteria-Assembly.blend"
$blender='D:/Blender/blender.exe'
python Art/Prologue/Propulsion.py
python Art/Prologue/Chart.py
python Art/Prologue/FieldLaw.py
python Art/Prologue/CircuitBook.py
python Art/Prologue/PrismReel.py
python Art/Prism/TypeCase.py
& $blender -b --factory-startup --disable-autoexec --offline-mode --python-exit-code 1 -P Art/Prologue/BuildPorts.py
./Art/Prologue/Develop.ps1 -Studio $w -Archive $archive -List assembly -Proof study -Quality 10
foreach ($check in 'Art/Prologue/VerifyWorks.py','Tests/KeplerLens.py','Tests/KeplerBulkheads.py','Tests/EchoFits.py','Tests/RelayFits.py','Art/Prologue/WorksExport.py','Art/Prologue/RelayExport.py') {
    & $blender -b --factory-startup --disable-autoexec --offline-mode $master --python-exit-code 1 -P $check
    if ($LASTEXITCODE) { throw $check }
}
python Tests/KeplerServices.py --strict
python Tests/KeplerFeeder.py
python Tests/NozzleAudit.py
python Tests/RelayEnvelope.py
python Tests/KeplerContinuity.py
./Tests/PrismRules.ps1
& $blender -b --factory-startup --disable-autoexec --offline-mode $master --python-exit-code 1 -P Art/Prologue/ExposeAssembly.py -- "$w/Frames/1920_60/assembly" 1 2160 14
./Art/Prologue/Develop.ps1 -Studio $w -Archive $archive -List 'interrupt' -Width 1920 -Quality 10
./Art/Prologue/Develop.ps1 -Studio $w -Archive $archive -List 'sentience,graze,corehit' -Width 1920 -Quality 12
./Art/Prologue/Develop.ps1 -Studio $w -Archive $archive -List 'burn,wake,limb,shield,coast,bowshock,strikeice' -Width 1920 -Quality 10
python Audio/KeplerMix.py "$w/Work/Mix"
python Art/Prologue/PrismPrint.py $w --study --archive "$archive/Reels" --reuse-hd 'D:/Studio/Previous/Work/Picture' --sound-dir "$w/Work/Mix" --screening --deploy
python Tests/PrismPresentation.py "$w/Review" --study --reels Content/Movies
python Tests/PrismExposure.py $w --study --screening
python Art/Prologue/CutRoom.py $w --study -o "$w/Review/CutRoom.html"
python Tests/KeplerCutMap.py "$w/Review/CutRoom.html"
python Tests/PrismAssets.py
./Tests/PrismPlay.ps1 -Mode PrismServiceProof -Gallery WorksOverview -Compact
./Tests/PrismPlay.ps1 -Mode PrismShipTouch -Gallery WorksTouch -Compact
./Tests/ShipHandling.ps1 -Gallery ShipTrial
./Package.ps1 -Platform Win64 -HDOnly
./Bundle.ps1 -HD
```

The mesh audit checks the two end rings of every run. The clearance test measures line radii along the rounded route outside shared junctions. The lens test samples the 2,160 camera positions. A separate set of 2,511 rays checks the main passages, open pressure doorways, rescue bypass and selected duct and data penetrations at the installed pose. EchoFits samples 2,940 positions across 81 assembly checks. These include both sides of the ship, the draw between drums and 85 samples of the opening D07 doors. These checks do not cover every moving mesh pair or every decorative bracket.

端面检查覆盖每条管路的两端。间隙检查覆盖圆弧转角和管径，排除共同接入设备内部的部分。镜头检查覆盖 2,160 帧。另用 2,511 条检测射线抽查组装完成后的主走廊、开敞舱门、救援通道、通风孔和信号线穿舱孔。EchoFits 另测 81 组装配关系、2,940 个位置，涵盖左右两舷、相邻耐压舱收紧和舱门开启的 85 帧。检查范围未覆盖所有运动部件和装饰支架之间的碰撞。

## 设计参考 / Design reference

总体布置参考[美国国家档案馆的船舶图档说明](https://www.archives.gov/research/cartographic/ship-plans)及[美国国家公园管理局收录的 Massachusetts 战列舰图纸](https://npgallery.nps.gov/GetAsset/0f0ce97a-148b-4d39-ab8c-25a4f336fcd3#page=19)。参考了分层平面图和纵剖面对齐的表达方式。星舰尺寸、分舱、结构和图形均为本项目设计。

The deck plans and profile share frame references, following the drafting conventions illustrated in the linked archival drawings. The spaceship layout, dimensions and graphics are original to this project.

承力桁架和公共管线的布置参考了 [NASA 的空间站桁架图](https://www.nasa.gov/image-article/integrated-truss-structure-diagram/)。主推进、姿控和散热分工参考了 ESA 对猎户座飞船[推进系统](https://blogs.esa.int/orion/2022/11/21/how-to-fly-orion-propulsion/)和[热控系统](https://blogs.esa.int/orion/2023/02/03/how-to-fly-orion-thermal/)的介绍。星舰的几何、设备型号与性能为原创设定。

The NASA truss illustration informed the routing of shared services along structural members. ESA's Orion propulsion and thermal articles informed the separation of functions. The hull, components and simulation values belong to this fictional vessel.
