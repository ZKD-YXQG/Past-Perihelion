# 近日点之后 · Past Perihelion 0.0.7

**棱镜 / Prism**　[简体中文](#简体中文) · [English](#english)

## 简体中文

**公开测试版。** 这次你是星舰 07 号的主控智能。要看新开场请选「新的远航」，直接试生存玩法可选「冰原开局」。旧版的第一人称任务在「头盔记录」，保留独立存档。完整操作见同目录的 `试玩说明.txt`。

### 舰桥重新通电

片头第 16 秒，控制台开始自检。球形主控在启航前第一次出现。41 秒的通道和 59 秒的特写共用 07 层的同一套休眠舱。1 分 45 秒回到驾驶舱，看冲击计数、缓存恢复和主控重建。2 分 40 秒前后，先有碎石擦过左舷，再有一块撞穿推进核心。逃逸的气体和碎片先散开。再入的亮边从舰艏形成，掠过散热器，在触地前消退。

### 值第一班

1. 在地球同步轨道完成检查。调整姿态、保持推力，锁定三个向量。休眠、护盾受击、最后一次变轨和关机之间留有操作时间。
2. 坠毁后，在程序员兼机械师沈牧、地质学家叶乔和驾驶员贺岚中先复苏一人。派人抢修断路站，派渡鸦 01 去尾段拆解场找合金。
3. **P** 进入棱镜，修复供电通道后再复苏第二人。走廊仍然堵着，先靠远程协作。第二章打通走廊后才能碰面。
4. 冰原有 16 处作业点。每次派工都会占用人手或算力。用 **B** 看工地，**N** 比较三个供暖档位，**I** 在电池舱操作四只拨杆。检修机到岗后可以接管，完成一次手动接驳。
5. **C** 提议值班章程，**M** 查看机房。第三次寒潮结束后，决定建设残舰据点还是拆下主机随队南迁。两条路线各有一段可重看的实机尾声。

### 林娜可以一直休眠

独立机房和供电、算力通道修复后，机架优先留给重载检修机鸢 03。只有玩家主动长按确认，林娜才会启动。需要至少 22 kWh 储电、2.6 kW 净发电余量和 2 条空闲线程。启动消耗 8 kWh，随后持续占用 2.6 kW 和 2 条线程。自动供暖和除冰还需要另行授权。休眠或断电保护会撤销托管，恢复供电不会自动唤醒她。两条结局都不要求唤醒林娜。

### 播放和平台

- Windows x64 请先把 `PastPerihelion-0.0.7-Win64-HD.zip` 解压到空目录，运行顶层 `PastPerihelion.exe`。如需原生 4K 影片，请将 `PastPerihelion-0.0.7-Win64-4K-Upgrade.zip` 解压至同一目录，合并 `PastPerihelion` 文件夹。完整版六段 3840 × 1608、60 fps 影片均有 1920 × 804 备份。播放卡顿时使用 `-PPCompact`。手动存档和主控自动记录分开保存，F5 会覆盖手动槽 1。
- Android 为 ARM64、ASTC、横屏的测试 APK。鸿蒙为原生 ARM64 未签名 HAP，安装前需要匹配的签名。两端均使用高清片源。在华为平板上使用独立调试签名的 0.0.7 开发版验证了接管操作、应急供电、无人机、检修机接驳和棱镜接线。Android 尚未进行实机测试。
- **平板操作**　长按带双环的按钮，沿外圈读进度。松手可取消。驾驶时拖动屏幕对准，再按住「点火」，或长按右下角的辅助键。进入冰原后，左下角控制时间。单指拖动地图，双指缩放或旋转，也可以用右侧按钮缩放或复位。轻触头像可跟随。点开「应急电池舱」，拨动两只开关使电压匹配，再长按合闸。
- 独立影片长 3 分 47 秒，含六个章节及中英文可选字幕。操作段落在游戏中进行。设置里的 **航行记录 → 文字记录** 将全部 40 条字幕改成可手动翻页的日志，保留全部接管操作。开场含强光和撞击声，空格或跳过按钮可跳过当前片段。
- 按 **L** 切换语言。配乐与音效来自 OpenAI Sound 的全新素材，含五分钟《棱镜》组曲。文字对白提供中英两种语言。

## English

**Public playtest.** You are the primary AI of Asteria 07. Start with **New voyage** for the opening or **Cold start** to go directly to survival. The earlier first-person campaign remains in **Helmet archive** with separate saves. Full controls are in `Controls.en.txt`.

### Bringing the bridge online

The console starts its self-test at 0:16. The spherical primary appears before departure. The corridor at 0:41 and the close-up at 0:59 share the same Deck 07 berths. At 1:45 the camera returns to the cockpit for the impact counter, cache restore and awakening. Around 2:40, small fragments score the port plating before a larger rock breaches the drive core. Gas and debris disperse. On entry the bright shock forms ahead of the bow, flows over the radiator and fades before contact.

### First watch

1. Complete the checks in geostationary orbit. Adjust attitude and maintain thrust to lock three vectors. Stasis, repeated impacts, the last burn and shutdown are separated by player actions.
2. Revive one of three survivors after the crash. Mu Shen is a mechanic and programmer, Qiao Ye a geologist, and Lan He a pilot. Send one survivor to the bus coupler and Rook 01 to recover alloy from tail salvage.
3. Press **P** to enter the prism. Reconnect Power to wake another person. The corridor stays blocked, so they help remotely. They cannot meet in person until the corridor opens in Chapter Two.
4. The ice field has 16 worksites. Each dispatch ties up a person or a compute thread. Press **B** to see districts, **N** to compare heat settings and **I** to operate the four physical switches in the reserve room. Take control of a working rig for a manual coupling.
5. Press **C** for watch charters and **M** for the vault. After the third storm, make the wreck a permanent outpost or take the mainframe south with the crew. Each route has a replayable in-engine epilogue.

### Lina may sleep through the campaign

Once the vault, Power and Compute are restored, the spare rack defaults to Kite 03. Only a deliberate hold can activate Lina. You need at least 22 kWh stored, 2.6 kW of surplus generation and two free threads. Starting costs 8 kWh. She then uses 2.6 kW and two threads. Automated heating and de-icing need separate consent. Sleeping or a low-power shutdown revokes assistance. Restoring power will not restart her. Both endings work without Lina.

### Playback and platforms

- Extract `PastPerihelion-0.0.7-Win64-HD.zip` into a new directory and run the top-level `PastPerihelion.exe`. For native 4K cinema, extract `PastPerihelion-0.0.7-Win64-4K-Upgrade.zip` into that same directory, merging the `PastPerihelion` folders. Each of the six 3840 × 1608, 60 fps reels has a 1920 × 804 fallback in the full build. Use `-PPCompact` if playback stutters. Manual saves are separate from automatic records. F5 overwrites manual slot 1.
- Android uses a landscape ARM64 ASTC test APK. The native ARM64 HarmonyOS HAP is unsigned and requires a matching signature before installation. Both mobile targets use HD reels. A separate debug build on a Huawei tablet exercised flight controls, emergency power, drone surveys, rig coupling and prism links. Android hardware remains untested.
- **Tablet controls**　Hold a double-ring button until its rim fills. Release early to cancel. Drag to aim and hold Burn, or hold the assist control. On Eos the lower left controls time. Drag to pan, pinch to zoom or twist to rotate. The buttons on the right zoom and reset the view. Tap a portrait to follow a unit. In Reserve cells, set two levers to the requested voltage and hold to discharge.
- The standalone film lasts 3 min 47 s. It has six chapters and selectable Chinese and English captions. Playable sequences remain in the game. **Settings → Flight log → Text only** presents the 40 lines as a reader with the same interactive handoffs. The opening includes flashes and impact sounds. Space or Skip bypasses the current reel.
- Press **L** to change languages. Music and effects use new recordings generated with OpenAI Sound, including a five-minute Prism Suite. Text dialogue is available in both languages.

---

ZKD-YXQG · OpenAI GPT (Codex) 协助开发 / development assistance · [项目与许可 / Project and licenses](https://github.com/ZKD-YXQG/Past-Perihelion) · [OHUnrealEngine by panedioic](https://github.com/panedioic/OHUnrealEngine)
