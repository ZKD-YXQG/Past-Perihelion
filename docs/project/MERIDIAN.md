# 子午线 · Meridian 0.1.1

[简体中文](#简体中文) · [English](#english)

## 简体中文

目标为 Windows 本地试玩，版本码 11。运行包与文件见[清单](releases.json)，操作与故事入口见[试玩说明](../../unreal/RELEASE-011.md)。保留上一公开版与前几次预览，工程不包含玩家档案、私有凭据或其他平台的签名。预览不创建远端标签。

### 分工与回归

| 范围 | 实现与验收 |
| --- | --- |
| 片头衔接 | [混音](../../unreal/Audio/README.md) · [媒体跟随](../../unreal/Source/PastPerihelion/PrismSound.cpp) · [音频检查](../../unreal/Tests/MeridianScore.py)。进入检查后可以等候、暂停和读档。碎石环自然切到冲击波应保留同一个演奏时钟 |
| 双线开局 | [存档结构](../../unreal/Source/PastPerihelion/PrismJourney.h) · [旧档回归](../../unreal/Tests/MeridianBranches.inl)。用临时数据校验 701 至 705，验证冰原两结局、取消、重开后互不覆盖 |
| 抢修、合同与调度 | [资源和网络](../../unreal/Source/PastPerihelion/MeridianRules.cpp) · [独立测试](../../unreal/Tests/MeridianSim.cpp)。检查断网传播、绕行、备用电源、联合工程、补给短缺、议事和三次发射 |
| 陆海空驾驶 | [载具与地形](../../unreal/Source/PastPerihelion/MeridianMotion.cpp) · [建模与装配](../../unreal/Art/Meridian/README.md)。压缩路线保存最多 24 个转折点。复航用油门、转角和高度输入，沿用手动驾驶的碰撞判断。风险超限会交回操控 |
| 影像与界面 | [画面检查](../../unreal/Tests/MeridianProof.inl) · [实机演示](../../unreal/Tests/MeridianTour.inl) · [审片索引](../../unreal/Art/Prologue/MeridianCues.py)。检查前哨、相机切换、接管、重开确认、中英文布局和双向跳转 |

### 如何复现

使用干净的独立工程，在 `unreal` 下执行后文命令。需要 UE 5.8、Visual Studio 2022 C++ 工具、PowerShell 7、Python 3.11+、NumPy、Pillow、SciPy、pyloudnorm、PyAV、FFmpeg。资产路径扫描另需 Python 3.14+。首次打包不必运行 Blender 和混音程序。修改声音或地形以后才需重新生成对应资产。打包前清理编辑器写入的本地设置，`edition.py check` 会阻止含本地开发密钥的构建进入交付流程。

- `Proof` 和 `Branches` 只使用临时配置。前者缩短移动与等待以覆盖状态，后者使用合成的旧档。`MeridianRules.ps1 -Diary` 另做 240 局模拟，交错派工、断网、驾驶和存档。`Samples` 使用与演示相同的模拟时序，另存 120 帧。
- `Movie` 使用 UE 的离屏画面和非实时音频设备，固定初始地理位置，以 60 Hz 逐步输入。无跳切或追加配乐。准备至少 62 GiB。视频编码后完整解码，对照 120 帧并复核声轨。可加 `-Synchronous` 改用串行写帧。
- `Listener` 覆盖首卷、交互和第二卷暂停恢复。`Screening` 跑完六段游戏内媒体切换。验证录音只来自 UE 内部总线。
- `PrismInstall.ps1` 不传 `-Engine` 时运行解压出的成品。测试使用新目录与无声模式，检查媒体声轨和音频资产存在性。声音播放质量由前述有声记录单独检查。

## English

Windows local preview, application code 11. See the [registry](releases.json) and [playtest notes](../../unreal/RELEASE-011.md#english). Earlier releases and local previews keep their own profiles. Player data, private credentials and signing files stay outside the project. Local reviews do not create public tags.

### Ownership and regression checks

| Scope | Code and checks |
| --- | --- |
| Score | [Mix](../../unreal/Audio/README.md) · [Transport](../../unreal/Source/PastPerihelion/PrismSound.cpp) · [Audio validation](../../unreal/Tests/MeridianScore.py). Wait at the inspection, pause and reload. The ring and radiation front share a music clock on natural playback |
| Two entries | [Record layout](../../unreal/Source/PastPerihelion/PrismJourney.h) · [Migration checks](../../unreal/Tests/MeridianBranches.inl). Temporary schemas 701–705 cover both ice endings, cancellation, restart and isolation |
| Refit and management | [Resources and network](../../unreal/Source/PastPerihelion/MeridianRules.cpp) · [Simulation](../../unreal/Tests/MeridianSim.cpp). Check outages, alternate paths, protection, joint works, shortages, votes and all three launches |
| Vehicles | [Motion and terrain](../../unreal/Source/PastPerihelion/MeridianMotion.cpp) · [Fleet](../../unreal/Art/Meridian/README.md). Each course retains at most 24 knots. The autonomous pilot uses throttle, steering and climb inputs through the normal collision model. It yields under unsafe conditions |
| Pictures and type | [Coverage](../../unreal/Tests/MeridianProof.inl) · [Game take](../../unreal/Tests/MeridianTour.inl) · [Cue sheet](../../unreal/Art/Prologue/MeridianCues.py). Check the outposts, camera changes, transfer of control, restart confirmation, both languages and review links |

### Reproduction

Run the commands below from `unreal` in a clean separate checkout. Use UE 5.8, VS 2022 C++ tools, PowerShell 7, Python 3.11+, NumPy, Pillow, SciPy, pyloudnorm, PyAV and FFmpeg. The path audit requires Python 3.14+. Prebuilt art and audio suffice for a normal cook. Regenerate only the production assets you change. Clear local settings written by the editor. The registry check rejects local development secrets.

- Proof and Branches create temporary profiles. Proof advances some waits and travel. Branches creates synthetic older records. `MeridianRules.ps1 -Diary` runs 240 sessions that mix dispatch, outages, driving and save transfers. Samples captures 120 views on the same clock as the continuous take.
- Movie uses offscreen UE pictures, a non-realtime audio device, a fixed initial location and scripted input at 60 Hz. No cuts or added score. Allow 62 GiB. A full decode verifies 120 comparisons and the audio. The `-Synchronous` option writes frames serially.
- Listener covers the first reel, live handoff and the second reel’s pause and resume. Screening checks all six media changes. Only UE output is recorded.
- Omit `-Engine` on PrismInstall to verify the extracted game. It uses a fresh directory without sound and checks for tracks and audio assets. Use the mixer recordings above to check playback.

```powershell
$ue = 'D:/Unreal/UE_5.8'
./Compile.ps1 -Engine $ue
python Tests/PrismAssets.py
python Tests/MeridianAssets.py
python Art/Prism/TypeCase.py --check
./Tests/PrismRules.ps1
# Optional extended regression
./Tests/MeridianRules.ps1 -Diary
./Tests/MeridianProfiles.ps1
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Branches
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Proof
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Proof -Width 1366 -Height 768 -Large -English
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Listener
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Screening
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Samples
./Tests/MeridianPlay.ps1 -Engine $ue -Mode Movie -OutputRoot D:/MeridianCapture
python ../tools/edition.py check
python ../tools/test_edition.py
./Package.ps1 -Platform Win64 -HDOnly -Engine $ue
./Bundle.ps1 -HD
python Tests/PrismArchive.py PastPerihelion-0.1.1-Win64-HD.zip
Expand-Archive PastPerihelion-0.1.1-Win64-HD.zip Saved/Play011
./Tests/PrismInstall.ps1 -Compact -Root Saved/Play011
./Tests/PrismInstall.ps1 -Compact -Root Saved/Play011 -English
```

完整连映版、演示和字幕放在同一目录后制作审片页。自带六卷的片头制作方法见[声音说明](../../unreal/Audio/README.md)。

Build the viewer once the screening print, gameplay movie and subtitles share a folder. See [audio notes](../../unreal/Audio/README.md) for making the screening print from the bundled reels.

```powershell
python Art/Prologue/CutRoom.py Saved/Screening -o Saved/Screening/Meridian-0.1.1-Review.html --preview
python Tests/KeplerCutMap.py Saved/Screening/Meridian-0.1.1-Review.html
python Tests/PrismPresentation.py Saved/Screening --study --reels Content/Movies
```
