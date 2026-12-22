# 鸿蒙构建记录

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
