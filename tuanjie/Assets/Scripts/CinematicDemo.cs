using UnityEngine;
using UnityEngine.Rendering;

/// <summary>
/// 星际之旅 · 序章 —— Cocos 版 CinematicDemo 的团结引擎移植版。
/// 职责：
///   1) 五幕剧情演示（2070 年序章：地面护盾受击 → 紧急升空 → 近地轨道交火 → 母舰对决 → 超空间撤退）
///   2) 播放期间用 PerformanceProbe 实时跑分，结束后给出推荐画质档位
/// 流程：进入提示 → 剧情+测速（可跳过，但推荐精度下降）→ 结果面板
/// </summary>
public class CinematicDemo : MonoBehaviour
{
    private enum DemoState
    {
        Intro,
        Launching,
        Playing,
        Playable,      // 结算后交给玩家操控（新手教程由 PlayableSession 接管）
        SkipConfirm,
        Result,
    }

    // 幕边界（秒）：0-18-38-58-78-**92**。
    // 最后一幕的原定结尾是 96s，但敌方舰队在 88s 就撤完了 —— 后面 8 秒是对着空场的死时间。
    // 现在 92s 收尾：撤离演完 → 留一拍余韵 → 直接进结算面板（帧率曲线 + 档位 + 视角选择）。
    private static readonly float[] ActEnds = { 18f, 38f, 58f, 78f, 92f };
    private static readonly string[] ActTitles =
    {
        "序章 · 星际之旅",
        "Act Ⅱ · 紧急升空",
        "Act Ⅲ · 近地轨道",
        "Act Ⅳ · 母舰对决",
        "Act Ⅴ · 超空间",
    };

    private DemoState state = DemoState.Intro;
    private float autoStartAt = -1f;

    /// <summary>自动化（编辑器抓图）用：由 AutoShotRunner 直接置位，不依赖环境变量传递。</summary>
    public static bool AutoStartRequested;
    private PerformanceProbe probe;
    private float playT;
    private int act = 1;
    private bool skipped;
    private string subtitle = string.Empty;
    private string actTitle = string.Empty;
    private float actTitleUntil;

    private Transform cam;
    private Transform planet;
    private Transform carrier;
    private Transform frigateH;
    private Transform frigateE;
    private Transform motherH;
    private Transform motherE;
    private Transform gunFlash;

    private Vector3 camVelocity;      // SmoothDamp 用
    private Vector3 lookTarget;
    private float shieldPulse;
    private Material shieldMat;
    private Transform warpPortal;          // Act5 敌方超空间传送门
    private Material warpPortalMat;
    private bool warpPortalFailed;
    private PlayableSession session;       // 结算后交给玩家操控的会话
    private Texture2D curveTex;            // 结算面板的帧率曲线（烘焙一次）
    private bool curveBuilt;
    private bool autoPlayed;               // 自动抓图时是否已经自动进了玩家操控
    private bool skipFastForwarded;        // SOLAR_SKIPTO 快速通道是否已用过
    private Vector3 transitionFromPosition;    // 接第一幕的运镜起点（起飞结束时的机位）
    private Quaternion transitionFromRotation;
    private float actTransition;                // >0 表示正在做"起飞 → 第一幕"的机位收束
    private float actFade;                      // 溶解遮罩（1=全黑）
    private const float ActTransitionSeconds = 2.2f;
    private int curveMaxFps = 60;
    private float curveSpanSeconds = 60f;
    private Material gunMat;

    private Font font;
    private AutoQualityTuner tuner;
    private RenderTexture frozenFrame;
    private bool frozen;
    private Material atmosphereMaterial;

    // 字幕只作内部剧本参考，不给玩家展示（玩家侧靠画面与演出传达）
    private const bool ShowSubtitles = false;

    // 起飞演出（参考战地3 航母弹射：静止 → 暴力加速 → 视野炸开）
    private const float LaunchDuration = 7.5f;
    private const float CatapultReleaseAt = 2.8f;
    private float launchT;
    private float launchShakePhase;
    private float baseFov = 60f;
    private EnginePlume carrierPlume;
    private LaunchSequence launch;
    private GUIStyle bigStyle;
    private GUIStyle bodyStyle;
    private GUIStyle hudStyle;
    private GUIStyle subStyle;
    private GUIStyle buttonStyle;
    private GUIStyle smallStyle;

    private GUIStyle Big => bigStyle ??= MakeStyle(Mathf.Max(26, Screen.height / 26), TextAnchor.MiddleCenter,
        new Color(1f, 0.84f, 0.5f));

    private GUIStyle Body => bodyStyle ??= MakeStyle(Mathf.Max(15, Screen.height / 52), TextAnchor.MiddleCenter,
        new Color(0.92f, 0.94f, 0.98f));

    private GUIStyle Hud => hudStyle ??= MakeStyle(Mathf.Max(13, Screen.height / 62), TextAnchor.UpperLeft,
        new Color(1f, 0.86f, 0.55f));

    private GUIStyle Sub => subStyle ??= MakeStyle(Mathf.Max(18, Screen.height / 40), TextAnchor.LowerCenter,
        new Color(0.95f, 0.97f, 1f));

    private GUIStyle Btn => buttonStyle ??= MakeStyle(Mathf.Max(16, Screen.height / 48), TextAnchor.MiddleCenter,
        new Color(1f, 0.9f, 0.7f));

    private GUIStyle Small => smallStyle ??= MakeStyle(Mathf.Max(12, Screen.height / 72), TextAnchor.MiddleCenter,
        new Color(0.8f, 0.84f, 0.9f));

    private void Awake()
    {
        probe = new PerformanceProbe(8f);
        // 太空场景按横屏呈现
        Screen.orientation = ScreenOrientation.LandscapeLeft;
        // 帧率上限提到 144（设备支持就吃满，不支持就按设备刷新率跑）
        Application.targetFrameRate = 144;
        QualitySettings.vSyncCount = 0;

        cam = GameObject.Find("Main Camera")?.transform;
        planet = GameObject.Find("Planet")?.transform;
        carrier = GameObject.Find("carrier")?.transform;
        frigateH = GameObject.Find("frigate_h")?.transform;
        frigateE = GameObject.Find("frigate_e")?.transform;
        motherH = GameObject.Find("mothership_h")?.transform;
        motherE = GameObject.Find("mothership_e")?.transform;

        // 引擎尾焰：两层粒子，推力可调
        var gold = new Color(1f, 0.78f, 0.35f);
        var ember = new Color(0.95f, 0.52f, 0.22f);
        var cyan = new Color(0.45f, 0.82f, 1f);
        // 尾焰挂载整体包一层：任何一层出问题都不能连累 Awake（曾经崩过一次，导致整个 demo 半初始化）
        try
        {
            carrierPlume = AttachPlumes(carrier, 0.55f, gold, ember);
            AttachPlumes(motherH, 0.4f, gold, ember);
            AttachPlumes(frigateH, 0.32f, cyan, new Color(0.35f, 0.55f, 0.9f));
        }
        catch (System.Exception e)
        {
            Debug.LogError("[Cinematic] 尾焰挂载失败（已忽略，不影响其它功能）：" + e.Message);
        }

        font = Resources.Load<Font>("Fonts/simhei");
        // 顺序有讲究：先摆恒星（主光方向要和它一致），再挂地球 ——
        // EarthVisuals.Awake 会读取恒星位置来对齐平行光。
        SpaceVisuals.PlaceKeyStar();
        OrbitDebris.FixSunScale();   // 近地轨道：太阳是远处小亮盘，不是 60 米外的橙色大球
        SpaceVisuals.ApplyStarDots();

        // 地球升级：日面/夜灯/云层/大气壳（不动场景资产，全部运行时挂）
        if (planet != null && planet.GetComponent<EarthVisuals>() == null)
        {
            planet.gameObject.AddComponent<EarthVisuals>();
        }

        BuildShield();
        SpaceVisuals.SoftenPlanetShield();
        BuildGunFlash();
        ShowActTitle(ActTitles[0], 5f);

        // Per-feature quality calibration (runs during the CG)
        var volume = GameObject.Find("Global Volume")?.GetComponent<Volume>();
        var tunerGo = new GameObject("AutoQualityTuner");
        tuner = tunerGo.AddComponent<AutoQualityTuner>();
        tuner.Initialize(volume != null ? volume.profile : null, cam != null ? cam.GetComponent<Camera>() : null);
    }

