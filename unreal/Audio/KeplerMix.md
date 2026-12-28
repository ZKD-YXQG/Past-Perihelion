# 开普勒船坞影片混音 · Kepler Yard film mix

[简体中文](#简体中文) · [English](#english)

## 简体中文

六份 48 kHz、16 位、双声道 PCM WAV 合计 240 秒。交互发生在卷与卷之间，每卷的第一个与最后一个采样点归零。完整影片可以按下表顺序直接拼接。

| 文件 | 单卷时长 | 完整影片位置 | LUFS-I | 真峰值 dBTP |
| --- | ---: | --- | ---: | ---: |
| Yard.wav | 34 秒 | 00:00–00:34 | −28.03 | −10.44 |
| Berth.wav | 47 秒 | 00:34–01:21 | −26.90 | −9.55 |
| Approach.wav | 60 秒 | 01:21–02:21 | −27.49 | −6.58 |
| Front.wav | 26 秒 | 02:21–02:47 | −25.20 | −8.53 |
| Strike.wav | 22 秒 | 02:47–03:09 | −22.35 | −7.18 |
| Land.wav | 51 秒 | 03:09–04:00 | −24.38 | −5.10 |

## 声音与画面

- **船坞**。开场 0–3 秒是船坞结构拾音。随着镜头靠近滑车，导轨电机声逐渐进入，声像随靠拢移动。8.90、10.30 和 10.80 秒依次是舰尾就位、舰艏就位和锁紧后的结构回响。12–16 秒的焊接通过电路与舰体传导，带极短的放电毛边。驾驶舱合闸、总线交换、时钟同步和自检通过分别落在 16.30、17.30、19.60 和 21.60 秒。
- **主控上线**。22 秒后进入白色棱镜空间，六条数据通道的声像从不同方向收向中心，对应 23.05、23.72、24.43、25.18、25.95 和 26.68 秒。27.50 秒核心上线。29.30 秒起驾驶舱中的投影环抬升，只在主控第一次看见地球时展开一个短乐句。卷尾淡出交给玩家试航。
- **离港与休眠**。点火以船坞结构中的低频和发动机反馈起笔。9 秒切到廊内，局部声场转到清洁车轮毂、门控继电器、压力锁与滑轨。休眠区落下微弱的乐句，通风与病床状态声逐步拉开距离。
- **碎石环**。埃吉尔和目的地的乐句逐渐让位给护盾和航控，第一波偏转与随后五次撞击各有起点。接管时刻与值守程序一致。主控上线和电力调入迎撞扇区之后才出现下一次短乐句。
- **辐射与失联**。前六秒只有微弱的船体声。辐射前沿到达母线后出现首个强瞬态。雷达和导航故障使用电气噪声，随着棱镜断联，响度与声场收缩到应急状态。
- **推进失效**。七次擦碰保留各自的走向，左舷核心破裂是最大转折。17.55 秒进入动力切断，20.60 秒后留出静默。下卷以低电力维持下的惯性滑行开场。
- **触地与复跳**。从船体热层拾音进入大气，24.32 秒的触地主要使用冰板剪切和舰体压力。约 30 秒记录中断，然后从外部微弱的风切到休眠舱后备继电器和单点监护。五次心电主瞬态以画面 QRS 为准，实测最大偏差约 1.5 毫秒。

所有剪辑使用已归档的 [OpenAI Sound 无损录音](PrismStage/recordings.json)。解码时分别核验 FLAC 和原始 PCM 的 SHA-256。新版影片独立交付，游戏音效、180 秒历史档案音轨和 300 秒《棱镜》组曲仍可按原流程复现。

## 重建与验证

从 unreal 运行，使用含 NumPy、SciPy、pyloudnorm 的 Python 以及 FFmpeg。输出目录应单独用于影片母版。

```powershell
$oldMix = 'D:/Kepler/SoundDesk/Mix'
$film = 'D:/Kepler/SoundDesk/RevisionB'
python Audio/KeplerMix.py $film --ffmpeg ffmpeg
python Tests/PrismSound.py $oldMix --film $film --ffmpeg ffmpeg
```

影片装配时，PrismPrint.py 默认读取 SoundDesk/RevisionB，也可用 --sound-dir 指定目录。两种尺寸封装完成后给测试命令加 --installed，即可比较回放音轨与原始混音。exposures.json 记录 110 个事件的时间点和来源区间。masters.json 记录单卷采样数、校验值、综合响度和样本峰值。

测试通过六卷的采样数、声道、卷边、响度、4 倍过采样真峰值和关键事件。原全量测试复核 89 个实机音频、21 个循环、180 秒档案封装与 300 秒组曲。独立重建六卷及两份清单逐字节一致。按 HD 192 kbps 和 4K 320 kbps 的 AAC 参数分别做纯音轨往返验证，最大相对 RMS 误差为 2.80% 和 0.72%。另见[本版检查记录](../../docs/project/VALIDATION-008.md)。

## English

The table above gives running times, integrated loudness and true peak for six stereo 48 kHz, 16-bit PCM masters. Each reel starts and ends at zero amplitude. In the game you control the ship between reels. A continuous screening lasts four minutes.

| Reel | What to listen for |
| --- | --- |
| Yard | The induction rail enters the mix as the camera approaches. The aft and forward sections seat at 8.90 and 10.30 seconds. At 10.80 the load travels through the couplers. Welding sounds come through the hull. Listen for the DC contact, data exchange, clock and final test at 16.30, 17.30, 19.60 and 21.60 seconds. |
| First light, part of Yard | Six returns move toward the core at 23.05, 23.72, 24.43, 25.18, 25.95 and 26.68 seconds. The clock locks at 27.50. The projector rises and the cue opens up at the first sight of Earth. |
| Berth | At nine seconds the rail and engine vibrations give way to wheel motors, a pressure lock and a sliding door. A short phrase leads to the ventilation and scattered ward monitors. |
| Approach | The score recedes as the watch compares the next five impacts with shield recovery and steering authority. The next phrase waits for the primary to divert power to the threatened sector. |
| Front | The opening flash is almost silent. The transient comes through the electrical bus. The signal narrows as the links fail. |
| Strike | The seven glancing contacts cross the hull before the port drive fails. Power cuts out at 17.55. Quiet follows at 20.60. |
| Land | Heated air gives way to ice shear and stress at 24.32. Recording stops at about 30 seconds. Wind and a relay lead back to one monitor. The five ECG peaks align with the monitor trace to within roughly 1.5 ms. |

All edits use the archived [OpenAI Sound recordings](PrismStage/recordings.json). Both FLAC and decoded PCM are checked. Follow the [main audio build](README.md#english) for the 89 game files, 21 loops, 180-second helmet archive and five-minute suite. The commands above build the film separately. Set --sound-dir when using an alternative master directory. After muxing, run the sound check with --installed to compare the embedded tracks against the mix.

The two logs record 110 edit points and six master checksums. A second render produced identical audio and logs. Audio-only AAC round trips at 192 and 320 kbps yielded maximum relative RMS errors of 2.80% and 0.72%. See the [candidate checks](../../docs/project/VALIDATION-008.md#english) for playback coverage.
