# HarmonyOS · 近日点之后 / Past Perihelion

[简体中文](#简体中文) · [English](#english)

## 简体中文

0.0.8「开普勒船坞」使用独立构建副本。主控生存调度、六段可交互序章和旧版头盔记录共用一个应用，存档互相独立。ArkUI 根据播放请求的语言和实际进度绘制字幕。两种语言共用每段片源。[0.0.7 公开测试版](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7)使用未签名 HAP，签名测试在独立副本中进行。

[从 UE 5.8 构建鸿蒙 ARM64 HAP](Port.md) · [本地验收记录](Build.md) · [中国大陆上架准备](store/)

移植基于 **[panedioic 的 OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine)**，感谢原作者提供 OHOS 平台、部署模板与原生桥接支持。查看上游仓库需具有 Unreal Engine 源码访问权限。

移植目标是在 ARM64 设备上运行同一套 C++ 关卡、同伴、存档和美术，保留横屏触控。用于中国大陆提审准备和本地测试。开发状态与正式发行分开记录。本目录不含 Epic 源码、开发者证书或 SDK。

## 准备

- Windows 上的常规 UE 5.8 安装版缺少 OHOS 目标。本次验证选用 UE 5.8.4 的社区 OHOS 适配分支。读取该分支需已有 Epic 引擎源码访问权。分支仍处于实验阶段，请勿将其源码公开镜像至本项目。
- 独立准备该分支的引擎和 GitDependencies。保留 LinuxArm64 依赖。参看该分支 README_OHOS.md，配置 OHOS SDK、Clang 20、混合运行库与第三方静态库。测试工具链为 DevEco Studio SDK 6.1.1 API 24 与 Clang 20.1.8。SDK 目录末级用 API 号，Windows 下避开空格，并在交给 CMake 前统一使用正斜线。
- [工程配置说明](Build.md) 和构建脚本只涉及本游戏。借助独立副本覆盖移动端设置，避免影响 Windows 和 Android。ARM64 游戏库需要同架构设备，x86_64 模拟器对页面的验证不能代替真机验收。
- [中国大陆发行准备](store/) 包括商店介绍、资质与隐私检查清单、测试步骤。尚未提交商店审核。Android APK 和鸿蒙原生安装包是两种独立产物。

## 运行状态

[0.0.5 Release](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5) 提供实验性 ARM64 HAP。文件名包含 unsigned，安装前请阅读[签名与真机说明](Port.md#签名与真机)。调试证书和已登记设备的安装包仅留在本地。尚未提交应用市场。

用 Node.js 24 在仓库根目录执行 `node harmony/CheckCut.mjs`，能检查两种语言、七种片源和异常回调。首帧和影片交接提示等到虚幻提交画面后再收起。实机还需检查字幕、横屏、跳过及前后台切换。平板将近景地表分成 64 块，保持相邻边的采样和碰撞形状一致。舱内光照随模型打包，重建见[美术工作区](../unreal/Art/Prism/README.md)。

如果准备把项目适配到另一款 UE 游戏，建议从 [PPAudioOHOS](Native/PPAudioOHOS/)、[原生播放器](Native/ColdCinema.ets) 和[资源装载](Native/StageFiles.hpp) 开始。模型名称、包名、目录和机型画质档位需要针对各自工程调整。

## English

0.0.8 Kepler Yard uses a separate build copy. The AI survival campaign, six-part interactive opening and old Helmet archive share an app, with different save slots for the two campaigns. ArkUI cues subtitles to media time and the language of each playback request. The two languages share each video. The [0.0.7 public playtest](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7) supplies an unsigned HAP. Local signing tests use a separate copy.

[Build an ARM64 HAP from UE 5.8](Port.md) · [Local verification history](Build.md) · [Mainland China submission preparation](store/)

Thanks to **[panedioic for OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine)**, including the OHOS platform, deployment template and native bridge. The upstream repository requires Unreal Engine source access.

The ARM64 version shares C++ levels, companions, saves and art with the desktop game and retains landscape touch controls. Local test status and published builds are recorded separately. This directory contains no Epic source code, developer certificates or SDKs.

### Preparation

- The standard Windows UE 5.8 installation used for the project lacked the OHOS target. The community UE 5.8.4 OHOS branch used here is experimental. Obtain Epic source access independently and keep its source out of the public project.
- Prepare the branch and GitDependencies separately, retaining LinuxArm64 dependencies. Follow README_OHOS.md upstream for the OHOS SDK, Clang 20, mixed runtime and third-party static libraries. Tests used DevEco Studio SDK 6.1.1 API 24 and Clang 20.1.8. End the SDK path with the API number. Avoid spaces on Windows and normalize to forward slashes for CMake.
- [Build notes](Build.md) and scripts concern the game only. Use an independent working copy for mobile settings to keep desktop and Android builds unaffected. Test the ARM64 runtime on an ARM64 device. An x86_64 emulator can only check the UI here.
- [Mainland China preparation](store/) covers draft listing copy, qualifications, privacy checks and test steps. No store review has been requested. Android APK and HarmonyOS HAP are separate builds.

### Availability

The [0.0.5 release](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.5) includes an experimental ARM64 HAP marked unsigned. Read the [signing and device notes](Port.md#签名与真机) before installation. Debug credentials and device-specific packages stay local. There is no app store release.

Run `node harmony/CheckCut.mjs` from the project root with Node.js 24 to check both languages, all seven sources and error callbacks. The loading and handoff covers wait for Unreal submissions. Check subtitle placement, landscape orientation, skip and foreground recovery on hardware. The tablet divides near terrain into 64 patches with shared edge samples and matching collision geometry. See the [art workshop](../unreal/Art/Prism/README.md) for the interior light files packaged with each room.

For another UE project, start with [PPAudioOHOS](Native/PPAudioOHOS/), the [native player](Native/ColdCinema.ets) and [resource installer](Native/StageFiles.hpp). Adapt model names, bundle name, directories and device quality profiles to the new game.