    private GUIStyle MakeStyle(int size, TextAnchor anchor, Color color)
    {
        var style = new GUIStyle(GUI.skin.label)
        {
            fontSize = size,
            alignment = anchor,
            wordWrap = true,
            richText = false,
        };
        if (font != null)
        {
            style.font = font;
        }

        style.normal.textColor = color;
        return style;
    }

    // ------------------------------------------------------------------ 特效小件

    private void BuildShield()
    {
        if (planet == null)
        {
            return;
        }

        var go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
        go.name = "PlanetShield";
        Destroy(go.GetComponent<Collider>());
        go.transform.SetParent(planet, false);
        go.transform.localScale = Vector3.one * 1.14f;

        shieldMat = Transparent(Shader.Find("Universal Render Pipeline/Unlit"), "Shield_mat",
            new Color(0.45f, 0.78f, 1f, 0.10f));
        go.GetComponent<MeshRenderer>().sharedMaterial = shieldMat;
    }

    private void BuildGunFlash()
    {
        var go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
        go.name = "GunFlash";
        Destroy(go.GetComponent<Collider>());
        go.transform.localScale = Vector3.one * 3f;
        gunMat = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        gunMat.EnableKeyword("_EMISSION");
        gunMat.SetColor("_EmissionColor", new Color(1f, 0.95f, 0.8f) * 12f);
        gunMat.color = Color.white;
        go.GetComponent<MeshRenderer>().sharedMaterial = gunMat;
        go.SetActive(false);
        gunFlash = go.transform;
    }

    private static Material Transparent(Shader shader, string name, Color color)
    {
        var m = new Material(shader) { name = name };
        m.SetColor("_BaseColor", color);
        m.SetFloat("_Surface", 1f);
        m.SetFloat("_Blend", 0f);
        m.SetFloat("_AlphaClip", 0f);
        m.SetFloat("_SrcBlend", (float)UnityEngine.Rendering.BlendMode.SrcAlpha);
        m.SetFloat("_DstBlend", (float)UnityEngine.Rendering.BlendMode.OneMinusSrcAlpha);
        m.SetFloat("_ZWrite", 0f);
        m.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
        m.renderQueue = (int)UnityEngine.Rendering.RenderQueue.Transparent;
        return m;
    }

    // ------------------------------------------------------------------ 主循环

    private void Update()
    {
        var dt = Time.unscaledDeltaTime;

        // 自动化验证入口：AutoShotRunner（或环境变量 SOLAR_AUTOSTART=1）会跳过"点击开始体验"直接开演。
        // 用途：编辑器 Play 模式自动抓图（平板锁屏 / 无人操作时也能验证画面），不影响真机行为。
        if (autoStartAt < 0f)
        {
            autoStartAt = AutoStartRequested || System.Environment.GetEnvironmentVariable("SOLAR_AUTOSTART") == "1"
                ? Time.realtimeSinceStartup + 1.5f
                : float.MaxValue;
        }

        // 注意：SOLAR_SKIPTO 存在时不要走自动开演，否则 1.5s 后演出就开始了、来不及跳结尾。
        if (state == DemoState.Intro
            && string.IsNullOrEmpty(System.Environment.GetEnvironmentVariable("SOLAR_SKIPTO"))
            && Time.realtimeSinceStartup >= autoStartAt)
        {
            autoStartAt = float.MaxValue;
            BeginLaunch();
        }

        // 调试快速通道：SOLAR_SKIPTO=result 直接跳到结算面板（灌一段合成帧率数据）。
        // 目的：改结算面板/新手教程的排版时不用每次等 2 分钟演出。
        if (state == DemoState.Intro && !skipFastForwarded)
        {
            var skipTo = System.Environment.GetEnvironmentVariable("SOLAR_SKIPTO");
            if (skipTo == "result")
            {
                skipFastForwarded = true;
                probe.SeedDebugData();
                skipped = true;
                FinishToResult();
            }
        }

        // 自动抓图专用：结算面板一出现就按环境变量选好的视角进场，
        // 这样"结尾 → 结算 → 玩家操控/教程"整条链路可以被无人值守地抓下来。
        // SOLAR_AUTOPLAY=1 → 第一人称；=2 → 第三人称。
        if (state == DemoState.Result && !autoPlayed)
        {
            var want = System.Environment.GetEnvironmentVariable("SOLAR_AUTOPLAY");
            if (want == "1" || want == "2")
            {
                autoPlayed = true;
                EnterPlayable(want == "1" ? PlayableSession.ViewMode.FirstPerson : PlayableSession.ViewMode.ThirdPerson);
            }
        }

        // 只在"正式演出"期间采样：
        //   ① 校准窗口（人为放大负载）不计入玩家设备评分 —— 否则跑分被自己的测量污染
        //   ② 演出结束/画面冻结后停止采样 —— 否则平均帧会一直往下掉
        // 采样范围 = **整段演示**（起飞 + 五幕），只排除两种帧：
        //   ① 冻结后的静态面板帧（那时 3D 已经停了，算进去只会把平均帧率抬高）
        //   ② 画质校准的人为放大窗口（那是我们自己加的负载，不能算到设备头上）
        // 用户 2026-09-15 反馈"登机起飞也是 demo 的一部分，应该算进帧率采样"，这里从 Launching 就开始采。
        var sampling = state == DemoState.Launching || state == DemoState.Playing;
        if (sampling && !frozen && (tuner == null || !tuner.PhaseIsMeasuring))
        {
            probe.Update(dt);
        }

        if (state == DemoState.Playing)
        {
            playT += dt;
            AdvanceActs();
            UpdateSubtitles();
            UpdateActAnimation();
        }
        else
        {
            // 面板期间也保持轻微动感
            playT += dt * 0.15f;
        }

        if (state == DemoState.Launching)
        {
            // 升空演出由 LaunchSequence 自己驱动（它有自己的 Update）
            // 出大气前开始压黑：给"起飞 → 第一幕"留一个溶解，而不是硬切
            if (launch != null)
            {
                // 溶解只压最后 ~1 秒：前面 3 秒多的"拉出到第三人称"要看得见
                actFade = Mathf.Clamp01(Mathf.InverseLerp(0.968f, 1f, launch.Progress));
            }

            if (launch != null && launch.IsFinished)
            {
                StartDemo();   // 出大气 → 接五幕剧情
            }
        }
        else if (actFade > 0f)
        {
            // 第一幕开场：把溶解推回透明（1.1s），期间机位从起飞末帧平滑收束到第一幕机位
            actFade = Mathf.Max(0f, actFade - dt / 1.1f);
        }
        else if (state == DemoState.Playable)
        {
            // 玩家操控阶段：相机交给 PlayableSession 接管，CG 不再摆镜头
            if (session == null)
            {
                EndPlayable();
            }
        }
        else
        {
            UpdateCamera(dt);
        }

        tuner?.Tick(dt);

        // 把探针估出的面板台阶喂给校准器（探针在正式演出里长期采样，比校准自己的短窗口可靠）
        if (tuner != null && probe != null && probe.FrameCount >= 30)
        {
            tuner.SetPresentStepMs(probe.PresentStepMs);
        }

        if (shieldMat != null)
        {
            shieldPulse += dt;
            var k = state == DemoState.Playing && act == 1
                ? 0.5f + (Mathf.Sin(shieldPulse * 4f) * 0.5f + 0.5f) * 2.2f
                : 0.35f;
            shieldMat.SetColor("_BaseColor", new Color(0.45f, 0.78f, 1f, 0.06f + k * 0.05f));
        }
    }

