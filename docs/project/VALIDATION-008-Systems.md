# 近日点之后 0.0.8 · 舰体系统高清预览
# Past Perihelion 0.0.8 · Ship systems study

[简体中文](#简体中文) · [English](#english)

## 发行包复核 · Release package checks

2026-12-28 · **0.0.8** · [GitHub](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.8)

下方保留前期预览记录。发行前重新生成了三个平台的包。Windows 解压后用独立测试档分别完成中文、英文各 17 个画面检查。Android ARM64 ASTC 包通过 APK v2 测试签名验证，包内七个视频文件的摘要与源文件一致。鸿蒙 ARM64 未签名 HAP 经结构检查，包含 7,368 项、89 个音频文件及影片桥接模块。两种移动包均未在真机上验收。鸿蒙包需要开发者使用自己的有效签名，项目移植方法参考 [panedioic/OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine)。

The earlier preview report follows. All three packages were rebuilt for release. The extracted Windows build passed 17 view checks in Chinese and another 17 in English with isolated test profiles. The Android ARM64 ASTC package passed APK v2 test-signature verification and all seven videos matched their source hashes. The unsigned HarmonyOS ARM64 HAP passed structural checks with 7,368 entries, 89 audio files and the movie bridge. Neither mobile package was tested on physical hardware for this release. Sign the HAP with your own valid developer credentials. Our port draws on [panedioic/OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine).

## 简体中文

本记录在公开前完成，针对 318 秒剪辑和独立的 Windows 高清试玩包。旧版 4K 影片的时间轴不同。此轮没有生成 4K 母版，没有公开发行。

### 试航与剖视

在主菜单打开「舰体图册」，选择 D07 左舷 07，再打开「三维剖视」。H 显示出入口。沿绿色的 R 07-08-P 到机房，按 B 查看这间舱室如何取电。点舱号放大接线端，按 T 切换为送风和回风。D08 展示回收船坞的上层检修廊，D09 是下层滑台，两者共用舱号 09-13-P。此处展示建造构型，可以选舱、转动、缩放和追查连接。179 间舱室未全部做成步行关卡。

| 项目 | 范围和结果 |
| --- | --- |
| Blender 母工程 | 重新打开后核实 3,246 个对象和 2,578,841 个源多边形。六张依赖图片已打包。九段耐压舱有八处分段接口。 |
| 通道 | 模型有 178 个舱门、84 个走廊隔离口、25 个梯口和 2 个救援旁通口。单独用 2,511 条射线抽查通道和穿舱孔，未发现阻挡。 |
| 线路 | 11 类系统，1,107 个节点、1,184 段线路，逐个检查 2,368 个端面。弯管按 5,809 段中心线计入半径，排除设计相接的接头后未检出交叉。 |
| 交互 | 180 个甲板位置对应 179 个舱室。614 个可选方向均有回路，537 条分舱路径沿实际管路逐段核对。流向标记不演算事故后的压力或流量。 |
| 尾流和惯性 | 主机 6 台，姿控喷口 12 个。每个喷口检查 41 条尾流射线。8 档更新率从 12 到 240 Hz，按住 D 3 秒转约 7.17°，松手反推，最终约 11.58°。推力、质量与惯量为游戏设定。 |
| 机位 | 核查 10 段总装运镜的 4,080 个相机位置。以 0.23 米为检查半径，对 2,837 个基础网格未检出接触。检查范围未覆盖所有运动零件之间的碰撞。 |
| 实机数据 | UE 分层载入 23 组网格，共 2,038,740 个三角形。测过图册、暂停与返回、触摸手势、供电与通风端点、两侧喷口与升降梯井。 |
| 文字 | 1280×720 英文大字、1920×1080 双语、2560×1080 中文共 68 个画面，3,527 次文字绘制。小屏有 15 处自动缩放。另查 1600×1000 的 46 个游戏画面、1,801 次文字绘制。各次均未发现文字越界、明显重叠或标签冲突。 |
| 兼容 | 使用独立测试档验证 701 到 702 迁移、旧拦截阶段接续到辐射前沿、飞行中阀门和角速度读写。保留其他功能的数字快捷键。 |

### 画面、声音和安装

- 高清连续版和六段游戏影片采用 1920 × 804、60 帧每秒。全片 318 秒，11 段新底片计 11,400 帧，另沿用 14 段未更改的高清素材计 7,680 帧。无补帧。船坞总装单独提供高码率的 68 秒版本。
- 检查 20 处渲染批次接点。全片 19,080 帧均已解码，视频包按呈现时间与六段游戏影片逐一对上。25 段底片共抽查 173 个时点。相对底片的分区平均亮度绝对误差最大为 2.86 级，满量程 255。审片页将总装的十次运镜分开索引，共 34 个入口。
- 中英文各 42 条字幕与字幕表相符，初始关闭。六段影片由已有原创录音重新剪辑，共 145 个声音事件，48 kHz 双声道。试飞短片的画面和游戏混音分别录制，再按相同驾驶动作对齐。剖视短片配用项目的舰内环境声。
- 鸿蒙过场切换与字幕通过桌面脚本检查。当前未检测到已连接的 HDC 目标。未制作本次试玩的鸿蒙安装包，未做平板实机验收。
- Win64 Shipping 包已解压到独立目录。用全新临时配置启动，核实 11 个游戏阶段、6 个剖视画面、6 条高清片源音轨和 20 个美术资源绑定。安装检查没有写入游戏存档。另用测试档核对了暂停、读档续播、字幕切换、手控三次变轨评分及坠落坐标在读档和航线交接时保持一致。
- 中英文两次分别在独立测试目录启动解压后的程序，17 个画面均有图像，未写入玩家档。包内 53 个文件与解压结果逐个比对。同目录的校验清单包含压缩包，排除了同一份解压文件。
- 两轮 1920 × 1080 离屏实测都按正常顺序播放了六段，字幕初始关闭。碎石环结束到辐射前沿开始播放分别约 130 和 112 毫秒。第一次记录到 18,796 个帧间隔，其中船坞有一次 105.8 毫秒的长帧。复测共 19,051 个帧间隔，船坞最长 18.1 毫秒，全片最长 20.3 毫秒。复测没有重现长帧，首次波动的原因未确定。计时统计的是 UE 游戏循环，排除起播缓冲、切换画面和抓图时间，不能据此推断每个显示器的实际刷新。
- 另在 1440 × 900 下开启英文大字字幕。全部 42 条按时显示，共检查 50 个画面、300 次文字绘制，未发现越界或明显重叠。画面验证使用静音的离屏窗口，声音另按已编码音轨与原混音比对。

## English

These pre-release checks cover the 318 s edit and the separate Windows HD study. The previous 4K pack uses different timings. No new 4K master or public release was made in this pass.

### Flight and inspection

In Deck plans choose D07 frame 07 port and open Inspect in 3D. Press H for access. Select the green R 07-08-P tag to follow the rescue bypass to the computer room. Press B for power. Choose the room tag to inspect its terminal and press T to trace supply and return air. The D08 gallery and D09 cradle share the address 09-13-P. This is an interactive model of the ship as built. The game does not provide walkable interiors for all 179 rooms.

| Test | Scope and result |
| --- | --- |
| Blender master | Reopened with 3,246 objects and 2,578,841 source polygons. Six referenced images packed. Eight joints connect nine pressure sections. |
| Openings | 178 room doors, 84 isolation openings, 25 ladder coamings and two rescue bypasses. None of the 2,511 sampled passage and penetration rays was blocked. |
| Pipework | 11 circuit types, 1,107 nodes, 1,184 runs and 2,368 checked end rings. No crossings detected along 5,809 radius-aware centreline segments outside intentional joints. |
| Navigation | 180 deck positions map to 179 compartments. All 614 navigation links have reverse links. The 537 room-specific traces follow the modelled lines in their directed order. Markers illustrate flow without calculating post-impact fluid pressure. |
| Propulsion | Six main drives, 12 attitude jets and 41 exhaust rays per nozzle. At eight update rates from 12 to 240 Hz, holding D for 3 s gave about 7.17° of yaw and braking brought the final heading to about 11.58°. Mass, inertia and thrust are game parameters. |
| Camera | The ten construction moves cover 4,080 camera positions. A 0.23 m radius test against 2,837 base meshes found no contacts. The check does not cover all moving part pairs. |
| Runtime | 23 mesh groups hold 2,038,740 triangles loaded selectively. Tested the register, pause and return, touch gestures, electrical and air endpoints, paired jets and ladder navigation. |
| Text | 68 frames and 3,527 text runs at 1280×720 large English, 1920×1080 in both languages and 2560×1080 Chinese. 15 runs automatically fitted the smaller view. A further 46 in-game frames covered 1,801 text runs at 1600×1000. No overflow, significant overlap or marker conflicts detected in these samples. |
| Compatibility | Isolated test saves covered the 701 to 702 migration, resuming legacy interception at the radiation front and restoring in-flight valve states and angular rates. Other number shortcuts are unchanged. |

### Film, sound and installation

- The linear cut and the six game files use 1920 × 804 at 60 fps. The 318 s film combines 11 newly rendered rolls totalling 11,400 frames with 14 unchanged HD rolls totalling 7,680 frames. No frame interpolation. A separate 68 s high bitrate sample covers construction.
- Checked 20 render-batch boundaries. All 19,080 frames decoded and the video packets matched the six in-game clips at their presentation times. At 173 sampled times across the 25 rolls, the worst mean absolute block-luma error against the source was 2.86 on a 255-point scale. Splitting the assembly roll into its ten camera moves gives 34 entries in the review page.
- Both caption tracks matched all 42 timed cues and start off. The six stereo mixes use 145 sound events at 48 kHz edited from existing original recordings. The flight sample combines a fixed-step viewport capture with a separate game-mixer pass of the same manoeuvres. The inspection sample uses the existing ship ambience.
- Desktop bridge tests covered HarmonyOS clip changes and captions. HDC reported no connected device. This preview has no new HarmonyOS package or physical tablet acceptance test.
- Started the extracted Win64 Shipping package using a fresh temporary profile. Verified 11 game stages, six ship inspection views, audio tracks on all six HD clips and 20 asset bindings. The installation check wrote no game saves. A separate test slot covered pause, resume, captions, all three flight targets without trim assistance and persistence of the impact coordinate through loading and course handoff.
- Chinese and English runs of the extracted package each rendered all 17 checks using separate test profiles. All 53 extracted files matched their ZIP entries individually. The delivery checksum list covers the ZIP without duplicating the extracted tree.
- Two 1920 × 1080 offscreen runs played the six clips in order with captions initially off. The interval between the end of the ring and playback of the radiation front was about 130 and 112 ms. The first run logged 18,796 frame intervals including one 105.8 ms outlier in the yard. The repeat logged 19,051 intervals. Its longest gap was 18.1 ms in the yard and 20.3 ms overall. The original outlier did not recur and its cause is unresolved. The figures measure the UE game loop during playback. They exclude initial buffering, scene handoffs and screenshots, and do not measure display scanout.
- A separate 1440 × 900 run with large English captions reached all 42 cues on time. No overflow or significant overlap was detected in 50 frames with 300 text runs. The offscreen runs used silent output. Encoded audio was checked separately against the mixes.
