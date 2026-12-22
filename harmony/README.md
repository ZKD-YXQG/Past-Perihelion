# HarmonyOS · 0.0.5 冷启动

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

如果准备把项目适配到另一款 UE 游戏，建议从 [PPAudioOHOS](Native/PPAudioOHOS/)、[原生播放器](Native/ColdCinema.ets) 和[资源装载](Native/StageFiles.hpp) 开始。模型名称、包名、目录和机型画质档位需要针对各自工程调整。