    private void AdvanceActs()
    {
        while (act <= ActEnds.Length && playT > ActEnds[act - 1])
        {
            act++;
            if (act <= ActEnds.Length)
            {
                ShowActTitle(ActTitles[act - 1], 4f);
                if (act == 4)
                {
                    // 母舰主炮闪光
                    if (gunFlash != null && motherH != null)
                    {
                        gunFlash.position = motherH.position + Vector3.down * 1.5f;
                        gunFlash.gameObject.SetActive(true);
                        Invoke(nameof(HideGunFlash), 0.35f);
                    }
                }
            }
        }

        if (act > ActEnds.Length)
        {
            FinishToResult();
        }
    }

    private void HideGunFlash()
    {
        if (gunFlash != null)
        {
            gunFlash.gameObject.SetActive(false);
        }
    }

    /// <summary>
    /// 超空间传送门：一块朝向相机的加性面片，复用 EnergyRing（同心环 + HDR 颜色 → Bloom 出光）。
    /// 用程序化生成而不是做资产，原因是它只在最后一幕出现 10 秒，做贴图/模型不划算。
    /// </summary>
    private void EnsureWarpPortal()
    {
        if (warpPortal != null || warpPortalFailed)
        {
            return;
        }

        // 真机上 CreatePrimitive 可能因为引擎剥掉 MeshCollider 而抛异常 ——
        // 兜住它，最坏情况是"没有传送门"，不能让整幕动画停摆。
        try
        {
            BuildWarpPortal();
        }
        catch (System.Exception e)
        {
            Debug.LogWarning("[Warp] 传送门创建失败（忽略）：" + e.Message);
            warpPortal = null;
            warpPortalFailed = true;   // 只报一次，别每帧刷日志
        }
    }

    private void BuildWarpPortal()
    {
        var proto = Resources.Load<Material>("EnergyRing");
        var go = GameObject.CreatePrimitive(PrimitiveType.Quad);
        go.name = "WarpPortal";
        Destroy(go.GetComponent<Collider>());
        warpPortal = go.transform;

        if (proto != null)
        {
            warpPortalMat = new Material(proto) { name = "WarpPortal_mat" };
            // 敌方跃迁用紫青，和人类舰队的青白拉开区别
            warpPortalMat.SetColor("_Color", new Color(1.35f, 0.75f, 2.20f, 1f));
            warpPortalMat.SetFloat("_Inner", 0.35f);
            warpPortalMat.SetFloat("_RingWidth", 0.16f);
            warpPortalMat.SetFloat("_Intensity", 1.1f);
            go.GetComponent<MeshRenderer>().sharedMaterial = warpPortalMat;
        }

        var renderer = go.GetComponent<MeshRenderer>();
        renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        renderer.receiveShadows = false;
        go.SetActive(false);
    }

    private void UpdateSubtitles()
    {
        var t = playT;
        switch (act)
        {
            case 1:
                if (t < 5f) ShowSub("2070 · 地球 —— 行星护盾遭到不明舰队冲击");
                else if (t < 12f) ShowSub("警报：近地轨道出现未知舰影 · 全城进入战斗状态");
                else ShowSub("地球防卫军：所有单位就位，准备迎击！");
                break;
            case 2:
                if (t < 26f) ShowSub("护卫航母「曙光」紧急升空！");
                else if (t < 33f) ShowSub("穿过大气层 · 进入近地轨道");
                else ShowSub("舰队就位 —— 敌舰数量优势，全力迎击！");
                break;
            case 3:
                if (t < 46f) ShowSub("近地轨道交火 —— 人类护卫编队迎击");
                else ShowSub("敌舰攻势凶猛，但人类科技爆炸期已缩小差距");
                break;
            case 4:
                if (t < 64f) ShowSub("人类母舰「方舟」主炮充能 —— 齐射！");
                else if (t < 72f) ShowSub("敌方母舰中弹 —— 装甲瓦解");
                else ShowSub("敌方母舰被击沉！");
                break;
            default:
                if (t < 86f) ShowSub("敌方开启超空间传送 —— 撤离战场");
                else ShowSub("警报解除……但这只是开始");
                break;
        }
    }

    private void ShowSub(string text)
    {
        subtitle = text;
    }

    private void ShowActTitle(string text, float seconds)
    {
        actTitle = text;
        actTitleUntil = Time.unscaledTime + seconds;
    }

    // ------------------------------------------------------------------ 演出

    private void UpdateActAnimation()
    {
        var t = playT;

        // Act2：航母从地面升到轨道层
        if (carrier != null && t >= 18f)
        {
            var k = Mathf.InverseLerp(18f, 36f, t);
            var baseY = Mathf.Lerp(2f, 52f, k);
            carrier.position = new Vector3(carrier.position.x, baseY, carrier.position.z);
        }

        // Act3：两军靠近
        if (t >= 38f)
        {
            var k = Mathf.InverseLerp(38f, 56f, t);
            if (frigateH != null)
            {
                frigateH.position = Vector3.Lerp(new Vector3(-15f, 34f, -10f), new Vector3(-6f, 40f, -22f), k);
            }

            if (frigateE != null)
            {
                frigateE.position = Vector3.Lerp(new Vector3(-6f, 46f, -34f), new Vector3(0f, 42f, -26f), k);
            }
        }

        // Act4：母舰对决
        if (t >= 58f)
        {
            var k = Mathf.InverseLerp(58f, 78f, t);
            if (motherH != null)
            {
                motherH.position = Vector3.Lerp(new Vector3(26f, 38f, -14f), new Vector3(14f, 40f, -26f), k);
            }

            if (motherE != null)
            {
                motherE.position = Vector3.Lerp(new Vector3(7f, 44f, -46f), new Vector3(4f, 42f, -40f), k);
                var sc = Mathf.Lerp(0.2f, 0.17f, Mathf.InverseLerp(64f, 78f, t));
                motherE.localScale = Vector3.one * sc;
            }
        }

        // Act5：敌方残舰超空间撤离 —— 主角**看着**敌舰跳走（本 demo 的收尾镜头）
        //
        // 时间轴（幕内秒）：
        //   78-81s  传送门在敌方母舰位置张开（光环从 0 扩散 + 越转越快）
        //   81-86s  残舰逐个被吸进去（缩小 + 朝向门心滑入）
        //   86-88s  跃迁闪光 → 门塌缩消失，只剩空场（留一拍给玩家反应）
        //   88-92s  主角侧的最后一句台词 → 92s 收尾进结算面板
        if (t >= 78f)
        {
            EnsureWarpPortal();

            var openK = Mathf.InverseLerp(78f, 81f, t);      // 门张开
            var jumpK = Mathf.InverseLerp(81f, 86f, t);      // 舰体被吸走
            var flashK = Mathf.InverseLerp(86f, 88f, t);     // 闪光 + 塌缩

            if (warpPortal != null && motherE != null)
            {
                if (!warpPortal.gameObject.activeSelf && t < 88f)
                {
                    warpPortal.gameObject.SetActive(true);
                }

                // 门心 = 敌方母舰位置（母舰还要再往门里滑一点，所以用一个固定锚点）
                warpPortal.position = motherE.position;
                warpPortal.localScale = Vector3.one * Mathf.Lerp(0f, 46f, Mathf.SmoothStep(0f, 1f, openK))
                                        * (1f + flashK * 0.9f);
                warpPortal.Rotate(Vector3.forward, (40f + 260f * openK) * Time.unscaledDeltaTime, Space.Self);

                if (warpPortalMat != null)
                {
                    // 开门：环往外推；跃迁：亮度爆一下再塌
                    warpPortalMat.SetFloat("_Pulse", Mathf.Repeat(openK * 2.2f + t * 0.5f, 1f));
                    warpPortalMat.SetFloat("_RingWidth", Mathf.Lerp(0.16f, 0.05f, openK));
                    var i = Mathf.Lerp(1.1f, 2.6f, openK) * (1f - flashK);
                    if (t > 86f && t < 86.35f)
                    {
                        i += 6f;   // 跃迁闪
                    }

                    warpPortalMat.SetFloat("_Intensity", Mathf.Max(0f, i));
                }

                if (t >= 88f)
                {
                    warpPortal.gameObject.SetActive(flashK < 1f && t < 88.6f);
                }
            }

            if (motherE != null)
            {
                // 先滑向门心（位置一点点往相机反方向沉），再缩到看不见
                var sink = Mathf.Lerp(0f, 6f, jumpK);
                motherE.localScale = Vector3.one * Mathf.Lerp(0.17f, 0.0008f, jumpK);
                motherE.Rotate(Vector3.up, (120f + 400f * jumpK) * Time.unscaledDeltaTime);
                motherE.position = motherE.position + Vector3.back * (sink * Time.unscaledDeltaTime * 0.15f);
            }

            if (frigateE != null)
            {
                // 护卫舰晚 1.5 秒跟走，读作"编队撤离"而不是同时消失
                var fk = Mathf.InverseLerp(82.5f, 87f, t);
                frigateE.localScale = Vector3.one * Mathf.Lerp(0.4f, 0.0008f, fk);
            }
        }
    }

