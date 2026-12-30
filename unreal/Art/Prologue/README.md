# 天穹 · Zenith   /   0.1.2

本版沿用六卷总时长和音轨位置，画面按 [新版剪辑表](../Zenith/Splice.py) 重新编排。检修光圈、推进器测试、离港和舰钟由三个独立 Blender 工程提供。全片含 45 个镜头和 28 处重叠转场。重建和授权说明见[天穹摄影笔记](../Zenith/README.md)。下方保留上一版的镜头和素材说明。

The six reel durations and audio sync marks are unchanged. The [new cut list](../Zenith/Splice.py) covers 45 shots with 28 optical overlaps, including the inspection iris, propulsion test, departure and time reference from three independent Blender scenes. See [Zenith camera notes](../Zenith/README.md#english) for regeneration and credits. Earlier shot and source notes follow.

## 子午线 · Meridian    /    0.1.1

画面沿用 0.1.0 的六卷剪辑。声音制作请用 [MeridianMix](../../Audio/MeridianMix.py) 和 [导入说明](../../Audio/README.md)。重建旧版剪辑后还需重新分离音乐。直接用当前源码生成试玩版可跳过此步骤。

The image cut is unchanged from Relay. Use [MeridianMix](../../Audio/MeridianMix.py) and the [import notes](../../Audio/README.md) after rebuilding older picture prints. A checkout already has the game reels and music layers.

## 接力 · Relay    /    0.1.0

[游戏美术 / Game art](../Prism/README.md) · [镜头表 / Edit](PrismReel.py) · [音轨 / Audio](../../Audio/README.md) · [素材 / Credits](../../ART.md)

[高清总装预览与建模说明 / HD study and modelling guide](Shipyard.md)

**4 分 46 秒 / 4 min 46 s · 25 组底片 / source clips · 17,160 帧 / frames · 60 fps**

| 卷 / Reel | 秒 / s | 镜头 / Shots | 交还玩家的操作 / Handoff |
| --- | ---: | --- | --- |
| Yard | 58 | assembly, join, bootstrap, genesis, post | 检查系统，试航 / Check systems and pilot the ship |
| Berth | 56 | burn, crossing, vault, stasis | 上传航线，交班 / Upload the planned course and enter standby |
| Approach | 64 | limb, wake, shield, interrupt, sentience, answer | 自动续播 / Continue directly to Front |
| Front | 28 | nova, flash, failure, disconnect | 最后一次点火 / Last burn |
| Strike | 25 | graze, corehit | 30 秒应急电源 / 30 seconds of emergency supply |
| Land | 55 | coast, bowshock, strikeice, hush, pulse | 自检和复苏 / Diagnose the ship and revive a crew member |

### 接力 · Relay

[船坞](Shipyard.md)使用 12 段机位。25 卷摄影底片剪为 26 段。第三卷把舰桥的 900 帧拆为 480 帧请求与 420 帧接管，中间插入 480 帧棱镜唤醒。超限后只有一道入射脉冲。初次开机沿用六束光汇聚的镜头。六卷影片之间的离坞测试、最后变轨和 30 秒倒计时均为实机操作。[脚本](../../Tests/EchoWitness.inl)是按 60 Hz 录制的玩法预览。

The [shipyard](Shipyard.md) uses twelve camera positions. Twenty-five camera rolls form twenty-six editorial sections. The 900-frame bridge roll supplies 480 frames of requests, then 420 frames of takeover. A 480-frame prism wake sits between them. The wake has a single incoming pulse. Installation still uses six converging beams. The preflight checks, last burn and 30-second reserve are playable between reels. The [capture script](../../Tests/EchoWitness.inl) exercises these at 60 Hz.

## 旧版制作记录 / Original 0.0.8 production notes

以下图例与时间码属于上一版。 / The following plates and timecodes refer to the earlier cut.

| 三段合拢 / Three carriages | 密封到位 / Both seals seated |
| --- | --- |
| ![三段合拢 / Three carriages](../../../docs/kepler/Yard.jpg) | ![密封到位 / Both seals seated](../../../docs/kepler/Docked.jpg) |

<details>
<summary>01–02　从第一束光到最后一位值班员 / First light to last watch</summary>

| 控制台通电 / Bus diagnostics | 六条光路同步 / Clock lock |
| --- | --- |
| ![控制台通电 / Bus diagnostics](../../../docs/kepler/Bootstrap.jpg) | ![六条光路同步 / Clock lock](../../../docs/kepler/Genesis.jpg) |

| 主控首次上线 / Commissioning | 六台引擎点火 / Ignition |
| --- | --- |
| ![主控首次上线 / Commissioning](../../../docs/kepler/Dawn.jpg) | ![六台引擎点火 / Ignition](../../../docs/kepler/Drive.jpg) |

| 清洁车请求通行 / K-04 at the lock | 休眠区全景 / Stasis ward |
| --- | --- |
| ![清洁车请求通行 / K-04 at the lock](../../../docs/kepler/Porter.jpg) | ![休眠区全景 / Stasis ward](../../../docs/kepler/Aisle.jpg) |

[同一排休眠舱的近景 / Close-up of the same row](../../../docs/kepler/Berth.jpg)

</details>

<details>
<summary>03–04　从护盾偏转到主控降级 / From deflection to link loss</summary>

| 左舷散热翼和泵舱 / Port cooling banks | 偏转脉冲 / Deflection |
| --- | --- |
| ![左舷散热翼和泵舱 / Port cooling banks](../../../docs/kepler/Radiators.jpg) | ![偏转脉冲 / Deflection](../../../docs/kepler/Deflector.jpg) |

| 02:03.15　请求接管 / Wake request | 主控重启 / Back online |
| --- | --- |
| ![02:03.15　请求接管 / Wake request](../../../docs/kepler/Watchdog.jpg) | ![主控重启 / Back online](../../../docs/kepler/Console.jpg) |

| 主控追踪轨迹 / Tracking | 02:27.50　辐射前沿 / Radiation front |
| --- | --- |
| ![主控追踪轨迹 / Tracking](../../../docs/prism/Watch.jpg) | ![02:27.50　辐射前沿 / Radiation front](../../../docs/kepler/Front.jpg) |

| 02:30.67　应急回路 / Emergency circuit | 02:33.75　雷达假回波 / False returns |
| --- | --- |
| ![02:30.67　应急回路 / Emergency circuit](../../../docs/kepler/Reserve.jpg) | ![02:33.75　雷达假回波 / False returns](../../../docs/kepler/Echo.jpg) |

| 惯导失去基准 / Reference lost | 棱镜断联 / Link loss |
| --- | --- |
| ![惯导失去基准 / Reference lost](../../../docs/kepler/LastFix.jpg) | ![棱镜断联 / Link loss](../../../docs/prism/Surge.jpg) |

</details>

<details>
<summary>05–06　从左舷破口到触地重启 / From the breach to ground restart</summary>

| 03:00.28　泵舱受击前 / Before the hit | 03:02.73　外壳破裂 / Drive breach |
| --- | --- |
| ![03:00.28　泵舱受击前 / Before the hit](../../../docs/kepler/Quench.jpg) | ![03:02.73　外壳破裂 / Drive breach](../../../docs/kepler/Breach.jpg) |

| 03:23.93　大气层再入 / Atmospheric entry | 03:37.12　冰板破裂 / Ice fracture |
| --- | --- |
| ![再入激波与尾流 / Bow shock and wake](../../../docs/kepler/Shock.jpg) | ![破裂的冰层 / The ice gives way](../../../docs/kepler/Landing.jpg) |

| 03:49.57　曙光冰原 / The ice field | 03:59.52　触地重启 / Ground restart |
| --- | --- |
| ![破损的左舷与积雪 / Breached port side in snow](../../../docs/kepler/Icefield.jpg) | ![监护读数 / Vital signs](../../../docs/kepler/Vitals.jpg) |

</details>

### 在本机审片 / Local review

[审片页](CutRoom.py)从成片提取缩略图，依据同一份镜头和字幕表生成[离线页面](CutRoom.html)。先完成下方影片重建，再运行本节的命令。用浏览器打开生成的 Review.html，保留相对路径。页面不上传媒体和笔记。

After assembling the film below, run this command to extract thumbnails and build a [local viewer](CutRoom.py) from the same edit and caption list. Open the generated Review.html in a browser. Keep relative file locations intact. No pictures or notes are uploaded.

```powershell
python Art/Prologue/CutRoom.py $work -o "$work/Playtest/Review.html" --frames
```

时间码按分、秒、帧显示。方向键逐帧移动，A 固定一帧，选择另一个镜头并排对照。N 添加笔记，导出的文本包含两个时间码、镜头名和对应文件编号。浏览器定位可能有误差。保留底片时用 `--frames` 打开精确的 JPEG。只有成片时省略这个参数。刷新或关闭页面前请先导出笔记。

Timecode shows minutes, seconds and frames. Use the arrow keys to step, press A to pin the current frame and pick a second shot to compare. Press N to take notes. Export the text before closing or reloading the page. It includes both timecodes, shot names and file numbers. Browser seeking may vary. Use `--frames` to inspect the exact JPEGs when available, or omit it to work with the two finished videos alone.

### 影片与交互

影片共 240 秒。下表时间按独立放映版计算，游戏中的接管时间由玩家决定。两段棱镜空间镜头 *sentience* 与 *disconnect* 沿用上版原生底片，合计 14 秒。其余 23 镜为本版制作。所有镜头都能从本版脚本重新渲染。宽银幕主版为 3840 × 1608，高清版为 1920 × 804，逐帧采样 60 fps，无插帧。放映版带六章和中英文字幕，文字模式保留 42 条记录和交接操作。

| 时间 | 镜头与衔接 |
| --- | --- |
| 00:00 | [承力骨架](../KeplerHull.py)、[水舱与推进器基准](../KeplerStations.py)和 [船坞吊装](Drydock.py)共用米制坐标。[三段舰体](DockPlan.py)沿两条导轨合拢。推进段和舰艏在 8.90 秒和 10.30 秒停稳，10.80 秒锁紧。检修盖在三号推进器焊接时打开。 |
| 00:16 | [控制台](BootDisplay.py)开始自检。22 秒进入[主控内部](FirstLight.py)，六路信号依次抵达。29 秒切回投射器。刹车、触点和六路回声都在[独立混音](../../Audio/KeplerMix.md)中标出了时刻。 |
| 00:43 | [K-04](Porter.py)停在读卡器前。两侧压力确认后退锁、开门。轮速按左右轮实际路程计算。[过道与休眠区](PassagePlan.py)共用一条 27 秒的轨迹，跨镜头保持每秒向前 1.276 米。 |
| 00:54 与 01:12 | 远景、近景与重启后的监护屏都从[同一只休眠舱](Sleeper.py)生成。沈牧、叶乔和贺岚的舱号依次为 065、069、073，字幕用 BAY 标记。座椅随身铭牌上的 ENG 017、GEO 026、FLT 003 来自[工牌表](Crew.py)。可单独打开[无人物的走廊工程](../Prism/Stillwater.blend)。 |
| 01:58 | [舰桥主控](ColdBoot.py)从待机逐步恢复。[值守程序](Watchdog.py)要求回充时间超过波次间隔，且所需转向超出 0.6°。两个条件共同持续 0.7 秒，在约 02:03.13 请求主控接管。 |
| 02:31 与 02:41 | [舰桥最后一帧](../../../docs/kepler/LastFix.jpg)停在任务时钟 128:42:34.98。断联镜头从棱镜内部回看同一次故障。两份记录的末尾对齐。[左舷倒计时](Telemetry.py)剩 15.4 秒，下一卷开始后 12 秒进入推进舱，3.43 秒后核心中弹。 |
| 02:47 | [弹道](Inertia.py)和[动力舱破裂](Breakup.py)分开记录飞行、接触、脱落和余热。[前景石](Flyby.py)在开拍前按最近距离确定尺寸，随后沿固定速度掠过镜头上方。七处擦痕由射线和真实外壳相交确定，散热叶片从铰接点脱落。 |
| 03:19 | [弓形激波](Thermosphere.py)、热层和冷却剂使用分开的体积场。撞击、失速与再入的五段[机位](Descent.py)采用线性移动和固定焦距。飞船受到阻力时仍会减速。 |
| 03:33.32 | [实际外壳接触点](ContactTrace.py)驱动[冰板破碎](IceBreak.py)、[裂缝延伸](IceScar.py)和冰尘。960 块刚体在压缩叙事时间内落定。[实机导出](../Prism/Salvage.py)保留显眼的残块与裂纹，避开舷梯。 |

### Film and playback

The screening runs 240 seconds. Its timings below exclude variable player control time. Two shots inside the prism, *sentience* and *disconnect*, reuse 14 seconds of original native frames. The other 23 were rendered for this edition. All 25 can be rebuilt from the current scripts. Both the 3840 × 1608 master and the 1920 × 804 copy use 60 independent exposures per second without interpolation. The screening has six chapters and two subtitle tracks. Transcript mode retains 42 cues and every handoff.

| Time | Continuity |
| --- | --- |
| 00:00 | The [pressure spine](../KeplerHull.py), [tank and engine locations](../KeplerStations.py) and [yard cranes](Drydock.py) share metric coordinates. [Three modules](DockPlan.py) move on two rails. The stern and bow stop at 8.90 and 10.30 seconds. The brakes lock at 10.80. The third engine is exposed for welding. |
| 00:16 | The [console](BootDisplay.py) starts diagnostics. At 00:22 the view moves [inside the prism](FirstLight.py). Six channels come online before the cut to the projector at 00:29. The [film mix](../../Audio/KeplerMix.md) tracks each brake, contact and return. |
| 00:43 | [K-04](Porter.py) stops at the reader. Pressure confirmation releases the latches before the door slides away. Each wheel turns by its actual path length. The [27-second aisle track](PassagePlan.py) advances at 1.276 m/s across both shots. |
| 00:54 and 01:12 | Wide shots, close-ups and the monitor at reboot share the [same cassette](Sleeper.py). BAY 065, 069 and 073 identify Mu Shen, Qiao Ye and Lan He’s physical stations. ENG 017, GEO 026 and FLT 003 are [crew badges](Crew.py). The [editable aisle](../Prism/Stillwater.blend) omits passengers and external plates. |
| 01:58 | The [bridge console](ColdBoot.py) resumes in stages. The [watch program](Watchdog.py) compares recharge time to wave spacing and steering demand to the 0.6° limit. Both violations must persist for 0.7 seconds. Handover begins at about 02:03.13. |
| 02:31 and 02:41 | The [last bridge frame](../../../docs/kepler/LastFix.jpg) reads 128:42:34.98. The prism replays the same failure from inside the core. The two logs end together. The [port countdown](Telemetry.py) shows 15.4 seconds left. The next reel runs 12 seconds to the drive close-up and another 3.43 seconds to impact. |
| 02:47 | [Ballistics](Inertia.py) and [fracture](Breakup.py) separate the approach, contact, release and residual heat. The [foreground rock](Flyby.py) gets a fixed size at setup based on closest approach and keeps its velocity as it crosses the top of the frame. Hull intersections place seven scars. Cooling leaves separate at their hinges. |
| 03:19 | The [bow shock](Thermosphere.py), heated boundary layer and escaping coolant use distinct volumes. Five [camera tracks](Descent.py) hold speed and focal length through impact and entry. Drag still decelerates the vessel. |
| 03:33.32 | [Contact with the actual hull](ContactTrace.py) triggers [slabs](IceBreak.py), [propagating fractures](IceScar.py) and ice dust. The shot simulates 960 bodies on a compressed clock. The [runtime export](../Prism/Salvage.py) keeps prominent rubble and fractures while preserving the ramp. |

### 重建 / Rebuild

从 `unreal` 目录运行。已有源码包含游戏所需网格与高清片源，仅重新制作影片时需要这些步骤。Blender 5.1 需支持 OpenVDB 和 NumPy。使用 PowerShell 7、VS 2022 x64、Python 3、NumPy、OpenCV、SciPy、Pillow、PyAV、pyloudnorm 及支持 AAC 的 FFmpeg。CPU 求解器使用 AVX2。将[四项外部输入](../Prism/Plates.json)放入独立工作目录的 `External`，先用[美术命令](../Prism/README.md#commands)重建变更过的模型。生成缓存时不要复用早期版本的底片目录。

Run from `unreal`. The source already contains runtime meshes and HD reels. These steps are for producing new footage. Use Blender 5.1 with OpenVDB and NumPy, PowerShell 7, VS 2022 x64, Python 3, NumPy, OpenCV, SciPy, Pillow, PyAV, pyloudnorm and FFmpeg with AAC. The CPU solver uses AVX2. Place [four input assets](../Prism/Plates.json) in `External` under a separate production root. Use the [art commands](../Prism/README.md#commands) to rebuild any edited models. Keep different camera or model revisions in separate negative directories.

```powershell
$b = 'D:/Blender/blender.exe'
$work = 'D:/Kepler008'
$env:PP_PLATES = "$work/External"
$env:PP_RATE = '60'
$env:PP_VOLUME_ROOT = "$work/Volumes"
if (!(Test-Path Saved/Reel/Seam.png)) { python Art/Prologue/Fabricate.py }
if (!(Test-Path Saved/Reel/Belt.exr)) { python Art/Prologue/Sidereal.py }
python Art/Prologue/MillFinish.py
python Art/Prologue/Telemetry.py --fps 60 --failure-only --refresh
python Art/Prologue/Bootstrap.py
python Art/Prologue/PrismReel.py
python Art/Prologue/ContactTrace.py
python Art/Prologue/Watchdog.py
python Art/Prologue/PassagePlan.py
python Art/Prologue/Descent.py
./Art/Prologue/BuildFlow.ps1
foreach ($kind in 'air','snow') {
  & $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/FlowBake.py -- $kind "$work/Volumes"
}
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/WeatherBake.py -- "$work/Volumes"
python Audio/PrismStage.py "$work/SoundDesk/Mix" --ffmpeg ffmpeg
python Audio/KeplerMix.py "$work/SoundDesk/RevisionB" --ffmpeg ffmpeg
python Tests/KeplerSlipway.py
python Tests/KeplerContinuity.py
./Art/Prologue/PrismNegative.ps1 -Root $work -Blender $b -UsedWeldOnly
python Art/Prologue/PrismPrint.py $work --screening --deploy
python Art/Prologue/PrismPrint.py $work --screening --check
python Tests/PrismPresentation.py "$work/Deliverables" --reels Saved/KeplerReels
python Tests/PrismSound.py "$work/SoundDesk/Mix" --film "$work/SoundDesk/RevisionB" --installed
python Tests/KeplerFlicker.py Saved/KeplerReels/Berth_4K.mp4 --skip 540 --frames 780 --steady --track-pan
python Tests/KeplerDrift.py Saved/KeplerReels/Berth_4K.mp4 --skip 540 --count 780
python Tests/KeplerDrift.py Saved/KeplerReels/Berth_4K.mp4 --skip 1320 --count 840
```

`Production/3840_60/PAUSE` 用于在当前帧组结束后暂停。移走后重跑原命令，可续渲尚未完成的帧。`join` 逐文件核对 `weld` 第 181 至 420 帧。`PrismPrint.py` 默认使用 NVENC，可用 `--software` 切换至软件编码。`--deploy` 写入游戏的 `Content/Movies`，4K 游戏片源放在 `Saved/KeplerReels`。

Place `PAUSE` in `Production/3840_60` to stop after the active block. Remove it and repeat the command to resume missing frames. The `join` splice verifies exposures 181 through 420 of `weld` by hash. `PrismPrint.py` defaults to NVENC and accepts `--software`. The `--deploy` step updates `Content/Movies` and places the 4K game reels in `Saved/KeplerReels`.

造型参考 / Design reading · [ESA, hibernation pods](https://www.esa.int/ESA_Multimedia/Images/2019/11/Hibernation_pods) · [Space.com, spacecraft production design](https://www.space.com/34909-passengers-movie-starship-design-qanda.html) · [NASA, aerothermodynamics](https://www.nasa.gov/general/aerothermodynamics-branch-human-exploration-and-operations/). 造型与流场为原创美术模拟，未引入电影画面或配乐。The geometry and flow fields are original visual effects. No film footage or music was imported.

---

### 走廊闪烁复核 / Checking the corridor

[全画面检测](../../Tests/KeplerFlicker.py)把每帧的亮度分成 24 × 12 块，记录仅持续一帧的反向跳变。另用[局部检查](../../Tests/KeplerDrift.py)根据前后两帧估算运镜，对齐画面中同一小片墙面再检查中间帧。工具只输出统计和待复核的位置。灯管掠过边缘、门板让出视野都会影响读数。请在同一画幅、同一段落比较两个剪辑。影片本身不做补帧。

打开 `--track-pan` 时，工具仍记录固定网格的最大异常面积。对同一列有至少三个格子超限的区域，只用前一帧和后一帧拟合门框的水平移动，再与中间帧的像素核对。两侧的平均误差和中间帧的平均预测误差均须低于 3 级，列均值的匹配误差还须降至静止假设的五分之一以下。单独执行 KeplerDrift.py 可测试静止闪光、门框移动和移动中的闪光。

[The full-frame check](../../Tests/KeplerFlicker.py) measures luma reversals on a 24 × 12 grid. [The local check](../../Tests/KeplerDrift.py) estimates motion between the two outside frames of a triplet, then looks for unexpected changes on a moving patch of wall in the middle frame. Both yield measurements and review positions. Passing lights and the opening door can affect the numbers. Compare the same section and resolution across versions. Every frame in the film is rendered.

With `--track-pan`, the tool retains the original peak area. Where three or more tiles in a column exceed the threshold, it fits horizontal travel from the two outside frames alone. The column profile must fit more than five times better than a stationary feature. Both the pixel comparison between the two endpoints and the prediction of the middle frame must average below three luma levels for each tile. Run KeplerDrift.py without a movie to test stationary flashes, moving jambs and flashes over moving objects.

## 0.0.6 · 赤道航线 / Equator

[简体中文](#简体中文) · [English](#english) · [UE 5.8](../../README.md)

## 简体中文

0.0.6 的开场长三分钟，共 17 镜、10,800 个 60 Hz 采样时刻。Blender Cycles 逐帧渲染 3840 × 1608 宽银幕原画。为缩短制作时间，每镜使用 2 至 5 个路径采样、OptiX 降噪、最多三次反弹，关闭快门模糊。细小高光可能轻微闪动。影片没有插值帧。

- [Edit.py](Edit.py) 定义各镜头的顺序和时长。[Rail.py](Rail.py) 按主体距离、画幅和视轴旋转重排摄影机关键帧。
- [Transfer.py](Transfer.py) 构建埃吉尔、环带、曙光和首次偏转。[Telemetry.py](Telemetry.py) 同步雷达回波、姿态误差和六组线圈。[Projection.py](Projection.py) 在仪器上方绘制空间航迹。
- [Nova.py](Nova.py) 和 [Strike.py](Strike.py) 表现辐射抵达、推进舱撞击和无动力滑坠。[CloudDeck.py](CloudDeck.py)、[EntryWeather.py](EntryWeather.py) 与 [Ice.py](Ice.py) 处理穿云、热流、冰雾和积雪。动画采用压缩的叙事时间。
- [FlightLog.py](FlightLog.py) 是两种语言的字幕源，生成 UE 和 ArkUI 共用的时间表。游戏片源不烧录字幕，语言跟随菜单。独立放映版为 3840 × 2160，带上下黑边、字幕和 17 个章节标记。
- [配乐与声音制作](../../Audio/README.md) 含采样清单、分轨渲染和实机音效导入步骤。

### 复现方法

使用 Blender 5.1、PowerShell 7、Python 3、NumPy、Pillow、OpenCV、SciPy、PyAV、带 libass 和 AAC 的 FFmpeg。中文标题使用微软雅黑，英文标题使用 Bahnschrift。可通过环境变量 PP_TYPEFACE 指定仪表字体。需要预留至少 45 GB 工作空间。模型使用 Content/Geometry 的 ArkFlight、ArkGround、SiteSail 和 Vigil.topo。

从 unreal 目录运行下方[共用命令](#commands)。默认用 NVENC 编码，软件编码可以加 `-Software`。用 `-Shots 'nova,flash,failure'` 只渲染指定镜头。`-PrepareOnly` 仅重建仪表、字幕和环境贴图，`-PrintOnly` 仅合成齐全的原画。

每镜从第 1 帧开始，保存在工作目录的 `Negative/3840_60/<镜头名>`。在 3840_60 目录创建 PAUSE 可于镜头交界处暂停。移走后重跑，已存在的编号帧会被保留。换场景或改采样时另开目录，避免混入旧画面。合成时检查每张底片的 JPEG 尺寸和完整性、相邻重复帧、音轨、每帧时间戳与片长。游戏用的高码率和紧凑版放在工作目录，独立影片在 Deliverables。安装时依照 [UE 说明](../../README.md) 区分游戏与独立放映文件。

0.0.5 的低分辨率加光流补帧版本仍在 [历史标签](https://github.com/ZKD-YXQG/Past-Perihelion/tree/v0.0.5/unreal/Art/Prologue)。它用过 762 帧 3840 × 1608 和 1,666 帧 1280 × 536 原画，运动较快处可能出现重影。旧版 Photograph、Review 和 Finish 流程保留用于历史制作，重建本版请用 Equator。

<a id="commands"></a>
## PowerShell 7

```powershell
$work = 'D:/Equator'
./Equator.ps1 -Workspace $work -PrepareOnly
./Equator.ps1 -Workspace $work -Finish
```

If using a separate FL Studio mix, pass `-Mix "$work/Score/Latitude/Latitude.wav"`. Use `-Python`, `-Blender` or `-FFmpeg` to select local executables.

## English

The three-minute opening comprises 17 shots and 10,800 distinct time samples at 60 Hz. Blender Cycles renders each at 3840 × 1608. For turnaround, the default uses 2 to 5 paths per pixel, OptiX denoising, three bounces and no shutter blur. Fine highlights can shimmer. There is no frame interpolation.

- [Edit.py](Edit.py) sets the edit and durations. [Rail.py](Rail.py) retimes camera keys for subject distance, framing and optical-axis rotation.
- [Transfer.py](Transfer.py) builds Aegir, its ring, Eos and the first deflection. [Telemetry.py](Telemetry.py) synchronizes radar returns, attitude error and six coils. [Projection.py](Projection.py) projects a flight path above the console.
- [Nova.py](Nova.py) and [Strike.py](Strike.py) stage the radiation front, drive impact and unpowered descent. [CloudDeck.py](CloudDeck.py), [EntryWeather.py](EntryWeather.py) and [Ice.py](Ice.py) handle cloud layers, plasma, ice mist and drift. The sequence compresses time for storytelling.
- [FlightLog.py](FlightLog.py) generates one bilingual cue sheet for Unreal and ArkUI. Game movies use runtime captions. Standalone 3840 × 2160 screenings include letterboxing, captions and 17 chapter markers.
- [Music and sound production](../../Audio/README.md) covers the sample manifest, stem prints and in-game effects import.

### Rebuild

Use Blender 5.1, PowerShell 7, Python 3 with NumPy, Pillow, OpenCV, SciPy and PyAV, and FFmpeg with libass and AAC. Titles use Microsoft YaHei and Bahnschrift. Set PP_TYPEFACE for the instrument font. Allow at least 45 GB. The film uses ArkFlight, ArkGround, SiteSail and Vigil.topo under Content/Geometry.

Run the [shared commands](#commands) from unreal. The default encoder is NVENC. Add `-Software` for software encoding. Select shots with `-Shots 'nova,flash,failure'`. Use `-PrepareOnly` for instruments, captions and environment textures or `-PrintOnly` to assemble finished frames.

Each shot starts at frame 1 in `Negative/3840_60/<shot>`. Create PAUSE under 3840_60 to stop at a shot boundary. Remove it to resume. Existing numbered frames are retained. Use a fresh folder for changed scenes or sampling. Assembly checks JPEG dimensions and boundaries, adjacent duplicates, audio, timestamps and duration. The workspace holds the full and compact game movies. Standalone editions go to Deliverables. See the [UE guide](../../README.md) for installation.

The [0.0.5 archive](https://github.com/ZKD-YXQG/Past-Perihelion/tree/v0.0.5/unreal/Art/Prologue) used optical flow with 762 frames at 3840 × 1608 and 1,666 frames at 1280 × 536. Fast motion could show ghosting. Photograph, Review and Finish remain for older work. Use Equator for this cut.
