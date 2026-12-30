# 子午线 · Meridian 0.1.1

**连映版**　58、56、64、28、25、55 秒，共 286 秒。《子午线》从一条演奏发展，两次接续分别落在 114 和 178 秒，保持每秒 48,000 个立体声采样帧。音乐穿过总装、自检、休眠和迫降。辐射警报响起时压低铜管音量。原有对白、机械声和环境声按镜头时间重新混音。影片的图像数据直接复制。

**实机**　六段游戏影片保留同步的台词、效果与环境。单独的音乐随首张有效画面进入，暂停、跳过和读档按播放器的实际时间处理。第三卷自然衔接第四卷时，共用同一条演奏。玩家可以停留在检查、试航和关机提示，音乐会过渡到相应的循环声部。直接打开游戏目录里的单卷视频只能听见现场声。完整连映版包含全部音乐。

**赤道**　《潮光》贯穿海岸、载具镜头和行星调度。风扇、六轮底盘、浪花随速度变化。广播压低音乐，播完自动恢复。两种清晨有不同的声音。`Audio/Meridian` 中的六份无损录音由 OpenAI Sound 辅助生成。录音后按游戏时序处理音量、频段、声像与衔接。另有原始拟音和词句来自下方历次制作记录。

**Screening print**　The six reels last 58, 56, 64, 28, 25 and 55 seconds. Meridian develops as one 286-second performance with continuations at 114 and 178 seconds, in stereo at 48 kHz. The brass dips for the radiation alert. Existing dialogue, machinery and ambience are remixed to picture. The video stream is copied directly.

**In game**　Movie files carry synchronous dialogue, ambience and effects. Separate music starts with the first displayed picture. Pauses, skips and restored records follow the media clock. A natural transition from the third to the fourth reel keeps the same performance playing. Inspections, flight and shutdown use looping arrangements to accommodate the time the player needs. Opening a single game reel outside UE plays only its location sound. The screening print includes all music.

**Equator**　Tideglass continues through coastal travel, onboard cameras and planet management. Fans, tyres and spray respond to speed. The two possible dawn broadcasts duck the score. OpenAI Sound assisted the six original lossless recordings in `Audio/Meridian`. Level, spectrum, image width and transitions were edited against the game timeline. See the earlier credits below for existing Foley and calls.

### 重建 / Rebuild

普通编译不需要重建。制作时在独立工作树的 `unreal` 路径运行，使用新的目标目录。`--install` 会更新六段影片的声轨。还须在 UE 导入音乐。保存后再运行游戏。依赖 Python 3.11+、NumPy、SciPy、pyloudnorm、PyAV 和 FFmpeg。

Normal builds can use the shipped assets. For production use fresh targets in the `unreal` directory of a separate checkout. `--install` updates sound in the six game reels. Import the music into UE as well. Use Python 3.11+, NumPy, SciPy, pyloudnorm, PyAV and FFmpeg.

```powershell
$ue = 'D:/Unreal/UE_5.8'
$project = (Resolve-Path PastPerihelion.uproject).Path
$import = (Resolve-Path Audio/ImportMeridian.py).Path
python Audio/MeridianMix.py Saved/MeridianPrint Saved/Screening --install
& "$ue/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -RiftAuthor -run=pythonscript "-script=$import" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -NullRHI
python Tests/MeridianScore.py Saved/MeridianPrint Saved/Screening/Meridian-0.1.1-HD60.mp4
python Tests/PrismPresentation.py Saved/Screening --study --reels Content/Movies
```

## 接力 · 0.1.0 Relay

**应急供电和三项检查**　OpenAI Sound 新录制七句英文提示，经剪辑存为 [Reserve.flac](PrismStage/Reserve.flac)。三句验收读数和两句电池提示由游戏状态触发。越限和脉冲回执进入第三卷。三项设备测试用原始机械声重新剪辑，跟随检查时钟。19 个运行时信号由 [EchoMix.py](EchoMix.py) 制作，六卷 48 kHz 声带由 [KeplerMix.py](KeplerMix.py) 混合。已保留上一版的《光的龙骨》和现场拟音。

