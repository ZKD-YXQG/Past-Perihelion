# 近日点之后 · 冷启动

三座休眠舱，两条必须接通的线路，只剩三安电流。先让另两个人活下来，再想办法走出这艘船。

### 第一次醒来

- 亲手拉下隔离开关，找回跨接线，给循环泵和门锁供电。调平舱压后，才能通过 07 号门。接线状态和压力读数都会随进度保存。
- 坠毁后折断的廊桥里有一只保温箱。机械师可以遥控 R-01 钻过隔板，地质学家可以测量冰楔，找出适合施加脉冲的位置。
- 电芯只够抢救一份航行记录。保留哪份会影响作业能力，也可能改变同伴醒来后的第一句话。恢复主电源后才能唤醒第二个人，第二章打通走廊后才能见面。
- 重新设计星舰的散热翼、休眠区和救援绞盘。三分钟开场有 17 个镜头，呈现超新星爆发、雷达干扰、导航失锁、护罩断电和迫降。

**片头采用低分辨率渲染和光流补帧，以 60 fps 播放。** 快速运动时可能有重影。开场有短暂强光和警报，按空格或点「跳过」可直接进入苏醒流程。独立影片附章节标记。

### 下载与运行

| 资产 | 使用方式 |
| --- | --- |
| `Win64.zip` | 解压整个目录，运行根目录的 `PastPerihelion.exe`。已在 Windows x64 检查启动 |
| `Android-arm64-ASTC.apk` | 横屏测试包，需要 ARM64 和 ASTC 支持。已检查签名及资源，尚未完成 Android 真机试玩 |
| `HarmonyOS-arm64-unsigned.hap` | **鸿蒙实验版，未签名。** 安装前需用匹配的证书及 Profile 签名。请先读[移植与签名指南](https://github.com/ZKD-YXQG/Past-Perihelion/blob/v0.0.5/harmony/Port.md) |
| `Opening.mp4` | 1920 × 1080 独立影片，保留宽银幕构图。游戏内已含同一剪辑，无需额外下载 |
| `SHA256SUMS-v0.0.5.txt` | 四个下载文件的 SHA-256 校验值 |

建议选择「新游戏」体验新增维修流程。0.0.5 使用独立存档，同号新槽为空时可读取 0.0.4 或 0.0.3 的旧档。四种主角与同伴组合已完成自动通行检查。

### 鸿蒙移植与致谢

感谢 **[panedioic](https://github.com/panedioic)** 开发的 [OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine)。本次同步公开[应用层适配源码、工具和构建步骤](https://github.com/ZKD-YXQG/Past-Perihelion/tree/v0.0.5/harmony)。上游引擎仓库需要 Epic 源码访问权限。鸿蒙平板使用本地调试签名完成了启动、触控和读档检查，公开 HAP 不含个人签名资料，尚未在应用市场上架。

[操作指南](https://github.com/ZKD-YXQG/Past-Perihelion/blob/v0.0.5/unreal/试玩说明.txt) · [片头制作](https://github.com/ZKD-YXQG/Past-Perihelion/tree/v0.0.5/unreal/Art/Prologue) · [开发对话选编](https://github.com/ZKD-YXQG/Past-Perihelion/tree/v0.0.5/docs/dialogue)

ZKD-YXQG 主导创作，OpenAI GPT（Codex）辅助开发。自有代码 MIT，原创美术、音乐与公开的脱敏对话 CC BY 4.0。旧原型、引擎和第三方组件[分别授权](https://github.com/ZKD-YXQG/Past-Perihelion/tree/v0.0.5/LICENSES)。

### English

Cold Start expands the first chapter with hands-on electrical repair, pressure control and two ways through a collapsed passage. The 60 fps opening uses low-resolution rendering and optical flow interpolation. It contains flashes and alarms. The game is in Simplified Chinese. The experimental HarmonyOS HAP is **unsigned** and needs a compatible signing profile before installation.
