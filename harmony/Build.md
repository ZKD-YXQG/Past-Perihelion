# 鸿蒙构建记录 / HarmonyOS builds

## 0.0.8 · 开普勒船坞 / Kepler Yard

[本版实测 / Current device tests](../docs/project/VALIDATION-008.md) · [构建步骤 / Build steps](Port.md) · [影片交接 / Playback handoff](CheckCut.mjs)

本次公开的未签名包仅做结构和资源检查。以下真机记录来自前期候选版。

前期试玩版沿用同一包名和 ARM64 架构，AppScope 版本码为 8。感谢 [panedioic](https://github.com/panedioic/OHUnrealEngine) 提供 OHUnrealEngine。调试使用单独签名的安装包。测试阶段使用独立的存档与设置，避免用试玩进度覆盖原有的手动存档。正式存档读写沿用 0.0.7 的槽位。调试签名和设备凭据留在本地。

真机测试覆盖 2800 × 1840 横屏、影片字幕、播放交接、复苏按住与取消、抢修接驳、供电和生命维持、会合、寒潮后读档，以及双指缩放和转向。分阶段测试用到过制作中的片源和画面，详见上方的实测记录。设备帧率会随场景与负载变化。

The published unsigned package received structural and content checks only. Hardware results below belong to earlier builds.

The earlier candidate uses the same bundle name and ARM64 target with AppScope version code 8. Thanks to [panedioic](https://github.com/panedioic/OHUnrealEngine) for OHUnrealEngine. Hardware checks use a separately signed build. Lab playthroughs use their own save and settings namespaces to protect earlier manual saves. The compatible build retains 0.0.7 slots. Signing and device credentials stay local.

On a 2800 × 1840 tablet we checked landscape layout, captions, playback handoff, hold and cancellation during revival, repair coupling, power and life support, the reunion, restoring a save after cold fronts, pinch and rotation. Some development checks used interim footage and artwork. See the current test log above for coverage and frame timing under different loads.

## 0.0.7 · 棱镜 / Prism

[复现步骤 / Porting workflow](Port.md) · [OHUnrealEngine by panedioic](https://github.com/panedioic/OHUnrealEngine) · [原生影片层 / ArkUI playback](Native/ColdCinema.ets) · [包体核验 / HAP inspection](AuditTablet.py)

### 简体中文

- **目标**　原生 ARM64，`com.pastperihelion.firstlight`，版本 `0.0.7`，版本码 `7`，横屏。应用版本由 AppScope 定义。OHPM 工程与 entry 模块保留模板的内部包版本 1.0.0，避免把 0.x 应用版本当作 OHPM 包版本传给 Hvigor。沿用 panedioic 的 OpenHarmony 移植分支。私有引擎、导出模板和签名材料留在开发机。
- **玩法**　星舰主控、两章调度、备用机架选择及头盔记录运行同一套 UE C++。ArkTS 只负责窗口、生命周期、原生影片与对应字幕。默认休眠、唤醒成本和分别授权的自动操作不由平台层决定。
- **影片**　六段 1920 × 804、60 fps 的高清片段另加一个旧版片段。桥接层区分每次播放请求，按保存位置续播。切换到文字记录后，UE 直接用相同台词显示可翻页日志。
- **检查**　Shipping 共享库与主机编辑器模块使用同一份源码构建。资源采用 OHOS_ASTC 烘焙。包体检查核对 ARM64 动态库、OH Audio、影片桥接、七个片段的哈希、90 项指定资源、所有声波数量、署名及签名文件排除规则。验收结果针对未签名文件，不能用旧版的平板验证替代新版真机检查。
- **真机**　通过 USB 在一台华为平板上覆盖安装同包名的 0.0.7 本地开发版。下方按轮次说明设备实测和公开包的文件核验范围。设备的显示分辨率为 2800 × 1840。测试与对外打包分开，调试包和签名资料不随工程分发。未提交商店。
- **操作复核**　切换中英文，暂停影片并切回前台，检查长按取消、辅助点火、护盾分区和断电重启。读取 05:00 的驾驶员存档，测试 54 V 过压保护，改用 18 V 和 30 V 两路，短按取消后再长按合闸。电量由 101 升至 119 kWh。随后跟拍无人机、手动接驳检修机、恢复断路站、完成光路谜题。机房保持林娜休眠。

### English

- **Target.** Native ARM64 landscape build, `com.pastperihelion.firstlight`, version `0.0.7`, code `7`. AppScope sets the application version. The project and entry module keep an independent OHPM package version of 1.0.0. The build uses panedioic's OpenHarmony port. The private engine checkout, template and signing material remain outside the project.
- **Simulation.** Unreal C++ handles the primary AI, both survival chapters, the spare rack and Helmet archive. ArkTS manages windows, lifecycle, native video and captions. The game implements the voluntary activation cost and separate automation consent.
- **Video.** Six 1920 × 804, 60 fps HD reels accompany the earlier archive reel. Each playback session gets its own bridge ticket and may resume at a saved bookmark. Text mode stays in UE and reuses the same dialogue.
- **Verification.** The Shipping library and host editor module use the same gameplay sources. Resources are cooked for OHOS_ASTC. Package checks cover ARM64 libraries, OH Audio, the media bridge, hashes of all seven videos, 90 required assets, sound count, credits, and exclusion of signing files. Checks on an unsigned package do not establish physical-device behavior.
- **Hardware.** Tested 0.0.7 development builds over USB. The notes below separate device observations and checks on the public package. The device was a Huawei tablet with a 2800 × 1840 display. The debug build and its local signing material stay outside the distributed project. There has been no store submission.
- **Interaction checks.** Switched languages, paused a reel across backgrounding, cancelled a hold, used assisted ignition, routed shield sectors and restarted after shutdown. Loaded the pilot's 05:00 save. The reserve bus rejected 54 V. Switching to 18 V and 30 V, releasing early and then completing a hold raised the battery from 101 to 119 kWh. Followed the drone, coupled a rig manually, repaired the bus and reconnected the optical switch. Lina remained asleep.

### 2026-12-26 · 最终剪辑与触控 / Revised film and touch

[全平台测试记录 / Platform coverage](../docs/project/VALIDATION-007.md)

使用独立调试签名在同一台平板上覆盖安装。用系统调试工具向真实设备发送单点和双指输入。先从 05:00 驾驶员档进入地图，放大、旋转、捏合缩小、复位，再派出无人机。游戏时钟 06:30 出现带回物资的记录。随后从「新的远航」进行三项检查、离坞试航、赤道选址、基础航控交接、四次分区防御、最后一次点火以及关机前的两条联锁。六段原生影片均自然结束，触地后能看到三人名单。点选叶乔，按住约 0.31 秒再松开仍然休眠，长按后进入第一道指令。退出后把自动档还原到测试前状态，两份原有存档的 SHA-256 均与测试前一致。

We updated the same tablet with a separately signed debug package and sent single and two-contact gestures through the device test interface. Starting at 05:00 in the pilot save, we zoomed in, rotated, pinched out to the overview, reset and dispatched a drone. It returned with supplies at 06:30. A new voyage covered three checks, departure, equatorial selection, handover, four defensive sectors, the final burn and both shutdown interlocks. All six native reels ended naturally. The three survivors appeared after landing. Releasing Qiao Ye's control after about 0.31 s kept her asleep. A full hold opened the first-order guide. On exit, we restored the earlier autosave and checked both pre-existing save hashes.

| 三维实机画面 / On-device view | 秒 / s | Hz | 中位帧间隔 / Median ms | P95 ms | 最长 / Max ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 清晨总览 / Dawn overview | 9.983 | 29.95 | 33.33 | 49.98 | 50.00 |
| 放大后 / Zoomed in | 9.305 | 32.13 | 33.33 | 33.35 | 50.03 |
| 无人机离舰 / Drone departure | 11.083 | 26.98 | 33.34 | 50.00 | 50.03 |
| 侦察与返航 / Survey and return | 11.766 | 25.41 | 33.34 | 50.01 | 66.66 |
| 调整后 · 同一清晨存档 / After layout fix, dawn | 10.333 | 28.94 | 33.33 | 50.00 | 66.67 |
| 调整后 · 断路站面板 / After layout fix, bus panel | 11.033 | 27.10 | 33.34 | 50.00 | 66.66 |

每行包含 300 个呈现时间点。这一轮记录了工地详情面板展开时地图标签被缩放键遮挡的情况，用于后续的布局修正。以上统计是短时三维帧间隔采样，影片另由系统播放器解码。

Each row covers 300 presentations. This run revealed the overlap between the zoom controls and a worksite label when the detail panel was open. The measurements cover short 3D samples. The system player decodes video separately.

修正后再次覆盖安装并读回同一存档。「尾段拆解场」完整显示在缩放栏左侧。加减按钮保持当前工地，点按文字才切换目标。双指旋转后没有误派工，05:00 时钟与 101 kWh 电量不变。对照两个包中的原生库和 rawfile 资源，14 项中有 13 项的 SHA-256 一致，包括 UE 游戏主库、资源容器及全部 7 个影片文件。入口库 libentry.so 随调试和发布外壳不同。实际安装的是本机签名副本，公开未签名包需要自己的开发者配置。冷启动时首个可见菜单前可能有短暂黑屏。

We updated the app after the layout fix and reopened the same save. **Tail salvage** now fits to the left of the zoom controls. Plus and minus kept the site selected, tapping the label switched sites, and a two-finger rotation issued no work order. The clock and charge stayed at 05:00 and 101 kWh. Of 14 native library and rawfile entries, 13 matched by SHA-256 across the two builds, including the UE game library, runtime volume and all seven movies. The debug and release shells use different libentry.so files. Installation used a locally signed copy. The public unsigned HAP needs a matching developer configuration. The screen may be dark briefly before the first menu on a cold launch.

### 华为平板开发过程采样 / Huawei tablet development samples

以驾驶员开局、赤道着陆和第一天 05:00 的暂停视角为基准。三轮使用同一台设备的中画质预设，预设内部参数随优化而改变。画质预设调节 3D 画面比例，文字和原生影片层单独绘制。每行含 300 个显示时间点，最后三行冰原数据来自不同时间窗。

The reference save uses the pilot, equatorial landing and a paused map at 05:00 on day one. The same tablet used the medium preset throughout. Its internal parameters changed between builds. The preset scales the 3D scene independently of text and native movie playback. Each row covers 300 presentations. The final three map runs use separate time windows.

| 视角和改动 / View and change | 秒 / s | Hz | 中位帧间隔 / Median ms | P95 ms | 最长 / Max ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 冰原基线 / Field baseline | 24.415 | 12.25 | 83.33 | 116.67 | 149.99 |
| 冰面着色与远景剔除 / Snow shading and culling | 13.849 | 21.59 | 49.97 | 83.34 | 100.00 |
| 高空网格和场景分离 A / Aerial mesh and separate scene A | 10.033 | 29.80 | 33.33 | 49.98 | 66.68 |
| 同场景 B / Same view B | 10.016 | 29.85 | 33.33 | 49.99 | 50.02 |
| 重新读档 C / Reload C | 10.033 | 29.80 | 33.33 | 49.99 | 50.01 |
| 跟随驾驶员 / Follow pilot | 10.466 | 28.57 | 33.33 | 50.00 | 255.54 |
| 跟随无人机 / Follow drone | 11.033 | 27.10 | 33.34 | 50.00 | 50.02 |
| 电池舱 / Reserve room | 8.783 | 34.04 | 33.33 | 33.34 | 50.01 |
| 棱镜空间 / Prism space | 7.744 | 38.61 | 22.24 | 33.34 | 50.01 |

样本来自开发期调试签名包。跟随驾驶员时有一次约 256 ms 的长帧。数据只描述表内短时视角，不能据此推算整章性能、其他设备的表现或影片解码速度。两指手势和远景裂缝边缘在这组测量后继续调整。

The samples come from locally signed development builds. The pilot camera had a gap of about 256 ms. These short observations do not establish chapter-wide performance, results on other devices or video decoding rates. Two-finger gestures and distant crevasse edges changed after this sample.

### 调度视角采样 / Measuring the command view

读档后暂停模拟，待画面稳定再采样。测试前只连接一台授权设备，让游戏保持在前台。每组保留最近最多 300 条显示记录。需要展示第二次采样时，先等足一整组新记录，以免重复计数。

Load the save, pause the simulation and let the view settle. Use one authorized device and keep the game in front. For independent samples, wait for the buffer of up to 300 records to turn over between runs.

```powershell
python MeasurePrism.py --selftest
hdc shell 'hidumper -s 10 -a "unrealSurface fps"' | python MeasurePrism.py
```

[采样工具](MeasurePrism.py)仅计算相邻显示时间戳的间隔。平均显示频率为间隔数除以总秒数。P95 为按从短到长排列后约 95% 位置的帧间隔。保留长帧，既不去掉卡顿，也不把原生视频层的播放帧数算进游戏渲染帧数。

[The reader](MeasurePrism.py) reports the number of presentation intervals divided by elapsed seconds, plus the median, 95th percentile and longest gap. It retains stalls. These figures describe the Unreal surface and do not measure the separate native video layer.

---

## 0.0.5 · 冷启动

[移植方法和命令](Port.md) · 感谢 [panedioic 的 OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine) 提供 OpenHarmony 平台支持。

- 游戏自有部分包括原生音频输出、ArkUI 影片桥接、按清单装载资源、补光和移动端画质配置。公开构建采用干净导出目录，扫描包名、版本、声明权限、原生库、内容摘要和电影数据。
- ARM64 平板上使用本地调试签名，验证了启动、主菜单、触控电路板、门锁调压和读取进度。已登记设备的调试包保留在本地。GitHub 只提供未签名的实验版 HAP，安装前需匹配签名，尚未上架。
- 同一项目的 Windows、Android 和鸿蒙版本共用三分钟新版片头，按 60 fps 播放，含低分辨率渲染及光流补帧提示。真机测试范围详见 0.0.5 发布说明。

### 0.0.5 构建与验证范围

- 本次正式构建使用 UE 的 OHOS Shipping 和 DevEco 的 release 模式。安装包为 ARM64，包名 `com.pastperihelion.firstlight`，版本 0.0.5，版本号 5。HAP 清单未申请额外权限。
- 装载卷包含 7,145 项文件，其中有 64 项声音资产。实机签名副本与公开未签名包的游戏库、入口库、ArkTS 字节码、资源卷和影片均逐项比对了 SHA-256。CMake 关闭构建机的库搜索路径，避免把本地目录写进入口库。
- 在 API 26 平板上覆盖安装签名副本，能看到原有的自动存档。使用「新游戏」进入选角和三分钟片头，实机显示低分辨率与光流补帧说明，暂停和继续可用。其他机型和长时间运行仍需验证。

## 0.0.4 归档

本页区分了可复现的准备工作和仍需验证的环节。目标是让两章游戏用同一套虚幻工程在鸿蒙运行。

| 步骤 | 首批发行时的状态 |
| --- | --- |
| 普通 UE 5.8 安装版 | 未识别 OpenHarmony 构建目标 |
| 受限访问的社区 UE 5.8.4 适配分支 | 已识别 OHOS 与 API 24 SDK，已启动 ARM64 交叉编译 |
| 本地原生依赖 | 已构建兼容层、zlib、ICU、HarfBuzz、Ogg、Vorbis、SDL3、OpenSSL、curl |
| 游戏侧适配 | 触屏移动、转向、长按、工具切换与同伴指令共用游戏内逻辑。移动端降低地形密度、风雪粒子数和碎块数 |
| ARM64 设备、正式签名与商店审核 | 尚未验收。首批发布不附未经验证的鸿蒙安装包 |

## 后续本地验收记录

使用同一套两章游戏工程完成 ARM64 动态库编译、OHOS_ASTC 资源烘焙、UnrealPak 打包和 DevEco HAP、APP 组装。HAP 使用引擎 Development 运行库，DevEco 组装模式为 release。二者均未签名，尚未进行 ARM64 真机、开发者账号或应用市场审核测试。原生库、SDK、签名资料和平台导出工程不在仓库分发。

- 对 HAP 及 APP 内的 HAP 分别校验文件 CRC，复查启动清单中的 32,051 项资源，核对两个容器内 PAK、着色器和影片的 SHA-256。包内包含 64 项声音资产、两套 Vulkan SM5 着色器、中文字体和动态同伴模型。检查过两个容器中的游戏库、入口和 C++ 运行库都是 64 位 ARM。
- 当前 SDL3 构建关闭了音频后端。游戏使用 PPAudioOHOS 把虚幻混音器接到 OHAudio，两个包中的 ARM64 游戏库均链接 libohaudio.so。已核对模块配置与动态库依赖，实际出声、切后台恢复和音画同步仍需在设备上检查。
- 这是原版 0.0.4 内容。新版重制的片头和舰翼不属于这些测试包。导出后仍需 ARM64 设备验证影片、听感、触控、热量与存档。没有以桌面画面替代移动平台截图。

## 操作顺序

以下命令需要自行准备有权访问的引擎分支。在设置好对应工具链环境变量的 PowerShell 7 终端运行。选择一个不存在的短路径作为工作目录。复制程序不触碰主工程的渲染设置。

```powershell
$project = ./harmony/Prepare.ps1 -Destination (Join-Path $env:TEMP ("PP-" + [guid]::NewGuid().ToString('N').Substring(0,6)))
./harmony/AttachSound.ps1 -Project $project
$engine = $env:UE_OHOS_ROOT
$build = Join-Path $engine 'Engine/Build/BatchFiles/Build.bat'
& $build PastPerihelion OHOS Development "-Project=$project" -CompileAsDll -Deploy
if ($LASTEXITCODE) { throw 'ARM64 build failed' }
```

交叉编译器需能找到 SDK 的 AArch64 运行库与 Clang 20 头文件。若报缺少 Oodle 的 LinuxArm64 库，请检查引擎依赖选择。请使用目标平台的原生依赖。模板中的默认名称、图标、包名、权限和签名需按本游戏独立设置。

内容烘焙使用同一分支的 Windows 编辑器、OHOS_ASTC、前向渲染和 SF_VULKAN_SM5。复制出的工程关闭 IoStore，便于核查平台打包后的文件。需要检查启动清单、配置、国际化数据、字体、插件描述、着色器、Paks、影片和原生库。仅生成 .so 或空壳工程不能视为可玩的 HAP。

开发调试与上架使用不同的构建及签名流程。发行前还需按[真机清单](store/Test.md)检查实际声画、输入、登录与存档，并复核底层依赖版本、第三方声明和隐私保护。
