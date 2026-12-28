# 0.0.8 开普勒船坞 · Kepler Yard

[简体中文](#简体中文) · [English](#english) · [本地试玩说明 / Playtest notes](../../unreal/RELEASE-008.md) · [0.0.7](VALIDATION-007.md)

## 简体中文

**[最新舰体系统预览的验收记录](VALIDATION-008-Systems.md)** 对应 5 分 18 秒剪辑。下方原始数据对应此前版本。

本地候选版。下表记录开发期间的专项检查。编辑器模拟触控和物理设备分开验收。

### 画幅与排版

[排版检查](../../unreal/Tests/KeplerTypeAudit.py)读取每个抓帧时实际提交的文字位置、字体像素高度和测量宽度。以下各次检查没有发现越过屏幕边缘、超出预留宽度或明显重叠的文字。数字是各轮检查的样本数，包含重复出现的标签。它们只覆盖脚本抵达的画面。

| 画幅 | 模式 | 截图 | 文字绘制 | 字号中位数，像素 |
| --- | --- | ---: | ---: | ---: |
| 1024 × 768 | 中文大字 | 45 | 1,692 | 13 |
| 1024 × 768 | 英文大字 | 45 | 1,700 | 13 |
| 1024 × 768 | 英文自动 | 45 | 1,699 | 13 |
| 1280 × 720 | 中文自动 | 45 | 1,684 | 13 |
| 1280 × 720 | 英文大字 | 45 | 1,695 | 14 |
| 1280 × 800 | 英文大字，掌机预览 | 45 | 1,663 | 14 |
| 1366 × 768 | 中文大字 | 45 | 1,688 | 15 |
| 1440 × 900 | 英文大字 | 45 | 1,694 | 16 |
| 1680 × 1104 | 中文大字，掌机预览 | 45 | 1,655 | 19 |
| 1920 × 1080 | 中文自动 | 45 | 1,683 | 20 |
| 1920 × 1080 | 英文自动 | 45 | 1,693 | 20 |
| 2560 × 1080 | 英文自动，超宽 | 45 | 1,705 | 20 |
| 2560 × 1440 | 英文自动 | 45 | 1,693 | 26 |
| 2800 × 1840 | 中文大字，掌机预览 | 45 | 1,654 | 31 |
| 3440 × 1440 | 英文大字，超宽 | 45 | 1,711 | 29 |
| 3840 × 2160 | 中文大字 | 45 | 1,686 | 43 |
| 1600 × 1200 | 模拟触控，英文大字 | 8 | 349 | 18 |
| 1680 × 1104 | 模拟触控，中文大字 | 8 | 350 | 19 |
| 2800 × 1840 | 模拟触控，英文大字 | 8 | 350 | 31 |
| 1280 × 720 | 文字记录，中文大字 | 20 | 493 | 14 |
| 1680 × 1104 | 文字记录，英文大字，掌机预览 | 20 | 457 | 19 |
| 1024 × 768 | 会合，中文大字 | 11 | 169 | 13 |
| 1680 × 1104 | 会合，英文大字，掌机预览 | 11 | 160 | 19 |
| 1920 × 1080 | 会合，中文自动 | 11 | 168 | 20 |
| 3440 × 1440 | 会合，英文大字，超宽 | 11 | 168 | 29 |
| **合计** | 25 | **828** | **29,659** | — |

### 场景画质与字形

在同样的输出尺寸下，先按 100% 渲染场景，再改为 50%，让 3D 场景在每个方向各用一半采样数。对照[像素检查](../../unreal/Tests/KeplerPixels.py)读回的游戏截图。桌面预览用 1920 × 1080 英文，移动端预览用 2800 × 1840 中文大字。移动端数据来自编辑器，另有下方的鸿蒙真机测试。

- 065 号舱中央的一块画面中，桌面有约 80% 的像素发生变化，移动端预览约 86%。两组的 314 处文字位置和字号完全一致。
- 各检查两个可用的复苏按钮和一个供暖按钮。六处文字区共 64,439 个像素，RGB 逐点相同。
- 禁用时的复苏按钮底色不透明度为 61%。两处文字区共 25,336 个像素，其中 337 个有颜色差异。每通道差值最多为 1（满量程 255），以同一亮度中点划分字形后的覆盖范围一致。这里只对比指定控件。

### 复现和判定

- 上述 828 张画面的绘制记录包含 2,441 个工地标记和 2,410 段可见引导线。[排版检查](../../unreal/Tests/KeplerTypeAudit.py)核对标记离文字框的距离、框与框的间距，检查引导线是否穿过别的工地名。未发现冲突。
- 三轮模拟触控各执行 68 步。选中驾驶员，短按不复苏，拖离按钮不复苏，完整长按只唤醒驾驶员。切换救生舱会更换舱号和设备。复苏后原舱位的动态心电指示停止。另测缩放、旋转、手动拖动和重新聚焦。
- 启动过程核对了 47 个屏幕状态、六路回传的先后和配乐位置。主控在 27.50 秒锁定时钟。[混音记录](../../unreal/Audio/KeplerMix.md)列出每段音轨的来源和验证方法。
- [船坞导轨](../../unreal/Tests/KeplerSlipway.py)逐帧核对 720 帧的轴向分离和滑车位置，推进段与舰艏分别在 8.90 和 10.30 秒到位。30 片固定散热翼逐点比对单件，最大偏差低于 0.05 毫米。另有 18 片可脱离。喷口按半径的 1.18 倍检查，最小间距约 0.279 米。
- [工地标签测试](../../unreal/Tests/KeplerMap.cpp)复现英文地图上地热孔标记挡住测风桅名称的情况。再用两种文字宽度、四组可用画幅、两种订单面板状态和 24 个旋转角组合 384 种布局。每组均保留 17 个完整名称，标记、按钮框和可见引导线分开验收。
- [散热翼接触检查](../../unreal/Tests/KeplerCouplings.py)从导出网格中分离出 30 片固定翼，另外按安装姿态放回 18 片可脱离翼。六个翼根和 42 处节间连接均测到实际网格相接。逐一沿翼展方向拉开 72 厘米，42 处的包围盒仍然重叠，网格相接检测则全部转为未连接。此项只检查几何接触。
- [连续性测试](../../unreal/Tests/KeplerContinuity.py)复核五段线性运镜和门禁净空。过道跨镜头的两个采样点相距约 2.13 厘米。推进舱破口的实机坠地坐标与影片变换之间的最大分量误差约 0.00245 厘米。
- 在左舷广角镜头中，最近的前景石使用 5,120 个三角形，初始半径约 1.26 米。离线投影检查它从右向左通过画幅上部。七次擦碰均取新侧舱面上的首个命中点。
- [值守条件](../../unreal/Art/Prologue/Watchdog.py)覆盖只有回充不足、只有避让超限、短暂重合和中途恢复。双重风险连续 0.7 秒才交接。影片时间约 123.13 秒。第一次触冰发生在最后一卷 24.32 秒。
- 另将[船坞和主控启动](../../unreal/Art/Prism/KeplerStudies.py)导出成可编辑工程。用禁用自动执行的 Blender 独立重开。对 720 帧总装和 420 帧主控启动检查滑车位置、接缝、光路与时间标记。
- [净空检查](../../unreal/Tests/KeplerClearance.py)在重开的船坞工程中读取倒角后的网格和父级变换。将含散热翼的整舰包围盒沿两端滑车的最大行程扩展，与固定船坞逐三角形包围盒比较，保守净空超过 7.83 米。六台滑车压在两条导轨上。12 处承托面各下移 1 毫米均与龙骨分开，上移 1 毫米则全部相交。这里只测几何位置。
- 对六份 Blender 工程去除本机默认目录，重新打开校验对象、坐标和材质槽。地表实机网格采用 398 块落定碎片，另将 165 段裂纹投射到真实雪面，模型验收与图像验收分开。
- [规则测试](../../unreal/Tests/PrismRules.ps1)覆盖 96 条可行战役、失败路径和 426,723 次断言（含六种复苏次序、两人互望与第三人进场时的间隔）。旧版存档前缀及结构保持不变。

### 连续影片与游戏内片段

4 分钟影片含 25 个镜头，按每秒 60 帧编排，共 14,400 帧。23 个镜头为本版重制，合计 226 秒。“主控追踪”和“棱镜断联”的 14 秒保留自 0.0.7。两版画幅分别为 3840 × 1608 和 1920 × 804，均按原画幅播放。

- [底片核对](../../unreal/Tests/PrismExposure.py)为每种尺寸各取 131 个时间点，既检查六段游戏片源，也检查连续版。对照 384 × 201 的分区平均亮度，4K 版最差一帧的平均绝对误差为 1.10 级，高清版为 2.74 级，满量程 255。只在这组采样点比较。
- [连续播放检查](../../unreal/Tests/PrismPresentation.py)完整解码两版影片。按显示时间逐帧核对，连续版与对应六段游戏片源的 14,400 个 H.264 视频数据包各自一致。两版均有六个章节，中英字幕各 42 条。逐条核对文字及显示时间。声音另行检查。
- [离线审片](../../unreal/Art/Prologue/CutRoom.py)在 1440 × 930 和 536 × 932 两个窗口中检查镜头定位、台词筛选、固定原始帧、分辨率切换与记录意见。页面引用本机的影片和底片，不随游戏包安装。

### 播放节奏与片尾切换

[虚幻编辑器内检查](../../unreal/README.md#checks)在 Windows 上离屏运行，渲染上限 60 帧/秒。引擎关闭声音输出。音轨另与 48 kHz 母带比较。

- 中文 4K 和英文高清各抓取 50 张画面。逐条核对两组实时字幕，各 42 条，均在预留区域内。分别用两种片源测试读档续播，两次都从记录的 3.217 秒恢复。
- 同步抓图会影响计时。以 22 秒的第五卷为例，开启抓图时从首帧到交还操作记录为 30.498 秒。关闭抓图后，相同 4K 配置为 21.972 秒。下表仅用关闭抓图的复测值。
- 原先在着陆后初始化船员时才载入宇航服材质，如今在主菜单打开前准备好。右列取最后一卷结束事件至自检场景初始化日志的时差，分别来自改动前后各一次测量。编辑器缓存、进程负载和磁盘状态都会影响结果。载入成本前移，未测量总启动耗时变化。

| 窗口和片源 | 游戏更新间隔数 | 各卷 P99 最高值，毫秒 | 最长间隔，毫秒 | 超过 50 毫秒的次数 | 片内最大时差，毫秒 | 片尾切换，改前 → 改后，毫秒 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3840 × 2160 · 4K | 14,347 | 16.82 | 22.70 | 0 | 8.3 | 1540 → 388 |
| 1280 × 720 · HD | 14,350 | 16.82 | 18.52 | 0 | 3.5 | 779 → 395 |

计时只覆盖每卷首个与末个有效采样之间的范围，片内最大时差取各卷实耗时和媒体时间跨度之差的最大绝对值。切换时间另列。此项不测显示器实际呈现的画面数量、首帧等待和扬声器延迟。

### 门厅的亮度跳变

对比 0.0.7 与 0.0.8 第二卷的 09.00–22.00 秒，共 780 帧。按[复现命令](../../unreal/Art/Prologue/README.md#走廊闪烁复核--checking-the-corridor)同时做两项检查。

- 在 24 × 12 的固定网格上，20.05 秒处有 16 块亮度先升后降或先降后升，约占 5.56%，超过 5% 的检查线。逐帧看是左右门框的高光同时出画。只根据前后两帧预测位移，4K 下两侧分别向外移动 26、32 像素，中间帧这 16 块的亮度平均绝对误差均低于 2.06。把能由位移解释的格子单列后，这段镜头剩余的最大占比是 1.04%。另查跨镜头 36 帧，未见超过阈值的格子。
- 第二项把两代影片各自的亮度平面缩到 960 × 402，跟踪可辨认的墙面。下表为逐帧结果的第 99 百分位。误差以 8 位亮度级计。异常区域指 9 × 9 邻域中超过三成像素偏离预测至少 9 级的区域，占整幅画面的比例。边缘与遮挡会影响结果，无法用这项指标排除所有闪烁。

| 片源 | 稳定区域的平均误差，旧版 → 新版 | 异常区域，旧版 → 新版 |
| --- | ---: | ---: |
| HD | 0.978 → 0.457 | 0.461% → 0.040% |
| 4K | 1.144 → 0.440 | 0.458% → 0.036% |

门后 14 秒的休眠区另测 840 帧。4K 的平均误差第 99 百分位由 1.006 降至 0.428，异常区域同一分位从 0.036% 略升至 0.040%。复核 23.80 秒和 26.47 秒附近的原始画面时，标出的位置对应右侧通风栅和左下方从镜头前经过的亮点。该段单列，避免用门厅的结果代表整卷。

### 会合与读档

![第二章三人到达舱门外，Windows 编辑器截图](../kepler/Together-zh.png)

[会合演出检查](../../unreal/Source/PastPerihelion/PrismTest.cpp)使用已修通走廊的进度，分别接回供电和生命维持。观察两人走近、第三人走出舱门、另外两人转头和答礼。独处时不能回看。三人到齐后，验证回看前后的游戏时钟、储电量与事件计数相同。旅程经过两个寒潮后的平板读档另见下表。

- 中英文文字记录各覆盖 42 条正文、时间码和轨道号。休眠舱 065、069、073 与剧情中的沈牧、叶乔、贺岚一一对应。
- 测试覆盖先修通走廊再复苏第二人，以及第二人先醒、随后修通走廊两种次序。三套宇航服各保留 15 个关节，合计 454,998 个三角形。通过记录分区和焊接索引，检查织物、反光罩和发光条的接缝。
- 对游戏自身的立体声输出采样，48 kHz。正前方声源的远端电平比近端低 11.79 dB，左右声像分别测试。

### Windows 与 Android 安装包

- 把 Windows 完整包和高清包分别解压到空目录，使用新建的测试配置启动最外层的程序。[离屏启动检查](../../unreal/Tests/PrismInstall.ps1)在两个版本中都走完 11 个检查点，包括主菜单、六卷开头约 3.62 秒处、驾驶、主控空间、触地自检和复苏界面。检查窗口为 1366 × 768，完整包读取 3840 × 1608 影片，高清包读取 1920 × 804。两个程序均未写入玩家存档。片段采样与前文编辑器中的全长播放是不同检查。
- [启动资源检查](../../unreal/Source/PastPerihelion/PrismVerify.cpp)复核 10 张贴图、10 份材质的名称和对象路径，以及贴图尺寸。首次测试的旧计数要求正好 8 张，加入新贴图后会误报。现在[源码检查](../../unreal/Tests/PrismAssets.py)也比对启动清单和安装测试，改名、重名或漏项都会报错。
- 两个 Windows 压缩包分别有 57 和 51 个文件，另核对 13 和 7 份影片。Android 包的安装标识和版本号与清单相同，接口级别最低为 28，目标为 34。ARM64、ASTC，资源随 APK 交付。已验证 v2 签名、包内资源和七份影片。这个本地 APK 使用开发调试签名，清单允许调试，尚未在 Android 真机上运行。

### 鸿蒙平板实测

使用 2800 × 1840 的横屏平板。复测包使用隔离的进度与设置，先覆盖安装 0.0.7，再以同一调试签名更新。制作过程中带临时片源的包只用于调试，下表仅覆盖实际操作。未公开调试包和设备数据。

| 场景 | 操作与结果 |
| --- | --- |
| 启动、字幕与交接 | 看到载入提示。中英文切换后能播放新版首卷。暂停后跳过，提示正在交还控制权，随后到达离港前检查。三项检查均能点亮。另有[交接测试](../../harmony/CheckCut.mjs)覆盖 28 个组合 |
| 复苏与电池 | 三名船员的舱位和随身设备不同。短按松开没有误唤醒。长按唤醒贺岚。18 V 与 30 V 两组串联后合闸，储电从 93 到 111 kWh。再次读档，接触器已用，表针归零 |
| 飞行与接驳 | 驾驶员派出无人机返回物资，回充计时生效。检修机先左转再前进，距离由 3.7 米减至 1.1 米，停车后长按接驳，补入 38% 工时 |
| 隔舱条件 | 完成断路站，选择保温，校准三个棱镜开关，消耗 2 kWh 重连供电。第二位船员叶乔复苏后只能隔舱支援。走廊未修通，沈牧的复苏按钮保持锁定 |
| 会合与存档 | 另一次选择贺岚、沈牧、叶乔。第二人醒来时通道仍被封。15:40 修通走廊进入第二章。重连生命维持后，15:50 三人首次同框。随后修好风机、仓储、温室和阵列，林娜保持待机。经历两轮寒潮后，在第 3 天 06:40 手动存档。覆盖升级调试包后，读回同一时刻的三人队伍，可继续调度 |
| 俯视绘制 | 在同一设备的中画质全图下，更新前短测约 23.8 帧/秒，按高空视点剔除遮挡面后两次为 26.1 和 27.2 帧/秒。第二轮寒潮期间约 23.7 帧/秒。场景和负载会变，这些读数不代表稳定帧率 |

### 鸿蒙候选包

正式存档模式使用原有的 0.0.7 槽位。用 [OHUnrealEngine 移植流程](../../harmony/Port.md)分别准备未签名的发行构建和只供本机测试的签名构建。两份包的七个影片文件、游戏原生库和资源卷逐字节相同。资源卷含 7,366 项，其中有 89 份游戏声音资产。原生库去除调试符号后，24 个带数据的装载区段与编译结果一致。发行构建的模块清单未请求额外权限。

兼容版已在同一台平板上覆盖安装，系统登记的更新时间递增，首次安装时间保持不变。此次覆盖安装后设备处于锁屏状态。旧版手动存档读取和最后两卷的触屏交接仍待实测。下文记录此前隔离存档中的操作。

### 航行实测

在 2800 × 1840 的鸿蒙平板上，使用隔离进度覆盖更新。第 1 至 4 卷使用本版成片，第 5、6 卷当时仍在制作，本次只玩到最后一次点火。原生库去除调试符号后，24 个带数据的装载区段与构建结果一致。安装包中前四卷与对应游戏片源逐字节一致。

- 新航程中，短按确认仍停在原页。完整长按后经过总装、主控开机和投射，点亮离坞前的三个读数，辅助对准和点火后进入休眠区。
- 清洁车停稳后门锁打开。选择赤道冰缘，写入航向，进入节能休眠。值守程序交接后切换英文，点错扇区保持 0/4。改按 2、3、1、3 后进入辐射前沿。惯导丢失后回到手动点火。读档页出现对应的手动记录。
- 各卷分别取 6、7、8、8 张实机画面，去掉黑边、字幕和操作栏，按亮度与对应高清卷比对。各组最接近的画面时间都严格递增。这里只核对镜头和顺序。

### 地图手势

复测第 3 天 06:40 的存档。英文地图缩到最远时，原本遮住 Weather mast 的地热孔标记已经让开。17 个工地名同时可见。分别选中测风桅、地热孔，都能打开对应操作面板。改成中文大字后再次检查全图和测风桅，操作完成后恢复中文和自动字号。

在中画质下将模拟时钟暂停，每次记录 299 个显示间隔。英文全图修改前三次均值分别为 24.2、26.0、25.4 fps，修改后为 26.2、24.4、24.3 fps。帧间隔第 95 百分位在 50.0 至 66.7 毫秒之间。样本只反映地图界面，与由鸿蒙媒体组件播放的影片分开测量。

同一份存档中，选中育种舱后连续放大三次，工地仍留在操作面板左侧。双指顺时针转约 35°，工地保持在视野内。随后单指向左拖 390 像素，标记跟着手指约移动 390 像素。按缩小键后没有自动弹回，再点育种舱重新聚焦。游戏内时间仍为 06:40。

### 俯视与人物

以下三组使用同一台设备、中画质、第三天 06:40 的同一处存档，读档后双指缩到全图，调度保持暂停。每次采样 299 个呈现间隔，用总间隔除以总时长计算平均帧率。各行是开发过程中先后安装的版本，设备调频和风雪变化会影响结果。

| 版本差异 | 三次短测，帧/秒 | 第 95 百分位帧间隔，毫秒 |
| --- | --- | --- |
| 调整冰裂缝受光后 | 21.3、20.1、20.6 | 83.3、83.3、83.3 |
| 218 段管网按 16 条线路合并 | 25.2、21.3、22.6 | 66.7、83.3、83.3 |
| 加入工地可见面表和远景岩石共享顶点 | 25.1、27.0、25.4 | 66.7、50.0、66.7 |

岩石和雪盖在两个机位都保留 94,840 个三角形。高空处理的顶点数由 284,520 减到 78,243。引擎检查逐角比较了两套位置、纹理坐标和碰撞标记，近景保留原始法线。

初次三人会合时短测约 16.8 帧/秒。合并宇航服分区并调整地面反射光后，重看时两次录得 34.0 与 32.4 帧/秒。两处时刻和光照不同，不能直接计算性能增幅。首日大地图和第三日建成后的地图也分开记录。

## English

**[The ship systems study](VALIDATION-008-Systems.md#english)** covers the current 5 min 18 s cut. The original results below describe the earlier build.

Local candidate. The samples below are development checks. Editor touch simulation and physical tablet testing have separate acceptance steps.

### Display and typography

[The type audit](../../unreal/Tests/KeplerTypeAudit.py) reads actual draw positions, glyph pixel sizes and measured widths at capture time. The runs below found no edge overflow, text wider than its allocated space or substantial label collisions. Counts include repeated labels. Coverage is limited to the states exercised by each script.

| Resolution | Mode | Captures | Text runs | Median font pixels |
| --- | --- | ---: | ---: | ---: |
| 1024 × 768 | Chinese, large | 45 | 1,692 | 13 |
| 1024 × 768 | English, large | 45 | 1,700 | 13 |
| 1024 × 768 | English, auto | 45 | 1,699 | 13 |
| 1280 × 720 | Chinese, auto | 45 | 1,684 | 13 |
| 1280 × 720 | English, large | 45 | 1,695 | 14 |
| 1280 × 800 | English, large, handheld | 45 | 1,663 | 14 |
| 1366 × 768 | Chinese, large | 45 | 1,688 | 15 |
| 1440 × 900 | English, large | 45 | 1,694 | 16 |
| 1680 × 1104 | Chinese, large, handheld | 45 | 1,655 | 19 |
| 1920 × 1080 | Chinese, auto | 45 | 1,683 | 20 |
| 1920 × 1080 | English, auto | 45 | 1,693 | 20 |
| 2560 × 1080 | English, auto, ultrawide | 45 | 1,705 | 20 |
| 2560 × 1440 | English, auto | 45 | 1,693 | 26 |
| 2800 × 1840 | Chinese, large, handheld | 45 | 1,654 | 31 |
| 3440 × 1440 | English, large, ultrawide | 45 | 1,711 | 29 |
| 3840 × 2160 | Chinese, large | 45 | 1,686 | 43 |
| 1600 × 1200 | Simulated touch, English, large | 8 | 349 | 18 |
| 1680 × 1104 | Simulated touch, Chinese, large | 8 | 350 | 19 |
| 2800 × 1840 | Simulated touch, English, large | 8 | 350 | 31 |
| 1280 × 720 | Transcript, Chinese, large | 20 | 493 | 14 |
| 1680 × 1104 | Transcript, English, large, handheld | 20 | 457 | 19 |
| 1024 × 768 | Reunion, Chinese, large | 11 | 169 | 13 |
| 1680 × 1104 | Reunion, English, large, handheld | 11 | 160 | 19 |
| 1920 × 1080 | Reunion, Chinese, auto | 11 | 168 | 20 |
| 3440 × 1440 | Reunion, English, large, ultrawide | 11 | 168 | 29 |
| **Total** | 25 | **828** | **29,659** | — |

### Scene quality and text rasterization

We rendered the same output at 100% and 50% scene resolution, halving each dimension of the 3D render. The [pixel check](../../unreal/Tests/KeplerPixels.py) reads the captured game pixels. The desktop view used English at 1920 × 1080. The mobile preview used large Chinese type at 2800 × 1840 in the editor. Tests on a physical HarmonyOS tablet are documented separately below.

- Inside a region centred on berth 065, about 80% of the pixels changed on desktop and 86% in the mobile preview. The same 314 text runs retained their positions and sizes.
- We checked the two enabled revival controls and one heating button at each resolution. All 64,439 pixels in those six text regions retained identical RGB values.
- The disabled revival button uses a background with 61% opacity. Across both samples, 337 of 25,336 pixels changed by at most one level per colour channel out of 255. The stroke masks at a common mid-contrast threshold were identical. This comparison covers only the sampled controls.

### Reproduction and acceptance

- The 828 captures above logged 2,441 site pins and 2,410 visible leader segments. The [layout audit](../../unreal/Tests/KeplerTypeAudit.py) checks clearance from each marker to text cards, gaps between cards and strokes through other names. It found no conflicts.
- Three simulated touch runs exercised 68 steps each. Select the pilot, release early, drag away, then hold to completion. Only the last gesture may wake the pilot. Switching berths changes the station number and equipment. The moving heart monitor turns off on a vacant berth. Additional steps cover zoom, rotation, dragging the view and restoring focus.
- The commissioning check reconciles 47 console states with six returning channels and sound cues. Clock lock occurs at 27.50 seconds. The [mix log](../../unreal/Audio/KeplerMix.md#english) lists the source recordings and checks.
- [Slipway checks](../../unreal/Tests/KeplerSlipway.py) measure axial gaps and carriage positions in all 720 frames. The drive and bow stop at 8.90 and 10.30 s. All 30 fixed coolers match their reference part to within 0.05 mm. Another 18 leaves can separate. At 1.18 times each nozzle radius the smallest clearance is about 0.279 m.
- The [map test](../../unreal/Tests/KeplerMap.cpp) reproduces the thermal bore marker covering the weather mast label. It then combines two name widths, four display areas, two order-panel states and 24 rotations. All 384 layouts kept all 17 names at full width. Marker clearance, button bounds and visible leader strokes are checked separately.
- The [radiator test](../../unreal/Tests/KeplerCouplings.py) finds the 30 fixed leaves in the export and places 18 breakaways on their mounts. Triangle edges intersect the mating hardware at six seats and 42 joints. Pulling each joint open by 72 cm along the span leaves all 42 sets of bounds overlapping. The test reports no remaining contact in any of these open pairs. This is a geometric check only.
- [Continuity checks](../../unreal/Tests/KeplerContinuity.py) cover five linear camera tracks and pressure door clearances. The samples on either side of the aisle splice are about 2.13 cm apart. The maximum component error between the pump breach on the ground and its film transform was about 0.00245 cm.
- The close foreground rock in the wide port view uses 5,120 triangles and a nominal radius of about 1.26 m. An offline projection test follows its path right to left across the upper frame. For all seven glancing hits, a ray test on the new service gallery sets the first point of contact.
- [The watch test](../../unreal/Art/Prologue/Watchdog.py) exercises each isolated hazard, short overlap and recovery. Both hazards must hold for 0.7 seconds. Handover starts around 123.13 seconds into the screening. First ground contact occurs 24.32 seconds into the last reel.
- Exported the [assembly and first light](../../unreal/Art/Prism/KeplerStudies.py) for editing, reopened both in fresh Blender sessions with auto-execution disabled and checked the 720-frame haul and 420-frame boot. The checks cover seating, the six optical banks and their timing.
- The [clearance check](../../unreal/Tests/KeplerClearance.py) reads the reopened assembly after bevels and parent transforms. Extending the ship bounds, including the cooling banks, through the maximum travel in both directions leaves over 7.83 m between that box and every fixed gantry triangle box. Six bogies sit on two rails. Lowering each of the 12 shoes by 1 mm clears the keel. Raising each by 1 mm gives contact at every shoe. This tests geometry only.
- Six editable Blender files were reopened after removing a local default directory. Their objects, positions and material slots were compared. The runtime site uses 398 settled fragments plus 165 separate fracture segments projected onto the snow. Geometry and image acceptance are separate steps.
- [Rules](../../unreal/Tests/PrismRules.ps1) cover 96 viable campaigns, a failure path and 426,723 assertions, including all six revival orders, lines of sight and spacing during the third arrival. The earlier save prefix and schema are unchanged.

### Continuous film and in-game reels

The four-minute cut runs at 60 fps for 14,400 frames across 25 shots. This version includes 23 new shots covering 226 seconds. Two shots from 0.0.7, tracking in the core and the loss of prism links, account for the other 14 seconds. Both the 3840 × 1608 and 1920 × 804 editions retain the original aspect ratio.

- The [negative check](../../unreal/Tests/PrismExposure.py) sampled 131 times at each size in both the game reels and the continuous film. Using a 384 × 201 grid of mean luma values, the worst sampled frame had a mean absolute error of 1.10 levels in 4K and 2.74 in HD on a scale from 0 to 255.
- The [presentation check](../../unreal/Tests/PrismPresentation.py) decoded both films in full. At all 14,400 presentation times per edition the H.264 video packet matched the corresponding game reel. Both films contained six chapters and 42 captions per language. The check compared the wording and timing of every caption. Sound has a separate test.
- The [offline review page](../../unreal/Art/Prologue/CutRoom.py) was checked in 1440 × 930 and 536 × 932 windows for shot seeking, line search, pinning source frames, switching resolution and recording notes. It links to local prints and negatives and stays outside the game packages.

### Playback pacing and handoff

The [Windows editor checks](../../unreal/README.md#checks) ran offscreen at a 60 fps cap with engine audio output disabled. The audio tracks were checked separately against the 48 kHz masters.

- We captured 50 images for each of Chinese 4K and English HD. All 42 live captions per language fit their allocated space. Both playback tests resumed at the saved 3.217 s mark.
- Synchronous screenshots affect timing. On the 22-second fifth reel the 4K run measured 30.498 s from the first active sample through handoff with capture enabled. The same setup without capture measured 21.972 s. The table uses only runs with capture disabled.
- The game now prepares the suit material before opening the main menu. The earlier build loaded it during crew setup after landing. The last column gives the interval from the final end-of-stream event to the log marking initialization of the diagnostic scene. These are individual observations before and after the change. Editor caches, disk and system load vary. Moving that work earlier could affect startup time, which we did not benchmark.

| Window and print | Tick intervals | Highest reel p99, ms | Longest interval, ms | Intervals over 50 ms | Largest in-reel difference, ms | Handoff, before → after, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3840 × 2160 · 4K | 14,347 | 16.82 | 22.70 | 0 | 8.3 | 1540 → 388 |
| 1280 × 720 · HD | 14,350 | 16.82 | 18.52 | 0 | 3.5 | 779 → 395 |

Each reel was timed between the first and last active samples. We compared elapsed time against the media clock over the same period and reported the largest absolute difference across the six reels. Handoff was timed separately. The test cannot measure physical display cadence, time to first frame or speaker delay.

### Corridor exposure

We compared seconds 09.00–22.00 of the second reel across versions 0.0.7 and 0.0.8, a run of 780 frames. The [reproduction steps](../../unreal/Art/Prologue/README.md#走廊闪烁复核--checking-the-corridor) include two checks.

- At 20.05 s, 16 of 288 fixed tiles reversed brightness. This covers 5.56% of the image and exceeded the 5% review threshold. Both highlighted jambs were moving out of view. Using only the two neighbouring exposures to estimate travel gave outward steps of 26 and 32 pixels at 4K. Mean absolute prediction error stayed below 2.06 luma levels in each of those 16 middle-frame tiles. Accounting for verified motion separately left a peak of 1.04% over the take. A separate 36-frame check across the splice found no tiles exceeding the reversal threshold.
- The local check scales each luma plane to 960 × 402 and follows identifiable surfaces. The table reports the 99th percentile across frames. Error is in 8-bit luma levels. A patch counts toward the affected share of the full frame when over 30% of its 9 × 9 neighbourhood differs by at least nine levels from the predicted value on stable surfaces. Edges and occlusion limit what this check can detect.

| Source | Mean error on stable surfaces, old → new | Affected area, old → new |
| --- | ---: | ---: |
| HD | 0.978 → 0.457 | 0.461% → 0.040% |
| 4K | 1.144 → 0.440 | 0.458% → 0.036% |

The next 14 seconds in the ward were measured separately over 840 frames. At 4K the 99th percentile of mean error fell from 1.006 to 0.428 while the same percentile of affected area rose slightly from 0.036% to 0.040%. The flagged locations near 23.80 and 26.47 seconds line up with a vent on the right and a bright speck passing in front of the lens at lower left. The corridor numbers above apply only to the first take.

### Reunions and saves

![Three survivors at the lock in the handheld editor preview](../kepler/Together-en.png)

[The reunion test](../../unreal/Source/PastPerihelion/PrismTest.cpp) starts with a repaired passage, then connects Power and Life Support. The first pair walk towards each other. The third survivor steps through as the others turn and greet them. A lone survivor cannot trigger a replay. Once all three are awake, replaying leaves the simulation clock, stored charge and event counter unchanged. The table below covers an independent tablet run.

- Each transcript displayed all 42 lines with their timecodes and channel labels. The IDs 065, 069 and 073 belong to Mu Shen, Qiao Ye and Lan He respectively.
- The tests include a repaired corridor before or after the second revival. All three suits retain their 15 joints and together comprise 454,998 triangles. The section and indexing checks preserve boundaries between fabric, visor and lighting.
- The game recorded its own 48 kHz stereo mix. Distant playback measured 11.79 dB below the on-axis near reference. Left and right positioning were checked separately.

### Windows and Android packages

- We extracted the Windows full and HD packages into separate empty directories and launched the outer executables using fresh test profiles. Both completed the [11 offscreen checkpoints](../../unreal/Tests/PrismInstall.ps1) covering the menu, all six reels around 3.62 seconds in, pilotage, the core, diagnostics and revival. In a 1366 × 768 viewport the full package read the 3840 × 1608 tracks and HD read 1920 × 804. Neither check wrote a player save. The complete playback runs above took place in the editor.
- The [startup test](../../unreal/Source/PastPerihelion/PrismVerify.cpp) checks names and object paths for ten textures and ten materials, as well as texture dimensions. Its earlier fixed count of eight textures produced a false alarm after the addition of new maps. The [source check](../../unreal/Tests/PrismAssets.py) also compares the loader with the installation test and flags renamed, duplicate or missing entries.
- Windows full and HD contain 57 and 51 files respectively, including 13 and 7 verified videos. The Android package ID and version match the release manifest. The APK targets ARM64 with ASTC, minimum API 28 and target API 34. Assets are embedded. We verified the v2 signature, packaged data and all seven movies. The APK uses a development certificate and allows debugging. We have no Android hardware results for this build.

### HarmonyOS tablet checks

A landscape tablet ran at 2800 × 1840. Lab builds used separate save and settings namespaces. The first was installed over 0.0.7, followed by an update under the same debug signature. Interim video sets were for internal testing only. The rows below cover direct observations. The debug build and device data remain private.

| Area | Actions and observations |
| --- | --- |
| Startup, subtitles and handoff | Saw the loading cover and opened the new first reel in both languages. Skipping from pause showed the handoff, then the preflight checklist. All three readings responded. The [bridge test](../../harmony/CheckCut.mjs) covers 28 cases |
| Revival and reserve | The three bays showed different equipment. A short hold did not wake the pilot. A full hold did. Combining 18 V and 30 V increased storage from 93 to 111 kWh. The spent contactor and zeroed needles persisted after reload |
| Flight and coupling | The drone returned with materials and started charging. Turning left, then moving forward brought the repair rig from 3.7 m to 1.1 m. Holding the connector while stopped credited 38% of the work |
| Isolation | Restored the bus, chose insulation, aligned three optical toggles and spent 2 kWh to link Power. Qiao Ye woke in isolation and could only help remotely. With the corridor still blocked, Mu Shen remained locked out |
| Reunion and saves | Another run woke Lan He, Mu Shen and Qiao Ye in that order. The second survivor was isolated. Opening the corridor at 15:40 began Chapter Two. After Life Support reconnected, all three met at 15:50. We restored wind, storage, food and the array, left Lina asleep and saved at 06:40 on day three after two cold fronts. An in-place update loaded the same three people and time back onto the command map |
| Overhead rendering | At Medium with the whole map visible, a short sample on this tablet read about 23.8 fps. Two samples with high-altitude occlusion culling read 26.1 and 27.2 fps. The second cold front measured about 23.7 fps. Scene load varies, so these observations do not establish a sustained rate |

### HarmonyOS candidate

The compatible build uses the original 0.0.7 save slots. We followed the [OHUnrealEngine port workflow](../../harmony/Port.md) to prepare an unsigned release build and a separately signed local test build. Both contain byte-identical copies of the seven movie files, native game library and resource volume. The volume holds 7,366 entries, including 89 game sound assets. All 24 data-bearing loadable sections matched the compiled library after debug stripping. The release module requests no additional permissions.

The compatible package was installed in place on the same tablet. The operating system reported a later update time and the same original installation time. The device remained locked after the update. Loading an older manual save and checking the last two touch handoffs remain open. The observations below come from earlier isolated runs.

### Voyage on the tablet

We updated the 2800 × 1840 test tablet in place with isolated progress. The first four reels were ready. Reels five and six were still in production, so this run stopped at the final burn. All 24 data-bearing loadable sections matched after debug stripping. The packaged files of the first four reels matched the corresponding HD game reels byte for byte.

- A brief press stayed on the new voyage confirmation. A full hold started assembly, the boot sequence and projection. All three preflight readings responded. Assisted steering and ignition advanced to the stasis sequence.
- K-04 stopped and the lock opened. We selected the equatorial margin, committed the course and entered standby. After the watch handed control over, we switched to English. A wrong sector left progress at 0/4. Pressing 2, 3, 1 and 3 opened the radiation sequence. Control returned for the last burn. Its manual record appeared in the load panel.
- We compared the luminance of 6, 7, 8 and 8 captures respectively to the HD reels, excluding letterboxing, captions and controls. The closest matches occur in ascending order in each reel. This tests picture identity and order only.

### Map gestures

We returned to the day-three 06:40 save. At full zoom-out, the thermal bore pin had obscured part of “Weather mast” in English. All 17 site names were visible after the change. Selecting the mast and the bore opened their respective order panels. We also checked the overview and mast in large Chinese type, then restored Chinese with automatic sizing.

At Medium, with the simulation clock paused, each run sampled 299 presentation intervals. The English overview averaged 24.2, 26.0 and 25.4 fps before the change and 26.2, 24.4 and 24.3 fps after it. The 95th percentile ranged from 50.0 to 66.7 ms. These are short observations of the map. HarmonyOS plays film on a separate surface.

With the same save loaded, the nursery remained beside the order panel after three consecutive zooms and a clockwise twist of about 35°. Dragging left by 390 pixels moved its marker roughly 390 pixels to the left. Zooming back out preserved the manual pan. Tapping the district restored focus. The in-game clock stayed at 06:40.

### Overhead view and crew

These samples used the same device, Medium quality and the same day-three 06:40 save. The clock stayed paused while the camera showed the entire map. Each sample covers 299 presentation intervals. Average fps equals the interval count divided by elapsed seconds. Conditions such as gusts and device clocks can vary between builds.

| Build change | Three short samples, fps | 95th percentile frame interval, ms |
| --- | --- | --- |
| Filtered lighting across the southern fault | 21.3, 20.1, 20.6 | 83.3, 83.3, 83.3 |
| Grouped 218 pipe segments by their 16 routes | 25.2, 21.3, 22.6 | 66.7, 83.3, 83.3 |
| Added district visibility lists and shared boulder vertices | 25.1, 27.0, 25.4 | 66.7, 50.0, 66.7 |

Rocks and snow caps retain all 94,840 triangles at both ranges. The wide view uses 78,243 vertices instead of 284,520. The engine compared positions and UVs for every triangle corner and checked the collision flags. The close view keeps the original normals.

An earlier three-person meeting measured about 16.8 fps. After batching the suits and adding light reflected from the ice, two replay samples measured 34.0 and 32.4 fps. Lighting and simulation time differed, so these figures cannot establish a specific speedup. The early map and the day-three settlement are also reported separately.