    private void UpdateCamera(float dt)
    {
        if (cam == null)
        {
            return;
        }

        var target = cam.position;
        var look = lookTarget == Vector3.zero ? Vector3.zero : lookTarget;
        var sceneT = playT;

        switch (act)
        {
            case 1: // 地面低空：贴近行星表面，看向天空
                // 站位要离开行星环（外径 11.5），否则环会糊满整个画面
                target = new Vector3(Mathf.Sin(sceneT * 0.05f) * 8f, 9f, -46f);
                look = new Vector3(0f, 6f, 0f);
                break;
            case 2:
                if (carrier != null)
                {
                    // 追尾视角要留出机位距离，否则航母会糊满整个屏幕
                    target = carrier.position + new Vector3(-16f, 7f, -26f);
                    look = carrier.position;
                }

                break;
            case 3:
            {
                var a = sceneT * 0.09f;
                var center = new Vector3(-3f, 41f, -18f);
                target = center + new Vector3(Mathf.Cos(a) * 52f, 12f, Mathf.Sin(a) * 52f);
                look = center;
                break;
            }

            case 4:
                if (motherE != null && motherH != null)
                {
                    target = Vector3.Lerp(motherH.position, motherE.position, 0.35f) + new Vector3(-22f, 14f, -30f);
                    look = motherE.position;
                }

                break;
            default:
                if (motherE != null)
                {
                    target = motherE.position + new Vector3(-48f, 18f, -56f);
                    look = motherE.position;
                }

                break;
        }

        cam.position = Vector3.SmoothDamp(cam.position, target, ref camVelocity, 0.35f);
        var desired = Quaternion.LookRotation((look - cam.position).normalized, Vector3.up);
        cam.rotation = Quaternion.Slerp(cam.rotation, desired, 1f - Mathf.Exp(-4f * dt));
        lookTarget = look;

        // 第一幕开场：从"起飞结束时的追机机位"平滑收束到第一幕机位（配合 actFade 溶解）。
        // 这一段让"飞船冲进轨道 → 切到序章场景"读起来是一个运镜，而不是硬切。
        if (actTransition > 0f && act == 1)
        {
            actTransition = Mathf.Max(0f, actTransition - dt);
            var k = Mathf.SmoothStep(0f, 1f, 1f - actTransition / ActTransitionSeconds);
            cam.position = Vector3.Lerp(transitionFromPosition, cam.position, k);
            cam.rotation = Quaternion.Slerp(transitionFromRotation, cam.rotation, k);
        }
    }

    // ------------------------------------------------------------------ 流程

    /// <summary>进入起飞演出（Intro → Launching）。</summary>
    private void BeginLaunch()
    {
        var camera = cam != null ? cam.GetComponent<Camera>() : null;
        if (camera != null)
        {
            baseFov = camera.fieldOfView;
        }

        launchT = 0f;
        probe = new PerformanceProbe(8f);
        state = DemoState.Launching;
        ShowActTitle("序章 · 起飞", 3f);

        // 起飞演出 2.0：从星球地表升到太空（自建地表场景，结束后切回太空）
        if (launch == null)
        {
            var go = new GameObject("LaunchSequence");
            launch = go.AddComponent<LaunchSequence>();
        }

        launch.Begin(cam != null ? cam.GetComponent<Camera>() : null);
    }

    private void StartDemo()
    {
        state = DemoState.Playing;
        skipped = false;
        act = 1;
        playT = 0f;
        // ⚠️ 这里**不再重置探针**：起飞段已经是 demo 的一部分，得和五幕一起统计。
        // （探针本身是在 BeginLaunch 里新建的，App 启动/加载阶段的卡顿不会进来。）
        // 同时记下起飞结束时的机位，用于"接第一幕"的运镜过渡。
        transitionFromPosition = cam != null ? cam.position : Vector3.zero;
        transitionFromRotation = cam != null ? cam.rotation : Quaternion.identity;
        actTransition = ActTransitionSeconds;
        ShowActTitle(ActTitles[0], 5f);

        // 校准已经在起飞段跑"逐项成本"；这里只是告诉它：正式演出开始了 →
        // 该做"真实基线 + 复核"了（这两步各 1 秒，期间暂停跑分采样，口径和玩家体验一致）。
        tuner?.OnSteadyPlaybackStart();
    }

    // ------------------------------------------------------------------ 起飞演出

    /// <summary>
    /// 起飞演出（"推背感"的四个叠加手段）：
    ///   1) FOV 轰开：弹射瞬间 60° → 84° 再回落（比位移更直接的加速感）
    ///   2) 相机弹簧滞后：加速时被甩在后头再追上（身体被座椅推着走）
    ///   3) 抖动曲线：起转低频微振 → 弹射瞬间爆一下 → 指数衰减
    ///   4) 座舱视角：贴着舰体尾部，前 2.8 秒是"憋推力"的静止感
    /// </summary>
    /// <summary>按舰体里的 nozzle_XX 锚点挂尾焰；没有锚点（老模型）就退回舰体中心。</summary>
    private static EnginePlume AttachPlumes(Transform ship, float scale, Color core, Color smoke)
    {
        if (ship == null)
        {
            return null;
        }

        var anchors = EnginePlume.FindNozzleAnchors(ship);
        if (anchors.Count == 0)
        {
            return EnginePlume.Attach(ship.gameObject, scale * 1.6f, core, smoke);
        }

        EnginePlume first = null;
        foreach (var localPos in anchors)
        {
            var plume = EnginePlume.AttachAt(ship, localPos, scale, core, smoke);
            if (first == null)
            {
                first = plume;
            }
        }

        return first;
    }