**Emergency supply and commissioning**　The new [Reserve.flac](PrismStage/Reserve.flac) edit contains seven original English calls generated with OpenAI Sound. Three test confirmations and two battery calls follow live state. Threshold and wake acknowledgements are mixed into the third reel. Three new equipment stems edit the existing mechanical recordings to match test time. [EchoMix.py](EchoMix.py) prepares the nineteen runtime signals. [KeplerMix.py](KeplerMix.py) prints six stereo 48 kHz film masters. Keel of Light and the earlier effects remain in use.

## 0.0.9 录音 / Earlier Echo recordings

**回声新增录音**　《光的龙骨》40 秒，冲击和信号 21 秒，主控语音 28 秒。总装配乐跟随焊车、主机入座、舱段收紧与外壳封合。系统启动时让出空间给三句英文提示。六卷共 286 秒。[实机声音处理](EchoMix.py)导出 11 个声音，按扫描、受损、触地和供电状态触发。以下保留早期版本的配乐制作记录。

**Echo sessions**　Keel of Light runs 40 seconds, impact and signal textures 21 seconds and the system voice 28 seconds. The score follows the welding pass, engine seating, pressure hull preload and panel closure. It leaves room for three English lines at boot. The six reels total 286 seconds. [EchoMix](EchoMix.py) prepares eleven game sounds triggered by ranging, damage, ground contact and power. Earlier production notes follow.

### 早期录音与混音 · Earlier production notes

[录音清单 / Recordings](PrismStage/recordings.json) · [游戏音效 / Effects](StageFoley.py) · [配乐剪辑 / Music edit](StageScore.py) · [影片混音 / Dub](KeplerMix.md) · [测试 / Tests](../Tests/PrismSound.py)

## 简体中文

早期版本保留前作的原始录音和独立组曲，展开为 240 秒的[交互影片混音](KeplerMix.md)。清洁车的轮毂电机、气压确认、插销与门轨分别对齐机位时间。值守程序接管时的电气声跟随双重风险的时间戳。最后一卷在 24.32 秒触地。

早期版本使用 OpenAI Sound 生成的 6 段器乐和 7 组音效。共 16 分 42 秒，48 kHz、16 位、双声道。所有无损音频保存在 [PrismStage](PrismStage/)。文件校验值和解码后 PCM 的校验值分别记录，便于检查剪辑输入。项目文件中只放音频，不含账号数据、签名链接或续作状态。

游戏里的 89 个音频资产全部更新。11 段配乐中有 7 个主控循环与 4 个头盔记录片段。其余 78 个用于交互、脚步、环境和设备。音效随动作触发。悬停保持安静，按键、转动开关、接通电源有不同反馈。三台检修机、无人机、风机、断路站、地热井、船壳和应急回路共有九个定位声源，受距离与遮挡影响。积雪脚步有六段独立录音。寒潮来临时，日常配乐先降到风声以下，再逐渐带入紧张的乐段。

六卷影片分别混音，按照玩家进度播放。第一卷从船坞传声过渡到控制台自检和六条棱镜数据通道，第一次看见地球时才展开乐句。驾驶舱的震动来自舰体传导。撞击推进核心时，音乐留出空隙，让破裂、泄压和发动机停转听得清楚。对白使用中英文文字。开场音量归总音量控制，配乐滑块调节实机音乐。头盔记录根据玩家跨出舱门的时刻启动新版《蓝色晨昏线》。退回舱内停满 12 秒后才能再次触发。

独立的五分钟《棱镜》组曲由四段完整演奏剪辑而成。游戏保留撞击时的停顿，纯音乐版缩短了其中一处。下方旧版《纬度》与《蓝色晨昏线》制作资料和 [Kenney 素材库](PrismSources/sources.json) 仅供查阅早期方案。当前游戏和影片只使用本页上方列出的新版音频。

