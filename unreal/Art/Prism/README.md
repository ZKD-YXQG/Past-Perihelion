# 棱镜 · 0.0.7 / Art workshop

[简体中文](#简体中文) · [English](#english) · [Commands](#commands)

## 简体中文

本目录是星舰内部、检修机与冰原工地的建模源。游戏直接读取 `Content/Geometry` 里的网格。修改前另存美术工作文件，重建会覆盖同名文件。

| 可编辑文件 | 建模脚本 | 用途 |
| --- | --- | --- |
| [Primary](Primary.blend) | [KernelStudio](KernelStudio.py) · [Kernel](../Prologue/Kernel.py) | 舰桥投射器、球形主控与六组数据弧。300 帧、60 fps 的独立动画，可直接打开 |
| [Eos](Eos.blend) | [Districts.py](Districts.py)、[Aprons.py](Aprons.py)、[Coupler.py](Coupler.py) | 16 个工地、扩建件、风机转子、三种工具头、对接架和锁环 |
| [Surveyor](Surveyor.blend) | [Surveyor.py](Surveyor.py) | 从机库原型分出的飞行版，含测距窗、天线、涵道定子与四套反向旋翼。打开工程可播放 240 帧循环 |
| [PressureRoom](PressureRoom.blend) | [PressureRoom.py](PressureRoom.py) | 四只独立拨杆、汇流排、应急回路和滑动接触器 |
| [Traverse](Traverse.blend) | [Traverse.py](Traverse.py) | 南迁雪橇、保温机架、天线和雪板 |
| [ExpeditionKits](../ExpeditionKits.blend) | [WatchSuit.py](../WatchSuit.py)、[Expedition.py](Expedition.py) | 同一套 15 关节航天服的三种装备。默认显示机械师，在大纲中切换采样匣或折叠无人机 |
| [WatchSuit](../WatchSuit.blend) | [ExportWatch.py](../ExportWatch.py) | 基础压力服和参考步态。上级目录的 `Expedition.blend` 是旧版关卡道具，和新装备文件不同 |

[Workshop.py](Workshop.py) 将设备输出为厘米制三角形，层号对应 [PPWreck.cpp](../../Source/PastPerihelion/PPWreck.cpp) 的材质表。装备仅追加关节空间三角形。引擎先核对绑定骨架，再装配各自的设备。棱镜空间和星舰细节分别由 `sentience` 与 `burn` 的 `manifest` 模式导出。带姿态与光线的影片使用[开场制作流程](../Prologue/README.md)。

[移动端雪地材质](MobileSurface.py)采用[近景](SurveyIce.ush)和[高空](SurveyFar.ush)两种着色器。[风蚀纹理](SurveyWind.ush)附着在地形表面，检修机和船员脚下有随位置变化的接触阴影。它保留同一份地形、裂缝与覆雪分布，按实际太阳方向、时刻与风暴强度计算直射和环境光。高空调度保留贴地风带和残骸烟柱。拉近到人或检修机时再显示细雪。桌面正式版保留原来的雪地材质。可用 [PrismPlay.ps1](../../Tests/PrismPlay.ps1) 的 `-Mode PrismPhoto -MobilePreview` 检查触控提示与材质，帧率以目标设备实测为准。

重建宣传图和角色卡需先备妥[署名清单](../../ART.md)中的地球贴图和 Blender 头部基模，以及旧版 `Saved/Reel` 的星空、材质与仪表缓存。先编译编辑器模块，再用 [Import.ps1](Import.ps1) 导入。图像和声音的编辑器来源均以工程相对路径保存，重新导入时运行对应脚本。字体脚本从已安装的 Noto Sans SC 和 Noto Serif SC 可变字体取字，修改游戏文本后重跑。随包附带 [OFL](../../Content/Typography/OFL.txt)。

## English

The game reads the meshes in `Content/Geometry`. Back up edited art before rebuilding. The scripts replace files with the same names.

| Editable file | Generator | Contents |
| --- | --- | --- |
| [Primary](Primary.blend) | [KernelStudio](KernelStudio.py) · [Kernel](../Prologue/Kernel.py) | Self-contained, editable projection, primary sphere and six data banks. 300 frames at 60 fps |
| [Eos](Eos.blend) | [Districts](Districts.py), [Aprons](Aprons.py), [Coupler](Coupler.py) | 16 districts, extensions, a wind rotor, three tool heads, a docking stand and a locking collar |
| [Surveyor](Surveyor.blend) | [Surveyor.py](Surveyor.py) | Flying variant of the hangar skiff with rangefinder, antennae, duct stators and four counter-rotating impellers. Play the 240-frame loop in Blender |
| [PressureRoom](PressureRoom.blend) | [PressureRoom.py](PressureRoom.py) | Four independent switches, busbars, reserve circuit and sliding contactor |
| [Traverse](Traverse.blend) | [Traverse.py](Traverse.py) | Evacuation sledge, insulated racks, aerial and runners |
| [ExpeditionKits](../ExpeditionKits.blend) | [WatchSuit](../WatchSuit.py), [Expedition](Expedition.py) | Three equipment sets for a 15-joint suit. The mechanic is visible by default. Toggle the sampling kit and folded drone in the Outliner |
| [WatchSuit](../WatchSuit.blend) | [ExportWatch.py](../ExportWatch.py) | Pressure garment and reference gait. The older `Expedition.blend` one directory up contains props for the crew campaign |

[Workshop.py](Workshop.py) exports triangles in centimetres. Material slots map to [PPWreck.cpp](../../Source/PastPerihelion/PPWreck.cpp). Tool kits append only joint-local triangles after the game checks their skeleton. Run `sentience` and `burn` with `manifest` to export prism space and the ship detail passes. See the [opening pipeline](../Prologue/README.md) for the animated shots.

[MobileSurface.py](MobileSurface.py) builds separate [close](SurveyIce.ush) and [aerial](SurveyFar.ush) snow shaders for handhelds. [Wind patterns](SurveyWind.ush) stay anchored to the ground and local shadows follow the nearest crew and rigs. The terrain, crevasse mask and snow distribution stay the same. Light follows the sun, simulation time and storm strength. Aerial views keep drifting snow banks and smoke over the wreck. Fine flakes return on close approaches. Desktop builds retain the original snow material. Use [PrismPlay.ps1](../../Tests/PrismPlay.ps1) with `-Mode PrismPhoto -MobilePreview` to preview touch hints and materials. Measure frame times on the target hardware.

Rebuilding portraits and title art requires the Earth maps and head mesh in the [credits](../../ART.md) and the existing `Saved/Reel` star, surface and panel caches. Compile the editor module before running [Import.ps1](Import.ps1). Image and sound source references are project-relative. Reimport using the scripts. The type tool subsets installed Noto Sans SC and Noto Serif SC variable fonts. Rerun it after changing UI text. The [OFL](../../Content/Typography/OFL.txt) travels with the fonts.

## Commands

Run from `unreal` in PowerShell 7 with Blender 5.1. The last four film commands assume the inputs in the [production notes](../Prologue/README.md) are ready.

```powershell
$work = 'D:/Prism'
$b = 'D:/Blender/blender.exe'
$ue = 'D:/Unreal/UE_5.8'
$env:PP_PLATES = "$work/External"
$env:PP_PREVIEW_ROOT = "$work/Proof"
$env:PP_RATE = '60'
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Districts.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/PressureRoom.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Surveyor.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/Traverse.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/WatchSuit.py -- --expedition
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- burn 812 3 manifest
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prism/KernelStudio.py
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- sentience 812 3 manifest
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- officers 1024 24 1,61,121
& $b -b --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Prologue/Camera.py -- marquee 3840 32 54
./Compile.ps1 -Engine $ue
./Art/Prism/Import.ps1 -Root $work -Engine $ue -FFmpeg ffmpeg
./Art/Prism/MobileSurface.ps1 -Engine $ue
python Art/Prism/TypeCase.py
python Art/Prism/TypeCase.py --check
```