    private void UpdateLaunch(float dt)
    {
        launchT += dt;

        var camera = cam != null ? cam.GetComponent<Camera>() : null;
        if (camera == null || carrier == null)
        {
            state = DemoState.Playing;
            return;
        }

        var released = launchT > CatapultReleaseAt;
        var sinceRelease = launchT - CatapultReleaseAt;

        // ---- 位置：弹射前贴尾静止，弹射后被甩开（弹簧阻尼）----
        var shipPos = carrier.position;
        // 起飞机位：必须留出足够距离，否则尾焰（和舰体）会糊满画面
        var behind = new Vector3(-9f, 5.5f, -46f);
        var accel = released ? 1f - Mathf.Exp(-sinceRelease * 5.5f) : 0f;
        var target = shipPos + behind * (1f - accel * 0.78f);

        var smooth = released ? 0.09f : 0.35f;
        cam.position = Vector3.SmoothDamp(cam.position, target, ref camVelocity, smooth);

        // 看向前方（弹射后抬头，像离舰后拉起）
        var lookAhead = released ? 12f + sinceRelease * 4f : 3f;
        var look = shipPos + new Vector3(0f, 1.2f + (released ? sinceRelease * 1.6f : 0f), lookAhead);
        var desired = Quaternion.LookRotation((look - cam.position).normalized, Vector3.up);
        cam.rotation = Quaternion.Slerp(cam.rotation, desired, 1f - Mathf.Exp(-7f * dt));

        // ---- FOV 轰炸 ----
        float targetFov;
        if (!released)
        {
            targetFov = baseFov - 2f;                 // 起转时视野略微收窄 = 憋推力
        }
        else if (sinceRelease < 0.35f)
        {
            targetFov = baseFov + 24f;                // 弹射瞬间轰开
        }
        else
        {
            targetFov = baseFov + 24f * Mathf.Exp(-(sinceRelease - 0.35f) * 0.85f) - 4f;
        }

        camera.fieldOfView = Mathf.Lerp(camera.fieldOfView, targetFov, 1f - Mathf.Exp(-16f * dt));

        // 尾焰推力：憋推力(0.15→0.55) → 弹射瞬间拉满 → 稳定在 0.8
        if (carrierPlume != null)
        {
            carrierPlume.Thrust = released
                ? Mathf.Lerp(0.65f, 1f, Mathf.Clamp01(sinceRelease / 0.4f)) * Mathf.Lerp(1f, 0.82f, Mathf.Clamp01(sinceRelease / 4f))
                : Mathf.Lerp(0.15f, 0.55f, Mathf.Clamp01(launchT / CatapultReleaseAt));
        }

        // ---- 抖动 ----
        var amplitude = released
            ? 0.85f * Mathf.Exp(-sinceRelease * 1.9f) + 0.05f
            : 0.03f + launchT * 0.022f;
        launchShakePhase += dt * (released ? 26f : 7f);
        var shake = new Vector3(
            Mathf.PerlinNoise(launchShakePhase, 0.37f) - 0.5f,
            Mathf.PerlinNoise(0.71f, launchShakePhase) - 0.5f,
            0f) * amplitude;
        cam.position += cam.TransformDirection(shake * 0.6f);

        if (launchT >= LaunchDuration)
        {
            camera.fieldOfView = baseFov;
            StartDemo();   // 起飞结束 → 接五幕剧情
        }
    }

    private void FinishToResult()
    {
        state = DemoState.Result;
        subtitle = string.Empty;
        curveBuilt = false;   // 下一轮结算重新烘焙帧率曲线
        FreezeScene();
    }

    /// <summary>
    /// CG 结束 → 冻结画面、停止 3D 渲染。
    /// 结果面板是静态 UI，没必要继续满帧渲 3D：把最后一帧抓进 RenderTexture，
    /// 关掉相机对 3D 层的渲染 + 关掉大气 pass + 把帧率降到 10，
    /// 背后用抓下来的那张图当背景 —— 观感不变，功耗和发热大幅下降。
    /// </summary>
    private void FreezeScene()
    {
        if (frozen || cam == null)
        {
            return;
        }

        var camera = cam.GetComponent<Camera>();
        if (camera == null)
        {
            return;
        }

        // 1) 抓最后一帧（半分辨率够用，省显存）
        var w = Mathf.Max(320, Screen.width / 2);
        var h = Mathf.Max(180, Screen.height / 2);
        frozenFrame = new RenderTexture(w, h, 0) { name = "FrozenFrame" };
        var prevTarget = camera.targetTexture;
        camera.targetTexture = frozenFrame;
        camera.Render();
        camera.targetTexture = prevTarget;

        // 2) 停掉 3D 渲染
        camera.cullingMask = 0;
        camera.clearFlags = CameraClearFlags.SolidColor;
        camera.backgroundColor = Color.black;
        if (atmosphereMaterial == null)
        {
            atmosphereMaterial = Resources.Load<Material>("VolumetricFog");
        }

        if (atmosphereMaterial != null)
        {
            atmosphereMaterial.SetFloat("_Density", 0f);   // 大气 pass 直接早退
        }

        // 3) 降帧：UI 不需要 60/144
        QualitySettings.vSyncCount = 0;
        Application.targetFrameRate = 10;
        frozen = true;
        Debug.Log("[Cinematic] CG 结束 → 已冻结画面并停止 3D 渲染（targetFrameRate=10）");
    }

    private void UnfreezeScene()
    {
        if (!frozen)
        {
            return;
        }

        var camera = cam != null ? cam.GetComponent<Camera>() : null;
        if (camera != null)
        {
            camera.cullingMask = ~0;
            camera.clearFlags = CameraClearFlags.SolidColor;
        }

        if (atmosphereMaterial != null)
        {
            atmosphereMaterial.SetFloat("_Density", 0.55f);
        }

        if (frozenFrame != null)
        {
            frozenFrame.Release();
            Destroy(frozenFrame);
            frozenFrame = null;
        }

        Application.targetFrameRate = 144;
        frozen = false;
    }

    // ------------------------------------------------------------------ GUI

    private void OnGUI()
    {
        // 冻结状态下用抓下来的那张图当背景（3D 已经不再渲染）
        if (frozen && frozenFrame != null)
        {
            GUI.DrawTexture(new Rect(0f, 0f, Screen.width, Screen.height), frozenFrame, ScaleMode.ScaleAndCrop);
        }

        DrawHud();

        if (ShowSubtitles && !string.IsNullOrEmpty(subtitle) && state == DemoState.Playing)
        {
            var rect = new Rect(Screen.width * 0.08f, Screen.height * 0.74f, Screen.width * 0.84f, Screen.height * 0.16f);
            ShadowedLabel(rect, subtitle, Sub);
        }

        if (tuner != null && tuner.PhaseIsMeasuring && state == DemoState.Playing)
        {
            var tunerRect = new Rect(0f, Screen.height * 0.05f, Screen.width, Screen.height * 0.06f);
            ShadowedLabel(tunerRect, "画质校准中 · " + tuner.ProgressText, Small);
        }

        if (!string.IsNullOrEmpty(actTitle) && Time.unscaledTime < actTitleUntil)
        {
            var rect = new Rect(0f, Screen.height * 0.16f, Screen.width, Screen.height * 0.12f);
            ShadowedLabel(rect, actTitle, Big);
        }

        switch (state)
        {
            case DemoState.Intro:
                DrawIntro();
                break;
            case DemoState.Playing:
                DrawSkipButton();
                break;
            case DemoState.SkipConfirm:
                DrawSkipConfirm();
                break;
            case DemoState.Result:
                DrawResult();
                break;
            case DemoState.Playable:
                DrawPlayableBar();   // 玩家操控阶段：CG 面板全部收掉，只留一条"返回结算"
                break;
        }

        // 溶解遮罩：起飞 → 第一幕之间压黑一下（必须最后画，才能盖住上面所有面板）
        if (actFade > 0.001f)
        {
            var prevColor = GUI.color;
            GUI.color = new Color(0f, 0f, 0f, Mathf.Clamp01(actFade));
            GUI.DrawTexture(new Rect(0f, 0f, Screen.width, Screen.height), Texture2D.whiteTexture);
            GUI.color = prevColor;
        }
    }