## English

An earlier edition retained the original recordings and standalone suite. The expanded 240-second [interactive film mix](KeplerMix.md) times wheel motors, pressure confirmation, latches and the door track to K-04. The handover sound follows the combined hazard trigger. Ground contact occurs at 24.32 seconds in the last reel.

The earlier cut used six instrumental recordings and seven effects sessions generated with OpenAI Sound. [PrismStage](PrismStage/) contains 16 minutes 42 seconds of lossless 48 kHz, 16-bit stereo audio. The manifest includes separate hashes for each file and the decoded PCM. It contains no account details, signed download links or continuation state.

All 89 game audio assets have been replaced. The eleven music cues comprise seven primary AI loops and four helmet archive cues. The other 78 cover controls, movement, ambience and machinery. Hover is silent. Key presses, switch rotation and power restoration have different tactile cues. Nine mono emitters track three rigs, the drone, wind rotor, switchyard, borehole, hull and reserve circuit. Distance and obstruction shape their sound. Snow footsteps draw from six independent transients. As a cold front approaches, the calm performance recedes into wind before the storm performance takes over.

Each of the six reels has its own mix and waits for the player's progress. The first reel moves from shipyard conduction through console relays and the six Prism data returns. The first score phrase starts as the primary sees Earth. Bridge shocks are heard through the structure. The score makes room for a breach, escaping pressure and engine rundown. Dialogue stays on screen in Chinese or English. Master volume controls the film mix. The music slider affects playable sections. In the helmet archive the new Blue Terminator performance starts when the player crosses the hatch. It can trigger again after twelve seconds back inside.

The standalone five-minute Prism Suite edits together four performances. The film retains the break for the drive impact. The listening edition shortens that rest. The earlier Latitude and Blue Terminator sessions below and the [Kenney library](PrismSources/sources.json) document earlier work. Current gameplay and film audio come entirely from the new recordings above.

## 复现 / Rebuild

从 `unreal` 目录运行。需安装 FFmpeg、NumPy、SciPy、PyAV、pyloudnorm。现有运行包已含所需音频。重新导入会替换工作副本里的音频资产和头盔记录音轨，如有本地修改请先另存。

Run from `unreal` with FFmpeg, NumPy, SciPy, PyAV and pyloudnorm. Packaged builds include the audio. Save any local edits before reimporting, which replaces the sound assets and the archive soundtrack in your working copy.

```powershell
$mix = 'D:/Prism/SoundDesk/Mix'
$film = 'D:/Prism/SoundDesk/RevisionB'
$ue = 'D:/Unreal/UE_5.8'
python Audio/PrismStage.py $mix
python Audio/KeplerMix.py $film
python Audio/ArchiveSound.py $mix --install
./Audio/ImportStage.ps1 -Mix $mix -Engine $ue
python Tests/PrismSound.py $mix --film $film
./Tests/PrismPlay.ps1 -Engine $ue -Mode PrismStereo -Gallery Spatial
python Audio/CheckPrismStereo.py
```

[影片装配](../Art/Prologue/README.md)完成后运行 `python Tests/PrismSound.py $mix --film $film --installed`，核对影片内的声音。声场测试只记录游戏自己的混音，依次核对右、左、正前方 2.61 米和 13.18 米，文件保存在 `Saved/PrismStereoQA.wav`。

After [assembling the film](../Art/Prologue/README.md), run `python Tests/PrismSound.py $mix --film $film --installed` to check the embedded tracks. The positioning test records only the game submix to `Saved/PrismStereoQA.wav` and checks right, left and two positions straight ahead at 2.61 m and 13.18 m.

---

## 0.0.6 · 纬度 / Latitude

