# 从 UE 5.8 到鸿蒙 ARM64

《近日点之后》0.0.8 的移植笔记和构建步骤。游戏仍使用 Unreal 的 C++ 关卡、碰撞、角色和存档。ArkTS 负责窗口、生命周期以及片头播放。

## 上游项目与授权

**感谢 [panedioic](https://github.com/panedioic) 开发的 [OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine)。** 本次采用其 UE 5.8.4 分支的 [94f24d3fe](https://github.com/panedioic/OHUnrealEngine/commit/94f24d3fe49a24318b95496ba042c399e1598919)。该项目提供 OHOS 平台、工具链、资源烘焙目标、部署模板和引擎桥接层。需要有 Epic 源码访问权限的 GitHub 账号才能打开相应仓库。请先读上游的 `README_OHOS.md`。

本仓库按 [MIT](../LICENSES/MIT.txt) 公开我们编写的游戏适配代码、构建脚本和检查工具。引擎、上游模板、SDK 与第三方库由开发者按各自的许可另行取得。公开包只包含随游戏运行的二进制和必要资源。参见 [Epic 的 Unreal Engine 许可协议第 4、5 节](https://www.unrealengine.com/eula/unreal) 和[本项目许可范围](../LICENSES/)。

## 先判断需要哪一条路径

- 想在自己的设备上运行现成 HAP，可直接看下文的「签名与真机」。发布页文件名带 `unsigned`。
- 想复现本项目，从下一节开始。所有中间产物放在仓库外的短路径下，原版 Windows 和 Android 工程保持原有渲染设置。
- 要移植自己的 UE 游戏，可以复用平台准备、音频、原生播放器和检查思路。请改用自己的包名、资源目录、图标和模块名。本游戏的打包白名单与素材检查有意写明了具体项目名。

## 1　准备工具链

开发环境为 Windows x64、PowerShell 7、Python 3.11 以上、DevEco Studio 6.1.1 对应的 OpenHarmony SDK API 24、Clang 20、CMake 和 Ninja。编译器和设备端的 sysroot 需配套。SDK 路径最后一级使用 API 号，尽量选无空格的短路径。使用 Windows 上能运行的 UE 5.8 编辑器处理材质。

1. 按上游说明取得引擎依赖并保留 LinuxArm64 内容。以该分支构建 Win64 的 UnrealPak、ShaderCompileWorker、编辑器和 OHOS 平台模块。
2. 在当前 PowerShell 进程中配置 `UE_OHOS_ROOT`、`OHOS_SDK`、`OHOS_NDK_ROOT`、`OHOS_CLANG20`、`OHOS_CLANG20_RESOURCES`、`DEVECO_STUDIO_HOME` 和 `DEVECO_SDK_HOME`。资源目录需要 Clang 20 头文件、目标端的编译器运行库、CRT 入口与 libunwind。按上游说明处理 crtbegin 和 crtend 的目标架构别名。
3. 依据该分支的第三方依赖版本清单交叉编译目标库。我们用到 zlib、ICU、HarfBuzz、Ogg、Vorbis、SDL3、OpenSSL 和 curl。缺库时先检查运行库的机器架构和 sysroot，再看链接顺序。
4. 这次在该提交上做过两个本地兼容调整。Windows 路径交给 CMake 前先把 OHOS SDK 路径转换成 CMake 格式。OHOSTargetPlatformControls 仅在目标启用引擎依赖时加入 Engine 私有依赖。新提交如已修复就不用重复修改。

## 2　分离移动端工程

以下命令从本仓库根目录依次执行。`$env:PP_OHOS_WORK` 指向一个还不存在的工作目录。`$env:UE_EDITOR_CMD` 指向用于编辑材质的 UnrealEditor-Cmd.exe。可用 `Get-Command python` 核实 Python 路径。

```powershell
$work = $env:PP_OHOS_WORK
$engine = $env:UE_OHOS_ROOT
$dev = $env:DEVECO_STUDIO_HOME
$project = ./harmony/Prepare.ps1 -Destination $work
$game = Split-Path -Parent $project
./harmony/AttachSound.ps1 -Project $project
./harmony/LightCopy.ps1 -Project $project -Editor $env:UE_EDITOR_CMD
```

[Prepare.ps1](Prepare.ps1) 复制工程和运行时资源，在副本中启用前向渲染、Vulkan SM5，关闭屏幕空间反射和 IoStore。这样能单独检查 Cook 和容器里的原生资源。[LightCopy.ps1](LightCopy.ps1) 在 ArtRoom 副本中给五种材质添加舱内应急补光，避免把移动端的亮度改动带回桌面版。

[AttachSound.ps1](AttachSound.ps1) 注册 [PPAudioOHOS](Native/PPAudioOHOS/)。我们的 SDL3 构建未提供可用的设备音频出口，游戏改用 OHAudio 接收 UE 混音结果，输出 48 kHz 双声道。回调请求的帧数与 UE 缓冲大小可能不同，[Output.cpp](Native/PPAudioOHOS/Private/Output.cpp) 会保留上一批还未播放的采样。

## 3　编译运行库、Cook 和 Stage

使用上游分支自己的构建工具。以下命令假设已构建其主机端工具。当前版本在独立的 Development 导出工程上准备内容和模板，另编译 Shipping 运行库。使用同一引擎提交与同一版本的游戏代码。构建期间如果退出码非零，请先检查本步日志。

```powershell
$build = "$engine/Engine/Build/BatchFiles/Build.bat"
$uat = "$engine/Engine/Build/BatchFiles/RunUAT.bat"
$editor = "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$pakTool = "$engine/Engine/Binaries/Win64/UnrealPak.exe"

& $build PastPerihelionEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
& $build PastPerihelion OHOS Development "-Project=$project" -CompileAsDll -Deploy -NoDebugInfo
if ($LASTEXITCODE) { throw 'Development build failed' }
& $editor $project -run=Cook -TargetPlatform=OHOS_ASTC -map=/Engine/Maps/Entry `
    -unattended -NoP4 -nosound -nullrhi -NoSplash -NoZenStore -NoEditorDomain `
    '-ini:Engine:[/Script/Engine.RendererSettings]:r.ForwardShading=True' `
    '-ini:Engine:[/Script/LinuxTargetPlatform.LinuxTargetSettings]:TargetedRHIs=SF_VULKAN_SM5'
if ($LASTEXITCODE) { throw 'Cook failed' }
& $uat BuildCookRun "-project=$project" -platform=OHOS -targetplatform=OHOS `
    -clientconfig=Development -skipbuild -skipcook -cookflavor=ASTC -map=/Engine/Maps/Entry `
    -stage -pak -package -nop4 -unattended -NoCompileEditor -NoZenStore
if ($LASTEXITCODE) { throw 'Staging failed' }
& $build PastPerihelion OHOS Shipping "-Project=$project" -CompileAsDll -Deploy -NoDebugInfo
if ($LASTEXITCODE) { throw 'Shipping build failed' }
```

如果首次生成主机端 UAT 工具遇到缺失的程序集，可先在这个分支运行 `RunUAT.bat -List`。只有链接出 .so 时，关卡资源、中文字体和视频还没有打进 HAP。

## 4　组装原生 HAP

```powershell
$export = "$game/Saved/StagedBuilds/OHOS/DevEcoProject"
$stage = "$export/entry/src/main/resources/rawfile/uefiles"
$cooked = "$game/Saved/Cooked/OHOS_ASTC"
$extracted = "$work/Extracted"
$workspace = "$work/App"
$movie = "$game/Content/Movies/Vigil.mp4"
& $pakTool "$stage/PastPerihelion/Content/Paks/PastPerihelion-OHOS.pak" -Extract $extracted
if ($LASTEXITCODE) { throw 'Pak extraction failed' }
./harmony/PrepareExport.ps1 -Export $export -Destination $workspace -DevEco $dev `
    -Project $project -Cooked $cooked -PakFiles $extracted -Film $movie
$runtime = "$game/Binaries/OHOS/libPastPerihelion-OHOS-Shipping.so"
./harmony/BuildUnsigned.ps1 -Workspace $workspace -DevEco $dev -Runtime $runtime -Film $movie
```

- [ConfigureExport.cjs](ConfigureExport.cjs) 使用 DevEco 随附的 JSON5 解析器，在空白模板副本中写入应用标识、图标和横屏配置。保留原来的本地签名工作区。构建脚本会拒绝带签名资料的输入。
- [IntegrateShell.py](IntegrateShell.py) 将项目的原生接口接到上游导出模板。脚本仅针对文首指明的模板版本。遇到模板不匹配时，请比较模板与接口位置再适配。
- [PackCabin.py](PackCabin.py) 将 Stage 清单、Pak 解出的数据、目标 Cook 和项目模型合成资源文件。Cook 的头文件、导出和批量数据应取自同一平台。直接把编辑器字体覆盖进设备包会造成启动失败。检查 ICU 数据、DroidSansFallback.ttf、Global 与项目着色器库、Vigil.topo、Watch.rig 和音频资源。
- [StageFiles.hpp](Native/StageFiles.hpp) 按清单把运行数据解入应用私有目录。内容标识变化时逐文件替换，全部成功后才写入就绪标记。存档与设置单独保留。启动使用松散资源模式，避免重复挂载 Pak。
- 主控视角的六段影片分开存放。ArkUI [播放器](Native/ColdCinema.ets) 从 rawfile 读取影片，UE 与 ArkTS 通过 [消息接口](Native/CinemaBinding.inc) 共享播放状态。播放中停绘三维场景，结束或跳过后回到本段对应的接管点。视频播放器处理随片声音，OHAudio 处理游戏声音。旧版三分钟影片仍供头盔记录使用。
- `PPFilmRequest` 的返回值为 0 时显示游戏。正式播放编号从 16384 起，负编号暂停。另留出 −1 表示等待首屏，−2、−3 表示中文、英文交接。播完、跳过和解码失败都会等虚幻在目标页面提交三次 HUD 后再撤掉提示。在仓库根目录用 Node.js 24 运行 `node harmony/CheckCut.mjs` 可离线检查旧回调、后台暂停和交接状态。真机需确认画面实际出现、跳过不触发下层操作、影片声音停止。
- 组装前确认工程副本的 `Content/Movies` 包含 `Vigil.mp4` 和 `Yard`、`Berth`、`Approach`、`Front`、`Strike`、`Land` 六个带 `_HD.mp4` 后缀的文件。`-Film` 指向旧版片源，同一目录下的六个文件会由 `PackCabin.py` 自动加入。`PrismFilm.ets` 和 C++ 字幕采用同一个 [时间表](../unreal/Art/Prologue/PrismReel.py)。
- 播放请求的最低一位表示语言，接着三位标记片号，之后十位记录以 0.1 秒为单位的续播位置，高位区分多次请求。播放器回报实际进度，暂停或切到后台时不依赖游戏帧计时。打包脚本不复制 Windows 播放模块、开发者设置或签名材料。
- 产物位于 `entry/build/default/outputs/default/entry-default-unsigned.hap`。[AuditTablet.py](AuditTablet.py) 校验包名、版本、权限、ARM64、音视频接口、资源清单摘要和包内影片。也可用 `python harmony/AuditTablet.py 文件名-unsigned.hap --public --film 实际打包的影片路径` 检查。仓库自带的影片是同剪辑的紧凑编码，需以实际送入打包的那份影片为准。

## 签名与真机

公开 HAP 未签名。先验证 Release 中的 SHA-256。真机安装前，需要使用与包名、设备及证书相符的签名资料。已有匹配权限的开发者可按[华为 HAP 构建与签名说明](https://developer.huawei.com/consumer/cn/doc/harmonyos-guides-V3/command-line-building-app-hap-0000001193655754-V3)对本地副本签名。若没有该包名的签名权限，可给 `PrepareExport.ps1` 和 `BuildUnsigned.ps1` 都传入 `-BundleName 自己已注册的包名`，独立检查时传入同一 `--bundle` 值，再用 DevEco Studio 配置自己的[调试证书和设备](https://developer.huawei.com/consumer/cn/doc/app/agc-help-debug-overview-0000001955332054/)并重新构建。

签名在单独的本地工程完成。不要把签名工程、证书、Profile、设备标识或个人目录提交到仓库。先用 `hdc list targets` 确认只有目标设备连接，再执行 `hdc install -r 本地已签名文件.hap`。升级已有安装时先确认包名与签名兼容，避免丢失进度。

第一次启动需要展开资源。先核对片头提示、暂停、跳过和进入休眠舱，再测试配电、调压、方向声、存档和后台恢复。对照[设备测试清单](store/Test.md)记录结果。应用市场的发行申请和签名 APP 单独处理。
