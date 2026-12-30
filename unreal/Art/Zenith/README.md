# 天穹摄影和机械母版 · Zenith camera and machinery masters

[简体中文](#简体中文) · [English](#english)

## 简体中文

**从这里开始看**　解压 0.1.2 船坞包，在 Blender 5.1.1 打开 `Zenith/Stages` 下的三个独立工程。按小键盘 0 看活动镜头。下表是每秒 60 帧的相机底片编号，首尾都计入。渲染余量和镜头之间的挪位没有剪入成片。查看精确出入点请用 `Splice.py`。保留母版，重做镜头时另存一份。

| 工程 | 帧号 | 画面和可调项目 |
| --- | --- | --- |
| IrisC.blend | 1–212 | 检修光圈、地球边缘、变焦与焊头。日景、夜景和云图随工程打包 |
| Departure.blend | 1–130 | 千斤顶的夹爪解锁，镜头沿喷管越过喷口边缘 |
| 同上 | 141–289 | 热试。调整背部的百叶开度和热指示 |
| 同上 | 301–499 | 拖船让开航线，摄影机从工位退至全景 |
| 同上 | 511–1050 | 六台主机依次预热并点火，喷流和调节片一起动作 |
| Holdover.blend | 1–243、261–445、461–718 | 舰钟守时、母线过载、触地后本地供电。与岩獾载荷共用 `Chronometry.py` 的几何设计 |

`Asteria-Assembly.blend` 保留原始建造和内部布局。`Meridian/Flotilla.blend` 是当前机械部件库，含 108 组组件，按集合展开。喷管的 16 片调节片、热百叶、角撑、液压筒和脚掌依靠各自轴心工作。实际行程、热响应和轮胎接地由虚幻代码计算，打开部件库时它们停在造型姿态。可在 Blender 修改或另存网格。重新运行设计脚本会从参数生成新件，不会读取手工雕改。

**整套过场**　片长 286 秒。影片中有 45 个镜头，28 处重叠转场。焊点、舱门、舰钟和方舱灯光分别用作光源、遮挡和构图对应物。少数切口保留直接剪辑。走廊和休眠区沿用连续机位。`Conform.py` 只在两侧过渡区混合相邻曝光。独立音轨、可选字幕和接管时刻维持在原时间轴上。每卷只含舰内环境、效果和语音，游戏在运行时混入可单独调节的音乐。独立连映文件已含配乐，勿把连映文件直接覆盖到游戏分卷。

**复现**　下方命令在完整源码的 `unreal` 根目录运行。`$source` 指向解压后的建模包，`$study` 指向保存上一版相机底片的本地目录。完整负片库体积很大，未随船坞包分发。包内三个新工程不依赖旧负片，可独立打开并重新出帧。完整游戏使用已装好的影片和材质，不需要 Blender。若只需运行游戏或替换单个镜头，保留已批准的分卷即可。

**检查**　`VerifyCamera.py` 读回每个摄影工程和打包图像。`TransferCheck.py` 在起降机库检查拖船、桁架和摄影机净空。`ZenithClearance.py` 和 `ZenithInterfaces.py` 在烘焙后的网格上抽样检查起落架关节与接口。`ZenithDockProof.inl` 按真实时间运行接管和着陆，读取脚掌的实际位姿，和八处地面标记比对。起降喷流检查还对两侧的支柱、套筒、活塞、连杆和脚掌进行 11,104 次姿态采样，以最外层喷流包络作为界限。几何检查覆盖设计工位和这段行程。

**大气和地形**　`Orbit.ush` 用视线与球壳的交点积分气柱，太阳方向决定高光和夜侧阴影。`Sky.ush` 和 `Strata.ush` 接续地表与临近空间，用分层密度和朝太阳的短采样估计云内散射。`Bank.ush` 在岸与海的阴影中复用同一风场。`Hydrograph.cpp` 从飞行和车轮使用的地形烘焙海图。重建时先生成密度图和海图，再导入天穹材质，最后导入岸海材质。旧海岸贴图和来源记录在 `Meridian/Samples`。天空和运动均在运行时计算。

**返航**　压缩航时会放大云层相对相机的位移。云的速度与天空代理球不同。穿云高度内，`FZenithExposure` 仅为当前游戏视口选择空间抗锯齿，越过云层后恢复原设置。`Journey::Track` 用连续的距离曲线算出经纬度、地速和航时倍率，起降两端以米定位。每个喷口的方向以本机坐标为准。升力舱磁场偏转负责减速，收折时摇臂将脚掌转到接近顺风的位置。

## English

**Start here**　Extract the 0.1.2 shipyard archive and open the three independent Blender 5.1.1 files under `Zenith/Stages`. Numpad 0 selects the active camera. All ranges below are inclusive at 60 fps. The final edit omits extra handles and camera resets. `Splice.py` contains exact cuts. Save edits to a separate scene.

| Scene | Frames | What to inspect |
| --- | --- | --- |
| IrisC.blend | 1–212 | Inspect the aperture, Earth’s sunlit limb, focus pull and approaching weld head. The day, night and cloud plates are packed |
| Departure.blend | 1–130 | The jack releases as the lens travels past the nozzle |
| Same | 141–289 | Dorsal shutter clearance and temperature response |
| Same | 301–499 | The tugs clear the frame as the lens leaves the work station |
| Same | 511–1050 | Six drives fire in sequence. The adjusting petals move with the exhaust |
| Holdover.blend | 1–243, 261–445, 461–718 | In-flight timekeeping, loss of mains, then local power after landing. Badger carries a version built from the same `Chronometry.py` |

`Asteria-Assembly.blend` retains the original assembly and internal arrangement. `Meridian/Flotilla.blend` is the current mechanical library with 108 separately addressable groups. Inspect individual pivots for the sixteen vanes on each drive, heat shutters, braces, cylinders and shoes. UE computes travel, cooling and wheel contact while the library rests in the modelling pose. You can edit or save mesh copies directly. Running a design script generates fresh parts from the parameters in code. Hand edits stay in the saved scene.

**The edit**　The film runs for 286 seconds with 45 shots and 28 overlapping transitions. Welds, shutters, the ship clock and compartment lighting motivate the changes in focus, light and occlusion. Some cuts are direct. The passage into the ward retains its continuous camera. `Conform.py` blends neighbouring exposures only inside the optical handles. The soundtrack, optional captions and handoffs share the original timeline. The playtest mixes the score separately, so each in-game file contains only room sound, effects and voice. The continuous screening copy already contains music. Keep it separate from the six game reels.

**Reproduction**　Run the commands below at `unreal` in the complete source snapshot. `$source` is the extracted kit. `$study` holds the earlier camera negatives. The full historic frame library is too large to ship here. Each of the three new masters can be opened and exposed independently. The game comes with rendered films and UE materials, so playing it requires no Blender installation. Keep copies of the approved reels if you are only replacing a shot.

**Checks**　`VerifyCamera.py` opens the camera files and checks their packed images. `TransferCheck.py` measures tug, lens and truss clearance. `ZenithClearance.py` and `ZenithInterfaces.py` sample the lift joints and interfaces in the exported triangles. `ZenithDockProof.inl` runs the refit and arrival in simulation time, comparing actual shoe transforms against the eight ground markings. The lift-jet test examines 11,104 positions across both legs and four support heights, including the linkage and the full deflected plume envelope. These geometric checks cover the surveyed positions and the recorded motion.

**Atmosphere and terrain**　`Orbit.ush` integrates the light path through the shell, with highlights and shadow oriented to the sun. `Sky.ush` and `Strata.ush` link local weather to orbital views using layered density and short sunward samples. `Bank.ush` shares this wind field with the shadows on land and sea. `Hydrograph.cpp` bakes charts from the aircraft and wheel contact terrain. Generate the density field and charts first. Import the Zenith materials and then the coast materials. The source maps and credits are in `Meridian/Samples`. Sky shading and moving parts run in real time.

**Returning to port**　Accelerated ship time exaggerates the cloud motion relative to the camera. The gas does not share the sky proxy’s velocity. In the cloud crossing, `FZenithExposure` selects a spatial resolve for the active game viewport alone. Other views retain their regular settings. `Journey::Track` computes range, ground speed and ship time from one continuous path, with both ends measured in metres. Each jet is mounted in local coordinates. The magnetic lips vector the lift jets for braking. Rocker linkages bring the stowed shoes close to the slipstream.

## 构建命令 / Build commands

```powershell
$blender='D:/Blender/blender.exe'
$source='D:/ZenithKit'
$study='D:/PrismNegatives'
$out='D:/NewTakes'
$ue='D:/Unreal/UE_5.8'
New-Item -ItemType Directory -Path $out
$opt=@('-b','--factory-startup','--disable-autoexec','--offline-mode')
$jobs=@(
    @('IrisC','all',28),
    @('Departure','1-130,141-289,301-499,511-1050',13),
    @('Holdover','1-243,261-445,461-718',17)
)
foreach($entry in $jobs){
    $key=$entry[0]
    $file="$source/Zenith/Stages/$key.blend"
    & $blender @opt $file --python-exit-code 17 -P Art/Zenith/VerifyCamera.py
    if($LASTEXITCODE){throw $key}
    & $blender @opt $file --python-exit-code 17 -P Art/Zenith/Expose.py -- "$out/Masters/$key" $entry[1] $entry[2] 100
    if($LASTEXITCODE){throw $key}
}
python Art/Zenith/Splice.py
python Art/Zenith/Conform.py $study "$out/Masters" "$out/Picture" --edge-sheet
python Art/Zenith/Conform.py $study "$out/Masters" "$out/Picture"
```

```powershell
# Full source, PowerShell 7, VS 2022, UE 5.8, NumPy and SciPy
python Art/Zenith/Aerosol.py
& ./Art/Zenith/Plot.ps1
$env:PP_SEED_ZENITH='1'
$env:PP_ONLY_SHADER='1'
foreach($file in 'Art/Zenith/Import.py','Art/Meridian/Materials.py'){
    $tool=(Resolve-Path $file).Path
    & "$ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/PastPerihelion.uproject" -RiftAuthor -run=pythonscript "-script=$tool" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -NullRHI
    if($LASTEXITCODE){throw $tool}
}
Remove-Item Env:/PP_SEED_ZENITH,Env:/PP_ONLY_SHADER
```

在负片根目录中，`Frames/1920_60` 存放逐帧素材，`Work/Picture` 存放其余无字中间片。成片制作需要 Python、NumPy、PyAV、OpenCV 和带 libx264 的 FFmpeg。`Expose.py` 的输出目录为独立工作区，发现曝光设置改变时会要求更换目录。停在帧边界时，移除自己创建的 `PAUSE` 文件后可按相同参数续跑。片源许可和改编记录见 `NOTICE.txt`。工程模型与动画为本项目原创，保留每项外部贴图对应的许可和署名。

The negative directory holds frame sequences in `Frames/1920_60` and other unlettered intermediates in `Work/Picture`. Conforming uses Python, NumPy, PyAV, OpenCV and FFmpeg with libx264. `Expose.py` expects a dedicated output folder and refuses changes to exposure settings there. To resume a paused render, remove the `PAUSE` marker you created and rerun the same job. The camera designs and animation are original to this project. Retain map licences and attribution from `NOTICE.txt`.