    /// <summary>玩家操控阶段，CG 侧只保留一个返回口（教程 UI 由 PlayableSession 自己画）。</summary>
    private void DrawPlayableBar()
    {
        var w = Mathf.Max(190f, Screen.width * 0.075f);
        if (GUI.Button(new Rect(Screen.width - w - 36f, 30f, w, 52f), "回到结算", Btn))
        {
            EndPlayable();
        }
    }

    /// <summary>把控制权交给玩家：切到可飞行状态 + 新手教程。</summary>
    private void EnterPlayable(PlayableSession.ViewMode mode)
    {
        UnfreezeScene();
        if (session == null)
        {
            var go = new GameObject("PlayableSession");
            session = go.AddComponent<PlayableSession>();
        }

        session.Begin(cam != null ? cam.GetComponent<Camera>() : null, mode, cam);
        state = DemoState.Playable;
        subtitle = string.Empty;
    }

    private void EndPlayable()
    {
        if (session != null)
        {
            session.Stop();
            Destroy(session.gameObject);
            session = null;
        }

        state = DemoState.Result;
        FreezeScene();
    }

    private void DrawIntro()
    {
        var panel = PanelRect(0.62f, 0.5f);
        GUI.Box(panel, GUIContent.none);
        Label(new Rect(panel.x, panel.y + panel.height * 0.10f, panel.width, panel.height * 0.18f), "星际之旅 · 序章", Big);
        Label(new Rect(panel.x, panel.y + panel.height * 0.34f, panel.width, panel.height * 0.2f),
            "本序章兼具性能测试：实时测帧率，\n结束后给出推荐画质档位。", Body);
        Label(new Rect(panel.x, panel.y + panel.height * 0.56f, panel.width, panel.height * 0.2f),
            "完整观看推荐最准，跳过仅供参考。", Body);

        if (GUI.Button(new Rect(panel.center.x - 130f, panel.y + panel.height * 0.80f, 260f, 52f), "点击开始体验", Btn))
        {
            BeginLaunch();     // 先起飞演出，结束后自动接五幕剧情

            // 抓图/调试时可以跳过画质校准：校准会人为放大渲染负载，
            // 在编辑器里能把帧率压到个位数，导致演出时间轴被 maximumDeltaTime 拖慢、
            // 抓到的画面时间对不上（排查"拉出运镜/溶解"这类时间相关问题时会误导）。
            if (System.Environment.GetEnvironmentVariable("SOLAR_NO_TUNER") != "1")
            {
                tuner?.Begin();
            }
        }
    }

    private void DrawSkipButton()
    {
        var w = Mathf.Max(240f, Screen.width * 0.09f);
        if (GUI.Button(new Rect(Screen.width - w - 36f, Screen.height - 104f, w, 58f), "跳过当前幕", Btn))
        {
            state = DemoState.SkipConfirm;
        }
    }

    private void DrawSkipConfirm()
    {
        var panel = PanelRect(0.5f, 0.42f);
        GUI.Box(panel, GUIContent.none);
        Label(new Rect(panel.x, panel.y + panel.height * 0.12f, panel.width, panel.height * 0.2f), "跳过序章？", Big);
        Label(new Rect(panel.x, panel.y + panel.height * 0.38f, panel.width, panel.height * 0.24f),
            "跳过将无法获得准确推荐画质，\n已测得数据仅作参考。", Body);

        if (GUI.Button(new Rect(panel.x + panel.width * 0.12f, panel.y + panel.height * 0.72f, 200f, 48f), "继续观看", Btn))
        {
            state = DemoState.Playing;
        }

        if (GUI.Button(new Rect(panel.x + panel.width * 0.56f, panel.y + panel.height * 0.72f, 200f, 48f), "仍然跳过", Btn))
        {
            skipped = true;
            FinishToResult();
        }
    }

    /// <summary>
    /// 结算面板 v2：帧率曲线 + 平均值 + 各档位对帧数的影响 + 推荐档位 + 视角选择。
    ///
    /// 三段内容各自回答一个问题：
    ///   ① 曲线 —— 整段演出里帧率怎么波动（平均值会骗人，卡顿都藏在曲线的坑里）
    ///   ② 档位表 —— 换成低/中/高/极致分别能跑多少帧（用逐项实测成本推算，不是查表）
    ///   ③ 视角 —— 玩家选第一人称还是第三人称，然后直接进新手教程
    /// </summary>
    private void DrawResult()
    {
        var r = probe.Evaluate();
        var completeText = skipped ? "未完整观看 · 推荐仅供参考" : "完整观看 · 推荐可信";
        var panel = PanelRect(0.90f, 0.88f);
        GUI.Box(panel, GUIContent.none);

        Label(new Rect(panel.x, panel.y + panel.height * 0.035f, panel.width, panel.height * 0.09f),
            "序章完成 · 性能结算", Big);
        Label(new Rect(panel.x, panel.y + panel.height * 0.125f, panel.width, panel.height * 0.055f),
            $"平均 {r.avgFps} FPS · 最低 {r.minFps} FPS · 稳定率 {r.stability}%　|　" +
            $"1% Low {r.low1Fps} · 0.1% Low {r.low01Fps} FPS　|　" +
            $"帧时间 {r.avgFrameMs:F1} ms（面板台阶 {probe.PresentStepMs:F1} ms · 净 {probe.NetFrameMs:F1} ms）　|　" +
            $"面板 ≈{probe.PanelHz} Hz · 采样 {r.frameCount} 帧（{completeText}）", Body);

        // ---- 左：帧率曲线 ----
        var leftW = panel.width * 0.56f;
        DrawFpsCurve(new Rect(panel.x + panel.width * 0.03f, panel.y + panel.height * 0.21f,
            leftW, panel.height * 0.50f));

        // ---- 右：档位对照 + 推荐 ----
        var rightX = panel.x + panel.width * 0.63f;
        var rightW = panel.width * 0.34f;
        Label(new Rect(rightX, panel.y + panel.height * 0.20f, rightW, panel.height * 0.05f),
            "各画质档位对帧数的影响", Body);
        DrawTierTable(new Rect(rightX, panel.y + panel.height * 0.26f, rightW, panel.height * 0.34f));

        var advice = tuner != null && tuner.IsDone
            ? $"推荐：{PerformanceProbe.TierName((QualityTier)Mathf.Clamp(tuner.RecommendedTier(), 0, 3))}档\n" +
              $"生效配置：{tuner.Report}"
            : PerformanceProbe.TierAdvice(r.tier);
        Label(new Rect(rightX, panel.y + panel.height * 0.625f, rightW, panel.height * 0.16f), advice, Small);

        // ---- 底：视角选择（主操作）+ 次要操作 ----
        Label(new Rect(panel.x + panel.width * 0.04f, panel.y + panel.height * 0.80f,
            panel.width * 0.55f, panel.height * 0.06f), "选择视角，开始新手教程", Body);

        // ⚠️ 按钮宽度必须跟着**字号**走：字号是按屏高算的（设备上 38px），
        // 写死 280px 会让「第一人称 · 座舱视角」折成两行（编辑器截图里抓到过）。
        var bw = Mathf.Clamp(panel.width * 0.22f, Btn.fontSize * 9.5f, panel.width * 0.26f);
        var by = panel.y + panel.height * 0.855f;
        var bh = Mathf.Max(48f, panel.height * 0.075f);
        if (GUI.Button(new Rect(panel.x + panel.width * 0.04f, by, bw, bh), "第一人称 · 座舱视角", Btn))
        {
            EnterPlayable(PlayableSession.ViewMode.FirstPerson);
        }

        if (GUI.Button(new Rect(panel.x + panel.width * 0.04f + bw + 18f, by, bw, bh), "第三人称 · 跟随视角", Btn))
        {
            EnterPlayable(PlayableSession.ViewMode.ThirdPerson);
        }

        if (GUI.Button(new Rect(panel.x + panel.width * 0.70f, by, bw * 0.72f, bh), "重新测试", Btn))
        {
            probe = new PerformanceProbe(8f);
            curveBuilt = false;
            UnfreezeScene();
            state = DemoState.Intro;
            act = 1;
            playT = 0f;
            subtitle = string.Empty;
            ShowActTitle(ActTitles[0], 5f);
        }

        if (GUI.Button(new Rect(panel.x + panel.width * 0.70f + bw * 0.78f, by, bw * 0.72f, bh), "自由观看结局", Btn))
        {
            UnfreezeScene();
            state = DemoState.Playing;
            subtitle = string.Empty;
            act = 5;
            playT = 80f;
        }
    }

