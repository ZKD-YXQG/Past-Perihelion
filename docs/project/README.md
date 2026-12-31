# 近日点之后项目看板 · Past Perihelion project board

[简体中文](#简体中文) · [English](#english) · [0.0.7](https://github.com/ZKD-YXQG/Past-Perihelion/releases/tag/v0.0.7) · [Issues](https://github.com/ZKD-YXQG/Past-Perihelion/issues)

## 简体中文

**当前里程碑　0.1.2「天穹」公开测试。** [工作说明](../../unreal/RELEASE-012.md) · [验收方法](ZENITH.md)　**[公开版本与下载](https://github.com/ZKD-YXQG/Past-Perihelion/releases)** 从「新的远航」听新版序曲。从「子午线」试抢修、飞往赤道、接通前哨和驾驶车队。两条冰原结局都能抵达新篇。旧版任务从「头盔记录」进入，使用独立存档。0.0.6 只在本地预览。

[版本沿革](../../CHANGELOG.md) · [版本和附件清单](releases.json) · [打包与验收](RELEASE.md) · [0.0.8 验收](VALIDATION-008.md) · [0.0.7 测试记录](VALIDATION-007.md) · [参与开发](../../CONTRIBUTING.md) · [授权范围](../../LICENSES/)

### 到哪里改，怎样验收

| 工作 | 实现入口 | 合并前至少复核 |
| --- | --- | --- |
| 舱段与回路 | [门禁](../../unreal/Art/Prologue/PassagePlan.py) · [监控](../../unreal/Source/PastPerihelion/PrismAftercare.cpp) · [恒压供电](../../unreal/Source/PastPerihelion/PrismReserve.cpp) | 跨镜头不跳帧。切换舱位时编号、职业、设备与复苏状态对应。检查冷启动材质 |
| 画幅与字号 | [字体](../../unreal/Source/PastPerihelion/PPGlyphRun.h) · [测量](../../unreal/Tests/KeplerTypeAudit.py) · [画质对照](../../unreal/Tests/KeplerPixels.py) | 中英双语、小屏、平板、超宽屏和 4K。保留实际字形边界和点击区域 |
| 试航、休眠和受击 | [接管流程](../../unreal/Source/PastPerihelion/PrismJourney.h) · [镜头与字幕](../../unreal/Art/Prologue/) | 自动播放、手动翻页、跳过和中途读档均到达同一接管点。检查中英文和移动端 |
| 两章生存调度 | [规则](../../unreal/Source/PastPerihelion/PrismTide.cpp) · [工地路线](../../unreal/Source/PastPerihelion/PrismRoutes.cpp) | 轮换三种首醒职业，验证供电门槛、第二章会合、两种结局和失败后的重试 |
| 机房、存档和输入 | [记录](../../unreal/Source/PastPerihelion/PrismRecords.cpp) · [实机检查](../../unreal/Tests/) | 林娜可一直休眠。唤醒与两项自动操作分别确认。检查取消长按、双指缩放、重进和旧档隔离 |
| 画面和音频 | [模型](../../unreal/Art/Prism/) · [声音](../../unreal/Audio/) · [美术来源](../../unreal/ART.md) | 对照机位、暗部、高光和声像。检查素材来源、再分发范围以及移动端开销 |
| Windows、Android、鸿蒙 | [UE 工程](../../unreal/) · [鸿蒙移植](../../harmony/Port.md) · [包体验收](../../harmony/Build.md) | 从交付包重新解压或安装。区分模拟输入、实物设备、包内验证和商店状态 |

### 待验证的下一步

这些是供试玩反馈排序的候选项。下一个版本的范围和日期尚未确定。

| 编号 | 优先级 | 测试场景和交付证据 |
| --- | --- | --- |
| PP-01 | 高 | Android ARM64 ASTC 真机冷启动。记录系统代际、分辨率、前后台恢复和第二章读档结果，检查字幕和触控安全区 |
| PP-02 | 高 | 同一台鸿蒙平板已走完第二次寒潮，更新后读回第三天的三人手动存档。[实测](VALIDATION-008.md)见附录。换屏幕比例再测，重点看全图帧时间、温升与续航 |
| PP-03 | 中 | 从默认设置独立开三局，分别首醒三位船员。记录首次断电、第二人复苏和会合时间，定位提示不足或必败局 |
| PP-04 | 中 | 在同一雪地机位、曝光和画质下复核风雪、岩层与金属反射。记录画质收益和帧时间。保留可公开构建的基础资产 |

出现存档损坏、无法开局、卡死或签名资料泄露时优先处理，回归前暂缓对应平台发布。每个问题记录版本、平台、复现步骤、预期、实际和验证结果。修复者附上复测方法，复核者从干净目录重试。维护者确认校验值、许可和下载路径后发布。

## English

**Current milestone · 0.1.2 Zenith public test.** [Working notes](../../unreal/RELEASE-012.md#english) · [Acceptance](ZENITH.md#english)　**[Public downloads](https://github.com/ZKD-YXQG/Past-Perihelion/releases)** Choose **New voyage** to hear the overture. **Meridian** starts the refit, equatorial hop, planetary network and fleet missions directly. Both ice endings can reach this chapter. **Helmet archive** keeps the earlier missions in separate save slots. 0.0.6 was a local preview.

[History](../../CHANGELOG.md) · [Edition and file registry](releases.json) · [Build and verification](RELEASE.md#english) · [0.0.8 checks](VALIDATION-008.md#english) · [0.0.7 playtest report](VALIDATION-007.md#english) · [Contributing](../../CONTRIBUTING.md#english) · [Licensing](../../LICENSES/#english)

### Work areas and acceptance criteria

| Area | Entry point | Minimum checks before merge |
| --- | --- | --- |
| Bays and circuits | [Interlock](../../unreal/Art/Prologue/PassagePlan.py) · [Feed](../../unreal/Source/PastPerihelion/PrismAftercare.cpp) · [Backup power](../../unreal/Source/PastPerihelion/PrismReserve.cpp) | Check continuous motion, cold shader load, matching locker, bay number and revival state |
| Display and type | [Glyphs](../../unreal/Source/PastPerihelion/PPGlyphRun.h) · [Metrics](../../unreal/Tests/KeplerTypeAudit.py) · [Resolution test](../../unreal/Tests/KeplerPixels.py) | Chinese and English on small, tablet, ultrawide and 4K panels. Check actual type bounds and hit areas |
| Trials, sleep and impacts | [Journey](../../unreal/Source/PastPerihelion/PrismJourney.h) · [Reels and captions](../../unreal/Art/Prologue/) | Video, paging, skipping and resuming should lead to the same handover. Check both languages and mobile |
| Two survival chapters | [Rules](../../unreal/Source/PastPerihelion/PrismTide.cpp) · [Routes](../../unreal/Source/PastPerihelion/PrismRoutes.cpp) | Rotate all three first survivors. Verify the power requirement, chapter two reunion, both endings and retry after failure |
| Vault, saves and controls | [Records](../../unreal/Source/PastPerihelion/PrismRecords.cpp) · [Tests](../../unreal/Tests/) | Lina can sleep indefinitely. Keep activation and both automatic actions separate. Verify hold cancellation, pinch, resume and separate legacy slots |
| Art and audio | [Models](../../unreal/Art/Prism/) · [Sound](../../unreal/Audio/) · [Art sources](../../unreal/ART.md) | Compare matched views, shadow detail, highlights and stereo placement. Verify provenance, redistribution rights and mobile cost |
| Windows, Android and HarmonyOS | [UE project](../../unreal/) · [Port](../../harmony/Port.md) · [Package audit](../../harmony/Build.md) | Extract or install the actual delivery. Distinguish synthetic input, device results, package checks and store status |

### Next validation candidates

These items are open to playtest feedback. Scope and dates for the next edition remain undecided.

| ID | Priority | Scenario and evidence |
| --- | --- | --- |
| PP-01 | High | Cold boot on physical Android ARM64 ASTC hardware. Record OS generation, resolution, background recovery and chapter two reloads. Inspect caption and control margins |
| PP-02 | High | One HarmonyOS tablet reached the second cold front, then restored the day-three crew after an update. See [results](VALIDATION-008.md#english). Repeat at a different aspect ratio and track overhead frame times, heat and battery use |
| PP-03 | Medium | Start three default runs with a different first survivor each time. Record first outage, second awakening and reunion times. Identify missing guidance and unavoidable losses |
| PP-04 | Medium | Compare snow, rock and metal reflections from a fixed camera with matched exposure and quality. Record image improvement and frame time. Keep publicly buildable fallback art |

Prioritize save loss, startup failures, hangs and exposed signing material. Hold the affected platform until retested. Track version, platform, steps, expected and observed results and verification on each issue. The author supplies a test procedure, a reviewer repeats it from a clean directory and the maintainer checks digests, licenses and download paths before publication.
