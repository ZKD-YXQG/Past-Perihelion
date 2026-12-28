# 近日点之后　回声 · Echo

**0.0.9　Windows 高清本地预览　/　Windows HD local preview**

[简体中文](#简体中文)　·　[English](#english)

## 简体中文

舱外最后一个焊点熄灭。画面一黑，你听见主机说，感知系统正在启动。第一道回波扫出舰艉，细线慢慢连成外板。直到地球出现在舷侧，你才第一次知道自己有多大。

### 从船坞开始

- 将 `PastPerihelion-0.0.9-Win64-HD.zip` 解压到空目录，双击 **Start-HD.cmd**。它使用独立的 `PastPerihelion-Echo-HD` 目录。保留原有手动档。请勿覆盖 0.0.8，旧版电影包与新时轴不匹配。
- 选「新的远航」。船坞段从 68 秒缩到 36 秒。焊车沿龙骨行进，尾部工装承托推进器，耐压段先垂直落位再沿轴向收紧。首卷余下 22 秒交给主机自检。六卷过场合计 4 分 46 秒，字幕默认关闭。C 切换字幕，L 切换语言。
- 切入实机后，等待三路回波，或按空格跳过接入。打开三项读数，按 F 接管。V 在舰背镜头和测距重建间切换。试着短按 D 再松手，看反推如何消掉转速。
- 最后一次变轨时，注意右侧的六组推力读数。飞石仍在撞击，主机依次掉线，单侧损失会改变姿态。金色标记预告停止方向。可按住 F 辅助对准。断电前确认重启条件。

### 冰原上的第二次启动

自检会逐项解释值班栏。先复苏一名船员，派他或她去断路站合闸。在核心空间接回电力，观察干扰消退。选择还没有现场画面的回波，派出维修机或船员勘察。单位经过时，摄像头在粗略地形上补回实景。单位离开后只保留上次读数，重新接通电源也不会照亮整张地图。

手动档写入新版槽位。若从同一用户目录读取旧档，读取器会换算总装时轴，并按现有站点和人员推断最小观测范围。编辑器验收另用临时目录。旧版「头盔记录」沿用原来的第一人称玩法。

### 审片与限制

`Echo-0.0.9-Review.html` 与两段 MP4 放在同一目录，可按镜头或操作节点回看。主片只含六卷 CG。75 秒实机短片由编辑器用固定输入和检查点录制，包含跳切和游戏内加速。完整流程请运行游戏。可编辑总装工程及舱室、管线和动力数据在 `Echo-0.0.9-Shipyard.zip` 中。

本分支供本地审阅。只有本次总装段重新逐帧渲染，其他镜头沿用高清底片并重做部分故障画面和混音。镜头与典型运动路径经过抽查，复杂管路间仍可能存在局部相交。传感器按摄像头覆盖范围重建场地，没有逐像素模拟每块障碍物的遮挡。故障段含强光、视野模糊、噪声和撞击声。需要时可在设置中选文字模式。没有新版 4K、Android 或鸿蒙发行包。

## English

The last weld goes dark. A voice says, “Initializing perception systems.” A pulse finds your stern. Lines connect into panels. When Earth appears beside the hull, you finally understand how large you are.

### Start in the yard

- Extract `PastPerihelion-0.0.9-Win64-HD.zip` to an empty directory. Launch **Start-HD.cmd** to use the separate `PastPerihelion-Echo-HD` profile. Keep earlier installs, manual saves and movie packs separate. The old films use different timings.
- Choose **New voyage**. The assembly runs 36 seconds, down from 68. A welder travels the keel, tooling supports the drives and pressure drums descend before drawing together along the axis. Boot diagnostics take the next 22 seconds. All six reels total 4 min 46 s. Captions default to off. C toggles them and L changes language.
- Wait for the three returns or press Space to skip acquisition. Inspect three readings and press F to take control. V changes between a dorsal lens and range reconstruction. Tap D and release to see the opposite jets cancel your turn.
- Watch the six thrust channels on the last burn. Debris still hits the ship. Losing engines on one side changes attitude. Gold marks the predicted stopping direction. Hold F for help aligning, then set the restart conditions before shutdown.

### A second boot on the ice

Diagnostics introduce the watch indicators. Wake a crew member and send them to close the breaker at the bus coupler. Reconnect Power in the Prism. As the interference clears, select an unobserved echo and send a crawler or a crew member to survey it. Camera feeds restore local detail over a coarse terrain model. Departed units leave last-known readings. Restoring voltage only brings connected cameras back online.

Manual saves use new slots. When a profile contains old slots, the reader rescales the assembly time and infers limited coverage from existing sites and crew. Editor checks run in disposable profiles. Helmet archive retains the earlier first-person controls.

### Review and limitations

Keep `Echo-0.0.9-Review.html` beside both MP4s for shot and input markers. The main film contains the six cinematics. The 75-second gameplay reel uses actual editor rendering, fixed inputs, checkpoint cuts and in-game acceleration. Play the build for the entire sequence. `Echo-0.0.9-Shipyard.zip` contains the editable assembly and the deck, service and propulsion data.

This branch is for local review. The assembly has a new frame-by-frame render. Later shots reuse HD negatives with selected failure shots reprocessed and audio remixed. Representative paths were checked. Dense service lines can still intersect locally. Coverage is camera-based and does not trace every occluding surface per pixel. Expect flashes, blurred vision, noise and impact sounds. The settings offer a text log. This preview has no new 4K, Android or HarmonyOS delivery.
