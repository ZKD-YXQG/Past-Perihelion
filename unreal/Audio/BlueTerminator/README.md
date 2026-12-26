# 蓝色晨昏线 · Blue Terminator

[21 轨乐谱](BlueTerminator.mid) · [编曲数据](BlueTerminator.json) · [游戏内触发方式](../../Orbit.md)

这里保留了 FL Studio 母工程中 21 个声部的 668 个音符、原始力度、时值、声像、段落标记和音色角色。使用 FL Studio 或其他数字音频工作站按独立音轨导入 Type 1 MIDI，保留速度与拍号。乐谱为 60 BPM、4/4、96 PPQ。第二个 MIDI 端口从第 16 轨开始，若软件合并端口，请按轨道名称分别指派乐器。

| 小节 | 主题 | 编曲提示 |
| --- | --- | --- |
| 1–4 | 休眠 | 让钢琴和稀疏的高音留出回响 |
| 5 | 压降 | 在小节末收束低频，留出反向镲的起音 |
| 6–8 | 出舱 | 低铜管和弦乐先展开，竖琴与合唱后进入 |
| 9–12 | 巨星 | 拉开两组小提琴的左右声像 |
| 13–16 | 冰河 | 让间歇的冰晶音色穿过长音 |
| 17–20 | 越过边缘 | 检查定音鼓和低声部的余量 |
| 21–24 | 余晖 | 回到钢琴动机，给结尾混响留空间 |

每个音符按「起点 tick、长度 tick、MIDI 音高、力度」排列，`pan` 从左至右为 −1 至 1，`gm` 为从 0 起算的试听音色。运行 `python export.py` 即可从 JSON 重新生成 MIDI。声部参数可独立编辑。

游戏播放的是已渲染的音频及动态分段。编辑谱保留原始写作内容，试听音色、混响和动态处理需自行配置。FL Studio 个人工程使用的第三方采样、预置和插件未随仓库发布。乐谱 [CC BY 4.0](../../../LICENSES/)，导出脚本 MIT。

## English

[Editable 21-track score](BlueTerminator.mid) · [Arrangement data](BlueTerminator.json) · [In-game cues](../../Orbit.md)

The score preserves 668 notes across 21 parts from the FL Studio master, with velocities, durations, panning, section markers and instrument roles. Import the Type 1 MIDI as separate tracks in FL Studio or another DAW, preserving tempo and meter. It uses 60 BPM, 4/4 and 96 PPQ. Track 16 begins a second MIDI port. If your software merges ports, assign instruments separately by track name.

| Bars | Theme | Arrangement in the original score |
| --- | --- | --- |
| 1–4 | Cryostasis | Leave room for piano and sparse high notes to decay |
| 5 | Pressure drop | Pull back the bass and leave the end of the bar for a reverse cymbal |
| 6–8 | EVA | Bring up low brass and strings first, followed by harp and choir |
| 9–12 | Gas giant | Widen the two violin sections across the stereo field |
| 13–16 | Ice rivers | Let occasional ice textures pass through the sustained parts |
| 17–20 | Across the rim | Leave headroom for timpani and low instruments |
| 21–24 | Afterglow | Return to the piano motif and leave space for the final reverb tail |

Each note lists start tick, duration in ticks, MIDI pitch and velocity. The pan range is −1 at the left to 1 at the right. The preview instrument number in `gm` starts at zero. Edit the parts in JSON and run `python export.py` to regenerate MIDI.

The game plays rendered audio in dynamic sections. The editable score preserves the writing. Set your own instruments, reverb and dynamics for previewing it. Third-party samples, presets and plug-ins from the personal FLP are kept outside this repository. The score uses [CC BY 4.0](../../../LICENSES/). The export script uses MIT.

[0.0.6 实录管弦改编与素材 / 0.0.6 sampled re-orchestration and credits](../README.md)