    /// <summary>
    /// 帧率曲线：横轴时间、纵轴 FPS；另外画两条参考线（平均=黄、最低=红）。
    /// 曲线烘焙成一张贴图（不是每帧重算），因为面板本身是静态的。
    /// </summary>
    private void DrawFpsCurve(Rect area)
    {
        BuildCurveTexture();
        if (curveTex != null)
        {
            GUI.DrawTexture(area, curveTex, ScaleMode.StretchToFill, false);
        }

        var ri = probe.Evaluate();
        Label(new Rect(area.x, area.y + area.height + 4f, area.width, area.height * 0.16f),
            $"帧率曲线（每格 {curveSpanSeconds / 5f:F0}s）　平均 {ri.avgFps} FPS（黄线）　最低 {ri.minFps} FPS（红线）　纵轴上限 {curveMaxFps} FPS",
            Small);
    }

    private void BuildCurveTexture()
    {
        if (curveBuilt && curveTex != null)
        {
            return;
        }

        const int w = 512;
        const int h = 200;
        if (curveTex == null)
        {
            curveTex = new Texture2D(w, h, TextureFormat.RGBA32, false)
            {
                name = "FpsCurveTex",
                filterMode = FilterMode.Bilinear,
                wrapMode = TextureWrapMode.Clamp,
            };
        }

        var samples = probe.FpsCurve(w);
        curveSpanSeconds = Mathf.Max(1f, probe.FpsSamples.Count);

        // 纵轴上限：向上取到 15 的倍数，至少 60、最多 144
        var peak = 30f;
        foreach (var s in samples)
        {
            if (s > peak)
            {
                peak = s;
            }
        }

        curveMaxFps = Mathf.Clamp(Mathf.CeilToInt(peak / 15f) * 15, 60, 144);

        var pixels = new Color32[w * h];
        var bg = new Color32(10, 16, 24, 240);
        for (var i = 0; i < pixels.Length; i++)
        {
            pixels[i] = bg;
        }

        // ⚠️ 行序：Texture2D 的**第 0 行在底部**（Unity 纹理原点在左下），
        // 所以"高帧率"要映射到**大**行号。上一版写成 `h-1-y` 倒了一次，
        // 结果曲线整体上下翻转、掉帧被画成尖峰（真机截图里能看出来）。
        // 横向网格（每 15 FPS 一条）
        var grid = new Color32(38, 54, 70, 255);
        for (var fps = 15; fps < curveMaxFps; fps += 15)
        {
            var y = Mathf.Clamp(Mathf.RoundToInt(fps / (float)curveMaxFps * (h - 1)), 0, h - 1);
            for (var x = 0; x < w; x++)
            {
                pixels[y * w + x] = grid;
            }
        }

        // 曲线本体：把每个采样点连起来（相邻两点之间线性填）
        var line = new Color32(120, 230, 255, 255);
        var prevY = -1;
        for (var x = 0; x < w; x++)
        {
            var v = Mathf.Clamp(samples[x], 0f, curveMaxFps);
            var y = Mathf.RoundToInt(v / curveMaxFps * (h - 1));
            if (prevY < 0)
            {
                prevY = y;
            }

            var from = Mathf.Min(prevY, y);
            var to = Mathf.Max(prevY, y);
            for (var yy = from; yy <= to; yy++)
            {
                pixels[yy * w + x] = line;
            }

            prevY = y;
        }

        // 平均线（黄）与最低线（红）
        var ri = probe.Evaluate();
        DrawCurveLine(pixels, w, h, ri.avgFps, new Color32(255, 214, 110, 255));
        DrawCurveLine(pixels, w, h, ri.minFps, new Color32(255, 110, 110, 255));

        curveTex.SetPixels32(pixels);
        curveTex.Apply(false, false);
        curveBuilt = true;
    }

    private void DrawCurveLine(Color32[] pixels, int w, int h, float fps, Color32 color)
    {
        var y = Mathf.Clamp(Mathf.RoundToInt(Mathf.Clamp(fps, 0f, curveMaxFps) / curveMaxFps * (h - 1)), 0, h - 1);
        for (var x = 0; x < w; x++)
        {
            // 虚线，避免和曲线糊在一起
            if ((x / 6) % 2 == 0)
            {
                pixels[y * w + x] = color;
            }
        }
    }

    /// <summary>
    /// 档位对照表：四行（极致/高/中/低），每行给出预测帧数与一条横条。
    /// 预测用的是**逐项实测成本**（UncappedMs 减去该档省下的毫秒），不是预设查表值。
    /// </summary>
    private void DrawTierTable(Rect area)
    {
        if (tuner == null || !tuner.HasCostData)
        {
            Label(area, "画质校准数据不足（跳过观看时常见）\n下面用的是跑分档位建议。", Small);
            return;
        }

        var recommended = tuner.RecommendedTier();
        var rows = 4;
        var rowH = area.height / rows;
        var maxFps = Mathf.Max(30, tuner.PredictedFpsForTier(0));

        for (var i = 0; i < rows; i++)
        {
            var y = area.y + i * rowH;
            var fps = tuner.PredictedFpsForTier(i);
            var ms = tuner.PredictedMsForTier(i);
            var isRec = i == recommended;
            var name = PerformanceProbe.TierName((QualityTier)Mathf.Clamp(i, 0, 3));

            if (isRec)
            {
                var hl = new Rect(area.x - 6f, y, area.width + 12f, rowH - 4f);
                GUI.Box(hl, GUIContent.none);
            }

            Label(new Rect(area.x, y, area.width * 0.22f, rowH),
                isRec ? $"▶ {name}" : $"　{name}", Small);
            Label(new Rect(area.x + area.width * 0.20f, y, area.width * 0.22f, rowH),
                $"{fps} FPS", Body);
            Label(new Rect(area.x + area.width * 0.40f, y, area.width * 0.60f, rowH),
                $"{ms:F1} ms" + (isRec ? " · 推荐" : string.Empty), Small);

            // 横条：长度 = 该项帧数 / 最高档帧数
            var bar = new Rect(area.x + area.width * 0.42f, y + rowH * 0.58f,
                area.width * 0.56f * Mathf.Clamp01(fps / (float)maxFps), Mathf.Max(6f, rowH * 0.16f));
            GUI.color = isRec ? new Color(0.55f, 0.95f, 1f) : new Color(0.45f, 0.62f, 0.75f);
            GUI.DrawTexture(bar, Texture2D.whiteTexture);
            GUI.color = Color.white;
        }
    }

