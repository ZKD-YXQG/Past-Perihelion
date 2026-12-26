# 棱镜 · Prism    /    0.0.7

[游戏美术 / Game art](../Prism/README.md) · [镜头表 / Edit](PrismReel.py) · [音轨 / Audio](../../Audio/README.md) · [素材 / Credits](../../ART.md)

| 主控分析轨迹 / Tracking | 门体断联 / Link loss |
| --- | --- |
| ![球形主控在整理撞击轨迹。The primary AI sorts incoming trajectories.](../../../docs/prism/Watch.jpg) | ![辐射前沿到达后导航门断开。Navigation disconnects as the front arrives.](../../../docs/prism/Surge.jpg) |

**3 分 47 秒 / 3 min 47 s · 23 镜 / shots · 13,620 帧 / frames · 60 fps**

| 卷 / Reel | 秒 / s | 镜头 / Shots | 交还玩家的操作 / Handoff |
| --- | ---: | --- | --- |
| Yard | 21 | **foundry**, **join**, **post** | 检查系统，试航 / Check systems and pilot the ship |
| Berth | 47 | **burn**, crossing, vault, **stasis** | 确认着陆区，交班 / Pick a site and enter standby |
| Approach | 60 | limb, wake, **shield**, **interrupt**, **sentience** | 接管护盾 / Assign the deflectors |
| Front | 26 | nova, flash, failure, **disconnect** | 最后一次点火 / Last burn |
| Strike | 22 | **graze**, **corehit** | 接通触地唤醒，关机 / Arm the ground-contact circuit and shut down |
| Land | 51 | **coast**, **bowshock**, **strikeice**, hush, pulse | 自检和复苏 / Diagnose the ship and revive a crew member |

| 休眠舱 / Stasis | 重启驾驶舱 / Back online |
| --- | --- |
| ![同一排休眠舱的近景。A closer look at the same cradles.](../../../docs/prism/Berth.jpg) | ![主控投射器。The bridge projector.](../../../docs/prism/Console.jpg) |
| **推进核心 / Drive breach** | **再入 / Entry** |
| ![推进舱破裂。A section of armour breaks open.](../../../docs/prism/Breach.jpg) | ![紧贴舰艏的辉光。The shock ahead of the bow.](../../../docs/prism/Shock.jpg) |

### 影片与交互

加粗为本版本制作的 13 镜，共 131 秒。余下 96 秒沿用《赤道航线》的十段无字幕原片。3840 × 1608 主版和 1920 × 804 高清版都按每秒 60 个独立渲染时刻制作，全程不插帧。放映版有六章和两条可选字幕。游戏按卷播放并绘制字幕，文字模式使用相同的 40 条记录，保留所有交接。

