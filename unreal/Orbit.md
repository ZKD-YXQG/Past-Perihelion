# 天穹 · Zenith    /    0.1.2

[新版混音与复现 / Current mix and rebuild](Audio/README.md)　·　[远航与赤道航程 / Voyage and equatorial controls](RELEASE-012.md)

## 接力 · Relay    /    0.1.0

离坞测试可按任意顺序运行，完成后可重看。主机低功率点火后，姿控喷口成对试喷，再检查偏转场。电网过载后，主计算机剩余 30 秒供电，可以按住 F 提前关机。

Preflight checks can run in any order and be replayed. Low-power ignition leads to opposed trim pulses and a field sweep. After the overload the main computer has 30 seconds on emergency power. Hold F for early cutoff once both interlocks are armed.

**0.1.0**　机动时 V 在舰背摄像头与短程测距图之间切换。遭到撞击后，各推进通道的剩余推力参与合力和力矩计算。应急画面会明显衰减，操作和剩余推力读数保留在独立界面上。

In flight, V switches between the dorsal camera and a short-range reconstruction. After a strike, individual drive output affects both force and torque. Emergency sensor imagery deteriorates while the controls and thrust readouts remain on an independent display.

[本版声音制作 / Current sound production](Audio/README.md) · [片头和交接 / Film and handoffs](Art/Prologue/README.md)

## 棱镜 · Prism    /    0.0.7

### 简体中文

“新的远航”将任务分成影片和实机接管。控制台自检、主控苏醒和飞船遭撞击时的声音都按镜头时间定位。进入冰原后，音乐随寒潮与恢复进度改变。机具、无人机、热电回收器、断路站、地热井、船壳和应急电池回路有各自的声源位置。角色迈步时按移动距离选取六段积雪录音。设置里的配乐滑块调节游戏配乐，预混好的影片声音受总音量控制。

新版的配乐和音效由 OpenAI Sound 生成，项目贡献者完成录音选择、剪辑和混音。此前试用的 Kenney 音效保留在源码资料库中。影片中共有六次交接，文字记录模式保留这些操作。设备解码吃力时，可在设置中选择高清或改读文字记录。头盔记录保留了下文的出舱触发机制，播放新版《蓝色晨昏线》。

### English

New voyage alternates between film and playable handoffs. Console start-up, primary wake-up and hull impacts are timed to the picture. The surface score follows approaching fronts and progress. Rigs, the drone, thermoelectric unit, switchyard, bore, hull and backup circuit have separate emitters. Crew footsteps use six snow recordings and follow distance. The score slider controls music during gameplay. Master volume also controls the premixed film.

OpenAI Sound generated the music and effects. Project contributors selected, edited and mixed the recordings. The earlier Kenney CC0 library remains in the source archive. Text mode preserves all six control handoffs. Choose HD or text mode in Settings if video decoding is slow. Helmet archive keeps the exit trigger described below and plays the new Blue Terminator recording.

[Sci-Fi Sounds](https://kenney.nl/assets/sci-fi-sounds) · [Interface Sounds](https://kenney.nl/assets/interface-sounds) · [Impact Sounds](https://kenney.nl/assets/impact-sounds) · [CC0](https://creativecommons.org/publicdomain/zero/1.0/) · [署名 / Credits](NOTICE.txt)

---

## 头盔记录 · 蓝色晨昏线与气态巨星

完整解压后运行 PastPerihelion.exe。建议使用立体声耳机，进入游戏后按 Tab 可以切换界面。

## 从舱内到冰原

接通应急回路，校准舱门，在观测舱穿戴背包。卸压后释放破冰栓，沿破口外的断板前进。角色越过破口外沿，才会听到完整的出舱乐段。在舱内逗留或破冰后折返，都不会提前触发。

| 位置或事件 | 音乐 |
| --- | --- |
| 舱内 | 《蓝色晨昏线》开篇拆成三个不同配器的乐句，48 秒循环 |
| 破损的气闸 | 根据与外门的距离收低单簧管和弦乐，保留低频铺底 |
| 跨过破口外沿 | 从合奏的前奏尾部进入主曲第 6 小节，约 180 毫秒后落下第一记重拍 |
| 长时间在外 | 主段自然收尾，回到低密度氛围和风声 |
| 返回观测舱 | 出舱乐段约 2.5 秒淡出，12 秒内再次出舱沿用原进度 |
| 恢复主供电 | 以弦乐和圆号为主的主题再现，只触发一次 |

## 观测气态巨星

从观测窗或断板朝外看，行星受光方向与冰原的太阳一致。蓝白云带中有涡旋和暖色风暴眼。上层薄云与主云带以不同的速度移动，行星边缘有一层淡蓝的散射光。

配乐沿用《蓝色晨昏线》FL Studio 20 的原谱，以 VSCO 2 CE 实录弦乐、铜管和木管重配。行星使用程序生成的云层数据和实时着色器，未模拟整颗行星的大气流体。