[简体中文](#简体中文) · [English](#english)

## 简体中文

《纬度》是 180 秒的片头配乐。进近时，圆号和小提琴交替奏出向上五度的主题。穿过休眠区时，单簧管接过旋律。辐射前沿抵达前短暂收声，接触器跌落，电机降速。失去推力后，圆号把主题反向带回。两次撞击用不同的材料声表现，先是碎石撕开推进舱，再是冰层在舰体下开裂。

本地 FL Studio 20 母工程用 24 个独立音频轨和 16 个时间标记。前 18 轨是弦乐各声部、圆号、长号、大号、木管、低音风琴、合成合唱与打击乐，后 6 轨是推力、舱内空气、辐射与继电器、舰体破裂、再入与撞冰、地表横风。每条音轨均从零时刻开始，包含各自的混响和混音自动化。编辑时将同目录 WAV 与 FLP 一起保留。要改音符可用 [Type 1 MIDI](Latitude.mid) 或 [配器源文件](EquatorScore.py)。

[《蓝色晨昏线》](BlueTerminator/) 的原谱保留 21 个声部。这一版把出舱与供电主题改成实录弦乐、铜管与木管配器。跨出破口才触发主段，反复出入的重触发间隔为 12 秒。控件改用短促的接触声和摩擦声，远处设备只在首次进入有效距离时发出定位声。

## English

Latitude scores the 180-second opening. Horns and violins trade a rising fifth during approach. A clarinet takes over in cryostasis. A moment of near-silence gives way to falling relays and a motor losing speed. After the drive fails the horns bring back the theme in reverse. Fragments tearing through the drive bay sound different from the ice breaking under the hull.

The local FL Studio 20 master contains 24 independent audio tracks and 16 markers. Eighteen tracks cover bowed and short strings, horns, trombones, tuba, woodwinds, pedal organ, synthesized choir and percussion. Six more carry thrust, cabin air, radiation and relays, hull damage, entry and ice, and surface wind. Stems start at zero and include their own room tails and gain automation. Keep the WAV files alongside the FLP. For note edits use the [Type 1 MIDI](Latitude.mid) or the [orchestration source](EquatorScore.py).

The original [Blue Terminator](BlueTerminator/) score has 21 parts. The new EVA and power cues use recorded strings, brass and woodwinds. The EVA downbeat waits for the player to cross the breach. A stay of 12 seconds inside rearms it. Short contact and friction sounds accompany controls. A remote device gives a single acoustic cue when it comes within range.

## 采样和复现 / Samples and reproduction

[Versilian Studios VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/) · [Sam Gossner / VSCO-2-CE](https://github.com/sgossner/VSCO-2-CE/tree/440300901dfe9275fd84e0b7763af1f8443ae62e) · CC0 · [317 files and SHA-256 values](VSCO-manifest.json).

下载清单所指版本的 WAV，保持相对路径，放入工作目录的 Score/VSCO。运行下列命令需 Python 3、NumPy、SciPy 和 UE 5.8。只有重新导入声音时才需要最后一步。导入会更新 21 个同名 SoundWave 资源，请先保留手工修改。

Place the WAV files from the pinned version in Score/VSCO under the workspace, preserving relative paths. Run from the unreal directory with Python 3, NumPy, SciPy and UE 5.8. Only the last step requires Unreal. It reimports 21 SoundWave assets, so preserve manual edits first.

```powershell
$score = 'D:/Equator/Score'
python Audio/impact.py
python Audio/Rift.py
python Audio/Latitude.py $score
python Audio/PrintLatitude.py $score 0.084 print
python Audio/EquatorPlay.py $score
./SnowImport.ps1 -Engine 'H:/Unreal/UE_5.8'
```

`Score/Latitude.wav` 是主混音，`Score/Latitude` 保存 48 kHz 浮点分轨与 MIDI。按文件名顺序从同一时刻放入 FL Studio，保持单位增益即可复原混音。个人 FLP 和素材库不随 Git 源码分发。

`Score/Latitude.wav` is the stereo mix. The `Score/Latitude` directory contains 48 kHz floating-point stems and MIDI. Place the stems at time zero in filename order at unity gain to reconstruct the mix in FL Studio. The personal FLP and sample library stay out of the source distribution.
