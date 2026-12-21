# 鸿蒙构建记录 · v0.0.4

本页区分了可复现的准备工作和仍需验证的环节。目标是让两章游戏用同一套虚幻工程在鸿蒙运行。

| 步骤 | 首批发行时的状态 |
| --- | --- |
| 普通 UE 5.8 安装版 | 未识别 OpenHarmony 构建目标 |
| 受限访问的社区 UE 5.8.4 适配分支 | 已识别 OHOS 与 API 24 SDK，已启动 ARM64 交叉编译 |
| 本地原生依赖 | 已构建兼容层、zlib、ICU、HarfBuzz、Ogg、Vorbis、SDL3、OpenSSL、curl |
| 游戏侧适配 | 触屏移动、转向、长按、工具切换与同伴指令共用游戏内逻辑。移动端降低地形密度、风雪粒子数和碎块数 |
| ARM64 设备、正式签名与商店审核 | 尚未验收。首批发布不附未经验证的鸿蒙安装包 |

## 操作顺序

以下命令需要自行准备有权访问的引擎分支。在设置好对应工具链环境变量的 PowerShell 7 终端运行。选择一个不存在的短路径作为工作目录。复制程序不触碰主工程的渲染设置。

```powershell
$project = ./harmony/Prepare.ps1 -Destination (Join-Path $env:TEMP ("PP-" + [guid]::NewGuid().ToString('N').Substring(0,6)))
$engine = $env:UE_OHOS_ROOT
$build = Join-Path $engine 'Engine/Build/BatchFiles/Build.bat'
& $build PastPerihelion OHOS Development "-Project=$project" -CompileAsDll -Deploy
if ($LASTEXITCODE) { throw 'ARM64 build failed' }
```

交叉编译器需能找到 SDK 的 AArch64 运行库与 Clang 20 头文件。若报缺少 Oodle 的 LinuxArm64 库，请检查引擎依赖选择。请使用目标平台的原生依赖。模板中的默认名称、图标、包名、权限和签名需按本游戏独立设置。

内容烘焙使用同一分支的 Windows 编辑器、OHOS_ASTC、前向渲染和 SF_VULKAN_SM5。复制出的工程关闭 IoStore，便于核查平台打包后的文件。需要检查启动清单、配置、国际化数据、字体、插件描述、着色器、Paks、影片和原生库。仅生成 .so 或空壳工程不能视为可玩的 HAP。

开发调试与上架使用不同的构建及签名流程。发行前还需按[真机清单](store/Test.md)检查实际声画、输入、登录与存档，并复核底层依赖版本、第三方声明和隐私保护。