    private void DrawResultLegacy()
    {
        var r = probe.Evaluate();
        var completeText = skipped ? "未完整观看 · 推荐仅供参考" : "完整观看 · 推荐可信";

        var panel = PanelRect(0.72f, 0.70f);
        GUI.Box(panel, GUIContent.none);
        Label(new Rect(panel.x, panel.y + panel.height * 0.07f, panel.width, panel.height * 0.14f),
            "序章完成 · 性能测试结果", Big);
        Label(new Rect(panel.x, panel.y + panel.height * 0.24f, panel.width, panel.height * 0.12f),
            $"档位：{r.tierName}（{completeText}）", Body);
        Label(new Rect(panel.x, panel.y + panel.height * 0.365f, panel.width, panel.height * 0.20f),
            $"平均 {r.avgFps} FPS · 最低 {r.minFps} FPS · 稳定率 {r.stability}%\n" +
            $"1% Low {r.low1Fps} · 0.1% Low {r.low01Fps} FPS\n" +
            $"帧时间 {r.avgFrameMs:F1} ms（含面板台阶 {probe.PresentStepMs:F1} ms）· 净 {probe.NetFrameMs:F1} ms\n" +
            $"面板 ≈{probe.PanelHz} Hz · 采样 {r.frameCount} 帧\n" +
            PerformanceProbe.TierAdvice(r.tier), Body);
        // 上面这块是 5 行文字，高度必须留够，否则会和下面的校准行叠在一起

        if (tuner != null && tuner.IsDone)
        {
            var verify = tuner.AtPanelCap
                ? $"逐项画质校准 · 复核实测 {tuner.VerifiedMs:F1} ms/帧"
                  + $"（设备本来就贴在面板上限 {tuner.PresentStepMs:F1} ms，全部保持最高档，无需降级）"
                : $"逐项画质校准 · 复核实测 {tuner.VerifiedMs:F1} ms/帧"
                  + $"（未放大基线 {tuner.UncappedMs:F1} ms · 面板台阶 {tuner.PresentStepMs:F1} ms · 预算 15.8 ms）";

            Label(new Rect(panel.x, panel.y + panel.height * 0.565f, panel.width, panel.height * 0.06f),
                verify, Small);

            DrawCostChart(new Rect(panel.x + panel.width * 0.10f, panel.y + panel.height * 0.635f,
                panel.width * 0.80f, panel.height * 0.235f));
        }

        if (GUI.Button(new Rect(panel.x + panel.width * 0.12f, panel.y + panel.height * 0.89f, 220f, 52f), "重新测试", Btn))
        {
            probe = new PerformanceProbe(8f);
            UnfreezeScene();
            state = DemoState.Intro;
            act = 1;
            playT = 0f;
            subtitle = string.Empty;
            ShowActTitle(ActTitles[0], 5f);
        }

        if (GUI.Button(new Rect(panel.x + panel.width * 0.56f, panel.y + panel.height * 0.89f, 220f, 52f), "自由观看", Btn))
        {
            UnfreezeScene();
            state = DemoState.Playing;
            subtitle = string.Empty;
            act = 5;
            playT = 80f;
        }
    }

    /// <summary>
    /// 每项特性的实测成本条形图：一眼看出"这台设备在哪一项上最贵"。
    /// 条形长度 = 该项从最高档降到最低档能省下的毫秒数（实测值，不是查表）。
    /// </summary>
    private void DrawCostChart(Rect area)
    {
        var rows = tuner.FeatureCount;
        if (rows <= 0)
        {
            return;
        }

        var rowHeight = area.height / rows;
        var maxCost = tuner.MaxCost;

        for (var i = 0; i < rows; i++)
        {
            var y = area.y + i * rowHeight;

            var labelStyle = new GUIStyle(Small) { alignment = TextAnchor.MiddleLeft };
            GUI.Label(new Rect(area.x, y, area.width * 0.28f, rowHeight), tuner.FeatureLabel(i), labelStyle);

            var bar = new Rect(area.x + area.width * 0.30f, y + rowHeight * 0.22f, area.width * 0.50f, rowHeight * 0.56f);
            GUI.color = new Color(1f, 1f, 1f, 0.10f);
            GUI.DrawTexture(bar, Texture2D.whiteTexture);

            var cost = tuner.FeatureMaxCost(i);
            var ratio = maxCost > 0.01f ? Mathf.Clamp01(cost / maxCost) : 0f;
            GUI.color = cost > 0.01f
                ? new Color(1f, 0.72f, 0.35f, 0.95f)
                : new Color(0.45f, 0.50f, 0.58f, 0.60f);
            GUI.DrawTexture(new Rect(bar.x, bar.y, bar.width * ratio, bar.height), Texture2D.whiteTexture);
            GUI.color = Color.white;

            var valueStyle = new GUIStyle(Small) { alignment = TextAnchor.MiddleLeft };
            GUI.Label(new Rect(bar.xMax + 12f, y, area.width * 0.20f, rowHeight),
                $"{cost:F1} ms → {tuner.FeatureLevelName(i)}", valueStyle);
        }
    }

    private void DrawHud()
    {
        var w = Mathf.Max(520f, Screen.width * 0.22f);
        var rect = new Rect(Screen.width - w - 24f, 24f, w, Mathf.Max(150f, Screen.height * 0.10f));
        GUI.Box(rect, GUIContent.none);
        ShadowedLabel(new Rect(rect.x + 18f, rect.y + 12f, rect.width - 36f, rect.height - 24f),
            $"FPS {probe.InstantFps}    帧时间 {probe.CurrentFrameMs:F1} ms\n" +
            $"平均 {probe.AvgFps:F1} · 1%Low {probe.Low1Fps} · 0.1%Low {probe.Low01Fps}\n" +
            $"帧 {probe.AvgFrameMs:F1}ms · 净 {probe.NetFrameMs:F1}ms · 采样 {probe.FrameCount}\n" +
            $"面板 ≈{probe.PanelHz}Hz（触摸会升频）· 台阶 {probe.PresentStepMs:F1}ms\n" +
            $"{SystemInfo.graphicsDeviceName} · {Screen.width}×{Screen.height}",
            Hud);
    }

    private static Rect PanelRect(float widthRatio, float heightRatio)
    {
        var w = Screen.width * widthRatio;
        var h = Screen.height * heightRatio;
        return new Rect((Screen.width - w) * 0.5f, (Screen.height - h) * 0.5f, w, h);
    }

    private static void Label(Rect rect, string text, GUIStyle style)
    {
        GUI.Label(rect, text, style);
    }

    private static void ShadowedLabel(Rect rect, string text, GUIStyle style)
    {
        var shadow = new GUIStyle(style);
        shadow.normal.textColor = new Color(0f, 0f, 0f, 0.85f);
        var offset = new Rect(rect.x + 2f, rect.y + 2f, rect.width, rect.height);
        GUI.Label(offset, text, shadow);
        GUI.Label(rect, text, style);
    }
}