- **00:16 与 01:45**　[同一座舰桥](ColdBoot.py)上，首次通电从诊断开始。值守期间第二次冲击触发缓存恢复，第五次冲击后[主控光场](Kernel.py)重建。虚幻里的模型由同一几何生成器导出。[独立 Blender 工程](../Prism/Primary.blend)可以调整投射器、数据弧和机芯。
- **00:41 与 00:59**　远景与特写共用 [07 层舱体](Vault.py)。[最后一班船员](LastWatch.py)进入 065、069 和 073 号舱。舱号和胸前的职员编号是两套编号。
- **02:40 至 02:56**　[惯性轨迹](Inertia.py)在接触前保持匀速。[装甲破裂](Breakup.py)根据舰体网格确定七次擦碰位置。随后，推进核心的盖板、导流片、线圈和散热器依次解体，气体从破口喷出。设计参考 [ESA 高速撞击实验](https://www.esa.int/ESA_Multimedia/Videos/2018/02/Hypervelocity_impact_testing/%28lang%29)和[碎片云研究](https://conference.sdo.esoc.esa.int/proceedings/sdc9/paper/142/SDC9-paper142.pdf)。
- **03:06 至 03:28**　[迎风层、表面流与尾迹](Thermosphere.py)分开控制，亮边从舰艏外侧开始。视觉参考 [NASA 猎户座再入影像说明](https://www.nasa.gov/news-release/video-gives-astronauts-eye-view-inside-nasas-orion-spacecraft/)及[弓形激波研究](https://ntrs.nasa.gov/citations/20100002810)。[冰架](ShelfStrike.py)按接触线抛起冰块与雪尘。所有画面为项目制作。使用了艺术化的时间和尺度，没有挪用视频或求解真实飞行器的流体和破坏载荷。

### Film and playback

The thirteen shots in bold contribute 131 seconds. The other 96 seconds come from ten clean Equator camera reels. Both the 3840 × 1608 master and the 1920 × 804 version use 60 individual exposures per second without frame interpolation. The presentation contains six chapters and two selectable subtitle tracks. The game renders its own subtitles. Text mode preserves all 40 entries and every handoff.

- **00:16 and 01:45**　The same [bridge](ColdBoot.py) shows the startup diagnostics and the later wake. The second structural shock starts the cache restore. The [primary field](Kernel.py) finishes assembling after the fifth. Unreal uses an export of the same geometry. The [standalone Blender project](../Prism/Primary.blend) exposes the projector, data arcs and core.
- **00:41 and 00:59**　The wide and close views share the [Deck 07 berths](Vault.py). The [final watch](LastWatch.py) sleeps in 065, 069 and 073. Crew badge numbers are separate from berth numbers.
- **02:40 to 02:56**　[Incoming objects](Inertia.py) follow constant velocities until a contact or deflection. [Breakup](Breakup.py) locates seven glances on the hull geometry. The drive breach releases individual cover fragments, vanes, coils, radiators and gas. Visual references include [ESA impact testing](https://www.esa.int/ESA_Multimedia/Videos/2018/02/Hypervelocity_impact_testing/%28lang%29) and [debris cloud research](https://conference.sdo.esoc.esa.int/proceedings/sdc9/paper/142/SDC9-paper142.pdf).
- **03:06 to 03:28**　[Three flow regions](Thermosphere.py) separate the leading shock, the surface flow and the wake. The bright rim stands ahead of the bow. The visual treatment draws on [NASA’s account of Orion re-entry](https://www.nasa.gov/news-release/video-gives-astronauts-eye-view-inside-nasas-orion-spacecraft/) and [bow shock research](https://ntrs.nasa.gov/citations/20100002810). [Ice ejecta](ShelfStrike.py) follow the ground contact line. All shots are original. Time and scale were compressed for the film. No video was copied and the effects are artistic approximations of the flow and damage.

### 重建 / Rebuild

按[前版流程](#简体中文)备齐缓存与无字幕原片。将[四份输入](../Prism/Plates.json)放到制作目录的 `External`，运行[音频剪辑](../../Audio/README.md)。在 `unreal` 中执行下列命令。`-Quality 0` 使用各镜头的采样设定。`join` 直接取 `weld` 的第 181 至 420 帧。每批渲染后检查文件，重新运行时跳过完整帧。修改镜头后请先换一个输出目录。`--deploy` 替换项目内六段高清影片，主版留在 `Saved/PrismReels`。有修改请先备份。没有 NVENC 可加 `--software`。

Prepare the [earlier caches and clean reels](#english), the [four plates](../Prism/Plates.json) in `External` and the [audio edit](../../Audio/README.md). Run from `unreal`. `-Quality 0` selects the per-shot sampling settings. `join` takes frames 181 to 420 from `weld`. Each block is checked and the renderer skips complete frames on resumption. Use a fresh output directory for revised shots. `--deploy` replaces the six HD clips. The masters stay in `Saved/PrismReels`. Back up custom clips first. Use `--software` without NVENC.

```powershell
$b = 'D:/Blender/blender.exe'
$work = 'D:/Prism'
$old = 'D:/Equator/Reels'
python Art/Prologue/Bootstrap.py
python Art/Prologue/PrismReel.py
./Art/Prologue/PrismNegative.ps1 -Root $work -Blender $b -Quality 0 -Block 150
python Art/Prologue/PrismPrint.py $work --archive $old --screening --deploy
python Art/Prologue/PrismPrint.py $work --archive $old --screening --check
python Tests/PrismPresentation.py "$work/Deliverables"
python Tests/PrismSound.py "$work/SoundDesk/Mix" --installed
```

---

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
