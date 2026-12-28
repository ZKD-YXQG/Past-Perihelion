# 开普勒船坞 · 0.0.8 / Kepler Yard workshop

[简体中文](#简体中文) · [English](#english) · [Commands](#commands)

## 简体中文

本目录是星舰内部、检修机与冰原工地的建模源。游戏直接读取 `Content/Geometry` 里的网格。修改前另存美术工作文件，重建会覆盖同名文件。

| 可编辑文件 | 建模脚本 | 用途 |
| --- | --- | --- |
| [Asteria](../Asteria.blend) | [Ark](../Ark.py)、[KeplerHull](../KeplerHull.py) 和 [Fairwater](../Fairwater.py) | 承力骨架、水舱、居住段、动力舱与坠毁形态 |
| [Stillwater](Stillwater.blend) | [StillwaterStudio](StillwaterStudio.py) | K-04、两侧门锁、44 个舱位与 1,620 帧连续机位 |
| [Infirmary](../Infirmary.blend) | [Infirmary](../Infirmary.py) | 从 Stillwater 的两个集合烘焙实机休眠舱和清洁车 |
| [Aftercare](Aftercare.blend) | [Aftercare](Aftercare.py) | 隔离舱、设备柜、地质样本和无人机控制器。默认查看 065 号舱 |
| [ReturnPad](ReturnPad.blend) | [ReturnPad](ReturnPad.py) | 离舱后的颈托、衬垫、束带和维护接口。电致变色舱罩转为透明 |
| [Primary](Primary.blend) | [KernelStudio](KernelStudio.py) · [Kernel](../Prologue/Kernel.py) | 舰桥投射器、球形主控与六组数据弧。300 帧、60 fps 的独立动画，可直接打开 |
| [Eos](Eos.blend) | [Districts.py](Districts.py)、[Aprons.py](Aprons.py)、[Coupler.py](Coupler.py) | 16 个工地、扩建件、风机转子、三种工具头、对接架和锁环 |
| [Surveyor](Surveyor.blend) | [Surveyor.py](Surveyor.py) | 从机库原型分出的飞行版，含测距窗、天线、涵道定子与四套反向旋翼。打开工程可播放 240 帧循环 |
| [PressureRoom](PressureRoom.blend) | [PressureRoom.py](PressureRoom.py) | 四只独立拨杆、汇流排、应急回路和滑动接触器 |
| [Traverse](Traverse.blend) | [Traverse.py](Traverse.py) | 南迁雪橇、保温机架、天线和雪板 |
| [ExpeditionKits](../ExpeditionKits.blend) | [WatchSuit.py](../WatchSuit.py)、[Expedition.py](Expedition.py) | 同一套 15 关节航天服的三种装备。默认显示机械师，在大纲中切换采样匣或折叠无人机 |
| [WatchSuit](../WatchSuit.blend) | [ExportWatch.py](../ExportWatch.py) | 基础压力服和参考步态。上级目录的 `Expedition.blend` 是旧版关卡道具，和新装备文件不同 |

[光照计算](OpticalFeed.cpp)读取两间舱室的三角网格，用半球采样和两块面光源烘焙遮挡、冷光和暖光。[重建脚本](Light.ps1)写入十份带网格签名的 `Light.topo` 文件。每次调整舱室几何后都要重算。三组私人物品分开计算，拨杆、指针和滑动触点留给实时光照。游戏在读取时校验网格和光照是否配套。实机通过[船体装配](../../Source/PastPerihelion/PPWreck.cpp)校正左右舷铭牌在虚幻坐标下的阅读方向。[几何核对](../../Tests/KeplerStencil.py)检查两侧铭牌和法线。

[落地导出](Salvage.py)保留 398 块实物，另存 165 段裂纹。[裂隙投影](Fracture.py)把 1,049 个横断面换算为地表材质的裂口、霜边和贴地阴影。贴图覆盖 352 × 176 米。低机位靠近后，脚下只有一层实际雪面。近景地形在便携设备上分成 64 块，区块边缘从同一组网格采样。每块为 51 × 51 格，共 52 × 52 个顶点。远景从完整的 408 × 408 格上隔点采样。[远景工具](Horizon.cpp)从 522 个方向核对坠毁船体，按模型边界生成高空可见面表。远景保留 240,097 个三角面，近景为 360,250 个。贴近地面时恢复全部细节，碰撞始终使用同一组面。更改船体或工地后执行 [Horizon.ps1](Horizon.ps1)。

16 处工地各从 174 个方向采样，包含 29 个不同角度和像素间距的复核视角。拉远时可见面为 115,157，近景恢复到 173,704。灯、积雪和可动部件始终保留，外壳沿用[原有涂层](../HullCoat.ush)。每处工地单独校验源网格，改过但尚未重新生成的工地自动回退到完整版本。只改工地可用 `./Art/Prism/Horizon.ps1 -DistrictsOnly`。移动端高空岩石共用顶点，原有石块的轮廓、雪盖以及碰撞面保持不变。热管、支座和顶灯按线路合并，16 条管线仍可单独开关。

[Workshop.py](Workshop.py) 将设备输出为厘米制三角形，层号对应 [PPWreck.cpp](../../Source/PastPerihelion/PPWreck.cpp) 的材质表。装备仅追加关节空间三角形。引擎先核对绑定骨架，再装配各自的设备。棱镜空间和星舰细节分别由 `sentience` 与 `burn` 的 `manifest` 模式导出。带姿态与光线的影片使用[开场制作流程](../Prologue/README.md)。

三套宇航服共用 15 个关节。把涂装、织物和镜面参数写入附加纹理坐标，三人同框时从 328 个关节与材质组合合为 45 个绘制分区。保留全部 454,998 个三角形和所有法线接缝。两种外观分别见[织物](Weave.ush)与[面罩](Helmet.ush)，[装配代码](../../Source/PastPerihelion/VigilCrew.cpp)保留头盔记录使用的旧材质。

[移动端雪地材质](MobileSurface.py)采用[近景](SurveyIce.ush)和[高空](SurveyFar.ush)两种着色器。[风蚀纹理](SurveyWind.ush)附着在地形表面，检修机和船员脚下有随位置变化的接触阴影。它保留同一份地形、裂缝与覆雪分布，按实际太阳方向、时刻与风暴强度计算直射和环境光。高空调度保留贴地风带和残骸烟柱。拉近到人或检修机时再显示细雪。桌面端的[积雪材质](LandingIce.ush)保留受光、法线和粗糙度，加入相同的脚下接触阴影。越接近南缘，网格纵向间距越大，光照采样会相应放宽。裂口轮廓独立保存在[四条主裂缝的纹理](Fracture.py)中。可用 [PrismPlay.ps1](../../Tests/PrismPlay.ps1) 的 `-Mode PrismPhoto -MobilePreview` 检查触控提示与材质，帧率以目标设备实测为准。

重建宣传图和角色卡需先备妥[署名清单](../../ART.md)中的地球贴图和 Blender 头部基模，以及旧版 `Saved/Reel` 的星空、材质与仪表缓存。先编译编辑器模块，再用 [Import.ps1](Import.ps1) 导入。图像和声音的编辑器来源均以工程相对路径保存，重新导入时运行对应脚本。字体脚本从已安装的 Noto Sans SC 和 Noto Serif SC 可变字体取字，修改游戏文本后重跑。英文所有格的弯撇号保留原轮廓，按拉丁字距排版。检查命令同时校验字形覆盖和该字符的宽度。随包附带 [OFL](../../Content/Typography/OFL.txt)。

## English

The game reads the meshes in `Content/Geometry`. Back up edited art before rebuilding. The scripts replace files with the same names.

| Editable file | Generator | Contents |
| --- | --- | --- |
| [Asteria](../Asteria.blend) | [Ark](../Ark.py), [KeplerHull](../KeplerHull.py) and [Fairwater](../Fairwater.py) | Structural spine, water banks, habitat, engine bed and buried version |
| [Stillwater](Stillwater.blend) | [StillwaterStudio](StillwaterStudio.py) | K-04, door bolts, 44 berths and one continuous 1,620-frame camera track |
| [Infirmary](../Infirmary.blend) | [Infirmary](../Infirmary.py) | Real-time berth and cleaner baked from the two named Stillwater collections |
| [Aftercare](Aftercare.blend) | [Aftercare](Aftercare.py) | Sealed room, equipment lockers, geological samples and drone controls. Bay 065 is visible by default |
| [ReturnPad](ReturnPad.blend) | [ReturnPad](ReturnPad.py) | Empty-berth support, padding, release straps and service plugs behind clear electrochromic glass |
| [Primary](Primary.blend) | [KernelStudio](KernelStudio.py) · [Kernel](../Prologue/Kernel.py) | Self-contained, editable projection, primary sphere and six data banks. 300 frames at 60 fps |
| [Eos](Eos.blend) | [Districts](Districts.py), [Aprons](Aprons.py), [Coupler](Coupler.py) | 16 districts, extensions, a wind rotor, three tool heads, a docking stand and a locking collar |
| [Surveyor](Surveyor.blend) | [Surveyor.py](Surveyor.py) | Flying variant of the hangar skiff with rangefinder, antennae, duct stators and four counter-rotating impellers. Play the 240-frame loop in Blender |
| [PressureRoom](PressureRoom.blend) | [PressureRoom.py](PressureRoom.py) | Four independent switches, busbars, reserve circuit and sliding contactor |
| [Traverse](Traverse.blend) | [Traverse.py](Traverse.py) | Evacuation sledge, insulated racks, aerial and runners |
| [ExpeditionKits](../ExpeditionKits.blend) | [WatchSuit](../WatchSuit.py), [Expedition](Expedition.py) | Three equipment sets for a 15-joint suit. The mechanic is visible by default. Toggle the sampling kit and folded drone in the Outliner |
| [WatchSuit](../WatchSuit.blend) | [ExportWatch.py](../ExportWatch.py) | Pressure garment and reference gait. The older `Expedition.blend` one directory up contains props for the crew campaign |

The [light baker](OpticalFeed.cpp) samples each indoor mesh against a cosine hemisphere and two area lights. The [build script](Light.ps1) writes ten `Light.topo` companions with the source mesh fingerprints. Rerun it after changing room geometry. Each survivor’s equipment is baked separately. Moving dials, switches and contactors use runtime lighting. [Hull assembly](../../Source/PastPerihelion/PPWreck.cpp) also accounts for handedness on the two raised registry plates. The [geometry check](../../Tests/KeplerStencil.py) verifies both markings, poses and face winding.

[Salvage](Salvage.py) keeps 398 solid fragments and records 165 shear segments separately. [Fracture](Fracture.py) maps 1,049 cross sections to fissure depth, rime and contact shadow channels on a 352 × 176 m footprint. Boots and wheels see a single ground surface at close range. Handhelds divide the near surface into 64 tiles with common edge samples. Each tile has 51 × 51 cells and 52 × 52 vertices. The aerial mesh samples every other point of the entire 408 × 408 grid. [Horizon](Horizon.cpp) checks the wreck from 522 directions and fits an aerial visibility list to the actual envelope. This selects 240,097 triangles from a total of 360,250. Near views restore all detail. Collision faces never change. Run [Horizon.ps1](Horizon.ps1) again after changing the hull or worksites.

Each of the 16 worksites is checked from 174 directions, including 29 additional angles with different pixel spacing. The wide set draws 115,157 faces and the near set uses all 173,704. Lights, snow and moving parts remain visible at both ranges. Panels share the [original hull coating](../HullCoat.ush). Each worksite checks its own source mesh and falls back to full detail if the table is stale. Run `./Art/Prism/Horizon.ps1 -DistrictsOnly` after editing worksites alone. The high view reuses boulder vertices without moving any outline, cap or collision triangle. Bundling pipes, supports and lamps by route keeps all 16 links independently switchable.

[Workshop.py](Workshop.py) exports triangles in centimetres. Material slots map to [PPWreck.cpp](../../Source/PastPerihelion/PPWreck.cpp). Tool kits append only joint-local triangles after the game checks their skeleton. Run `sentience` and `burn` with `manifest` to export prism space and the ship detail passes. See the [opening pipeline](../Prologue/README.md) for the animated shots.

All three suits share a 15-joint rig. Packing the paint, cloth and visor parameters into spare UV channels turns 328 joint and material groups into 45 sections when all three crew meet. This retains all 454,998 triangles and normal seams. See the [weave](Weave.ush), [visor](Helmet.ush) and [joint assembly](../../Source/PastPerihelion/VigilCrew.cpp). The helmet archive keeps its original materials.

[MobileSurface.py](MobileSurface.py) builds separate [close](SurveyIce.ush) and [aerial](SurveyFar.ush) snow shaders for handhelds. [Wind patterns](SurveyWind.ush) stay anchored to the ground and local shadows follow the nearest crew and rigs. The terrain, crevasse mask and snow distribution stay the same. Light follows the sun, simulation time and storm strength. Aerial views keep drifting snow banks and smoke over the wreck. Fine flakes return on close approaches. The [desktop snow](LandingIce.ush) retains lit normals and roughness and adds contact shadows at the same points. The lighting footprint grows with local cell spacing towards the southern fault. [Four fault traces](Fracture.py) retain detail independent of the grid. Use [PrismPlay.ps1](../../Tests/PrismPlay.ps1) with `-Mode PrismPhoto -MobilePreview` to preview touch hints and materials. Measure frame times on the target hardware.

Rebuilding portraits and title art requires the Earth maps and head mesh in the [credits](../../ART.md) and the existing `Saved/Reel` star, surface and panel caches. Compile the editor module before running [Import.ps1](Import.ps1). Image and sound source references are project-relative. Reimport using the scripts. The type tool subsets installed Noto Sans SC and Noto Serif SC variable fonts. Rerun it after changing UI text. The curved apostrophe in English possessives keeps its original outline with Latin spacing. The check verifies both character coverage and that advance width. The [OFL](../../Content/Typography/OFL.txt) travels with the fonts.

### 在 Blender 里检查飞行姿态 / Flight inspection

[环绕摄影机](OrbitalStudio.py)用 15 秒转完一圈。工程保留 59 组舰体部件和两张内嵌表面贴图。舰体右侧和左侧各有三排散热翼，共 48 片。动画中脱落的 18 片和保留的 30 片都来自[同一片桁架](../HeatExchange.py)。[装配检查](../../Tests/KeplerSlipway.py)验证实际顶点、对接筒位置、发动机净空和三段合拢的过程。[翼根检查](../../Tests/KeplerCouplings.py)逐一核对六处安装座与 42 道节间接缝。修改后请用新文件名另存，防止覆盖已有的手工调整。

The [orbit camera](OrbitalStudio.py) makes one revolution in 15 seconds. The study keeps 59 editable hull groups and two packed finish maps. Each side has three radiator banks. All 18 breakaway leaves and the other 30 leaves use [one reference part](../HeatExchange.py). The [fit test](../../Tests/KeplerSlipway.py) checks exported vertices, lock location, engine clearance and the entire mating motion. The [coupling test](../../Tests/KeplerCouplings.py) covers all six seats and 42 joints between leaves. Use a new output name to preserve manual edits.

### 可编辑镜头 / Editable shots

[镜头导出](KeplerStudies.py)调用影片的建模和运镜脚本，保留摄影机、灯光、材质和动作。仅导出时需要原始输入与纹理缓存。两个工程都能独立打开，不会在加载时运行脚本。工程为无声的 60 fps 画面，修改后请另存。影片仍由源脚本渲染，独立工程的修改不会自动合入游戏。

The [shot exporter](KeplerStudies.py) calls the film's scene and camera scripts. It keeps lights, shaders and keyframes. Only the export needs the original input files and texture cache. Each standalone Blender file opens with script execution disabled. The 60 fps studies are silent. Save edits to a new file. Production uses the scripts, so editing a study leaves the game unchanged.

| 工程 / Project | 检查机位 / Inspection cameras | 关键帧 / Markers |
| --- | --- | --- |
| KeplerYard.blend | CAM_02_Profile 侧视，CAM_03_Plan 俯视 / Side and top views | 535 推进段到位，619 舰艏到位，649 锁紧 / Aft stop, bow stop, locks |
| FirstLight.blend | CAM_02_Ports 俯视六道门，CAM_03_Core 查看球心 / Ports and nucleus | 64、104、147、192、238、282 六路抵达，331 同步 / Six returns, then lock |

在大纲里选中机位，移到 3D 视图按 Ctrl + 小键盘 0。原镜头是 CAM_01_Film。下面的命令只用运行一次。先准备[影片贴图](../Prologue/README.md)，指向空输出目录。船坞工程内嵌 [Solar System Scope 的三张地球贴图](../../ART.md)。[重开检查](../../Tests/KeplerStudy.py)逐帧检查滑车和主控光带。

Select a camera in the Outliner, put the pointer in the 3D Viewport and press Ctrl + Numpad 0. CAM_01_Film restores the production framing. Prepare the [film textures](../Prologue/README.md) first, then point the following commands at an unused directory. KeplerYard embeds [three Earth maps by Solar System Scope](../../ART.md). The [reopen test](../../Tests/KeplerStudy.py) checks carriage travel and data banks throughout both timelines.

```powershell
$b = 'D:/Blender/blender.exe'
$work = 'D:/Kepler008'
$env:PP_PLATES = "$work/External"
foreach ($project in 'foundry','genesis') {
  $name = if ($project -eq 'foundry') { 'KeplerYard' } else { 'FirstLight' }
  $file = "$work/Studies/$name.blend"
  & $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/KeplerStudies.py -- $project $file
  if ($LASTEXITCODE) { throw "Export failed for $name" }
  & $b -b --factory-startup --disable-autoexec $file --python-exit-code 1 -P Tests/KeplerStudy.py
  if ($LASTEXITCODE) { throw "Reopen failed for $name" }
}
```

## Commands

Run from `unreal` in PowerShell 7 with Blender 5.1. The last four film commands assume the inputs in the [production notes](../Prologue/README.md) are ready.

```powershell
$work = 'D:/Kepler008'
$b = 'D:/Blender/blender.exe'
$ue = 'D:/Unreal/UE_5.8'
$env:PP_PLATES = "$work/External"
$env:PP_PREVIEW_ROOT = "$work/Proof"
$env:PP_RATE = '60'
if (!(Test-Path Saved/Reel/Seam.png)) { python Art/Prologue/Fabricate.py }
python Art/Prologue/MillFinish.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Ark.py
python Art/Prologue/ContactTrace.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Salvage.py
python Art/Prism/Fracture.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/StillwaterStudio.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Infirmary.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Aftercare.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Districts.py
./Art/Prism/Horizon.ps1
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/PressureRoom.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/ReturnPad.py
./Art/Prism/Light.ps1
python Tests/KeplerStencil.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Surveyor.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Traverse.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/WatchSuit.py -- --expedition
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- burn 812 3 manifest
python Tests/KeplerSlipway.py
python Tests/KeplerCouplings.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/OrbitalStudio.py -- "$work/Asteria-Flight.blend"
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/KernelStudio.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- sentience 812 3 manifest
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- officers 1024 24 '1,61,121'
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- marquee 3840 32 54
./Compile.ps1 -Engine $ue
./Art/Prism/Import.ps1 -Root $work -Engine $ue -FFmpeg ffmpeg
./Art/Prism/MobileSurface.ps1 -Engine $ue
python Art/Prism/TypeCase.py
python Art/Prism/TypeCase.py --check
```
