using System.Collections.Generic;
using UnityEngine;

/// <summary>
/// 起飞演出 2.0 · 最小可用版：**从星球地表升到太空**。
///
/// 参考：无人深空的"地表→大气→轨道"连续性 + COD13"先看巨舰升空、再自己升空"的双段结构。
/// 本类自建一套"地表场景"（地面 + 岩石 + 塔架 + 可插值天空），在演出期间隐藏太空道具，
/// 结束时不换场景、直接切回太空（隐藏地表、显示太空），避免加载卡顿。
///
/// 分镜（最小版先实现 A/C/D/E，B 的巨舰升空留到下一轮）：
///   A 地面待命 0–5s   | C 点火拔起 5–12s | D 穿云/天光渐暗 12–20s | E 出大气 20–26s
/// </summary>
public class LaunchSequence : MonoBehaviour
{
    private const float BoardEnd = 7.5f;      // 走位 → 爬进座舱 → 舱盖锁死（头盔 HUD 在这一刻通电）
    private const float IdleEnd = 12f;        // 引擎从冷机推到满推力，然后点火拔起
    private const float SkyEnd = 27f;         // 出大气
    private const float TotalTime = 34f;
    private const float RiseHeight = 900f;   // 要真穿过 3 层云（380/560/760），620 只够擦到第二层

    private Camera cam;
    private Material skyMaterial;
    private GameObject groundRoot;
    private GameObject spaceRoot;
    private readonly List<GameObject> spaceProps = new List<GameObject>();
    private ParticleSystem dust;
    private float t;
    private bool running;
    private bool finished;
    private float shakePhase;
    private float baseFov = 60f;
    private Vector3 velocity;
    private float groundY;
    private CockpitOverlay cockpit;
    private float lastHeight;
    private Material atmosphere;
    private float smoothSpeed;
    private LaunchScenery scenery;
    private SkyDirector skyDirector;
    private PlayerCraft craft;
    private float pullOutK;      // 出大气前"拉出到第三人称"的进度（0=座舱，1=追机）

    public bool IsRunning => running && !finished;
    public bool IsFinished => finished;
    public float Progress => Mathf.Clamp01(t / TotalTime);
    public float PullOut => pullOutK;
    public Transform CraftTransform => craft != null ? craft.transform : null;

    public void Begin(Camera camera)
    {
        cam = camera;
        t = 0f;
        running = true;
        finished = false;
        baseFov = cam != null ? cam.fieldOfView : 60f;
        groundY = SampleHeight(0f, 0f);   // 相机必须站在地形表面之上，否则会钻进地里（只看到天空）
        lastHeight = 0f;
        smoothSpeed = 0f;

        try
        {
            BuildGround();
            BuildSky();
            HideSpaceProps();

            // 体积雾在太空里是按"深空薄雾"调的（0.55）；贴地时这个密度会把地面糊成一片灰白，
            // 地面细节全糊掉（上一版截图就是"雾蒙蒙像马赛克"的元凶之一）。升空期间压低，结束还原。
            atmosphere = Resources.Load<Material>("VolumetricFog");
            if (atmosphere != null)
            {
                // 太空用的雾是按"行星边缘大气"调的，贴地时会把地表糊成一层灰白。
                // 地表的大气感交给云层（LaunchScenery）来做，这里直接关掉。
                atmosphere.SetFloat("_Density", 0f);
            }

            // 参照物三件套：城市/山脊、云层、同时升空的舰队
            var sceneryGo = new GameObject("LaunchSceneryHost");
            sceneryGo.transform.SetParent(groundRoot.transform, false);
            scenery = sceneryGo.AddComponent<LaunchScenery>();
            scenery.Begin(groundRoot.transform, SampleHeight);

            // 主角的穿梭机：停在起飞台中央。登机那几秒它是画面主体，
            // 之后镜头坐进座舱（座舱内构挂在相机下），它就退回"脚底下的那架飞机"。
            var craftGo = new GameObject("PlayerCraft");
            craftGo.transform.SetParent(groundRoot.transform, false);
            craftGo.transform.position = new Vector3(0f, groundY, 0f);
            craft = craftGo.AddComponent<PlayerCraft>();
            craft.Build(cam != null ? cam.transform : null, groundY);

            // 开场镜头站在机腹外侧：先看清"我还没上机"
            if (cam != null)
            {
                cam.transform.position = new Vector3(9.6f, groundY + 1.70f, 11.5f);
                var look = new Vector3(0f, groundY + 2.40f, 2.2f) - cam.transform.position;
                cam.transform.rotation = Quaternion.LookRotation(look.normalized, Vector3.up);
            }

            // 座舱层：登机后才出现（参考里主角是爬进机舱的）
            var cockpitGo = new GameObject("CockpitOverlay");
            cockpit = cockpitGo.AddComponent<CockpitOverlay>();
            cockpit.Visible = false;
        }
        catch (System.Exception e)
        {
            Debug.LogError("[Launch] 地表场景构建失败（继续演出）：" + e.Message);
        }
    }

    private void Update()
    {
        if (!running || finished || cam == null)
        {
            return;
        }

        t += Time.unscaledDeltaTime;
        var released = t > IdleEnd;
        var sinceIgnition = Mathf.Max(0f, t - IdleEnd);

        var boarding = Mathf.Clamp01(t / BoardEnd);                                       // 登机进度
        var startup = Mathf.Clamp01((t - BoardEnd) / Mathf.Max(0.01f, IdleEnd - BoardEnd)); // 引擎冷启→满推力

        // 座位必须抬到**机身顶面之上**（机身盒顶边在 +2.35），否则相机就坐在实体机身内部，
        // 双面材质会把内壁画出来、把整个视野挡死（上一轮抓图就是这样）。
        var seat = new Vector3(0f, groundY + 2.60f, -1.0f);
        var stand = new Vector3(11.8f, groundY + 1.75f, 14.5f);

        // ---- 相机 ①：待命 → 走到机腹 → 爬进座舱（这一段是"主角并不在飞机里"的交代）----
        if (t < BoardEnd)
        {
            // 四点路径：站位 → 沿右翼外侧 → 踩上舷梯 → 落座。
            // 直线插值会从机翼里穿过去（上一版就是这样，画面被机身糊满）。
            var path = new[]
            {
                stand,
                new Vector3(7.4f, groundY + 2.05f, 3.4f),
                new Vector3(2.4f, groundY + 2.70f, 0.4f),
                seat,
            };
            var pos = SampleBoardPath(path, boarding);
            // 步行摆动：**再轻、再慢、并且随登机进度衰减**。
            // 原来 2.5Hz / 5.5cm 的上下 + 1.5Hz 的左右，配上 0.1s 的跟随时间，
            // 读起来不像走路、像相机在抖（用户反馈的"不自然"）。
            var walkFade = 1f - Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(0.55f, 1f, boarding));
            pos.y += Mathf.Sin(boarding * Mathf.PI * 3f) * 0.030f * walkFade;
            pos.x += Mathf.Cos(boarding * Mathf.PI * 1.5f) * 0.022f * walkFade;
            cam.transform.position = Vector3.SmoothDamp(cam.transform.position, pos, ref velocity, 0.16f);

            // 前 75% 看着自己的穿梭机，最后把视线转回正前方（坐进座舱）
            var lookShip = new Vector3(0f, groundY + 2.85f, 1.6f);
            var lookAhead = new Vector3(0f, groundY + 2.70f, 26f);
            var lookAt = Vector3.Lerp(lookShip, lookAhead,
                Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(0.74f, 1f, boarding)));
            var lookDir = (lookAt - cam.transform.position).normalized;
            cam.transform.rotation = Quaternion.Slerp(cam.transform.rotation,
                Quaternion.LookRotation(lookDir, Vector3.up), 1f - Mathf.Exp(-6f * Time.unscaledDeltaTime));
        }
        else
        {
            // ---- 相机 ②：坐在座舱里（引擎启动）→ 点火拔升 ----
            var rise = 0f;
            if (released)
            {
                // 先猛后缓：点火瞬间加速度最大
                var k = Mathf.Clamp01(sinceIgnition / (TotalTime - IdleEnd));
                rise = RiseHeight * (1f - Mathf.Exp(-k * 3.2f)) / (1f - Mathf.Exp(-3.2f));
            }

            var target = new Vector3(seat.x, seat.y + rise, seat.z);
            cam.transform.position = Vector3.SmoothDamp(cam.transform.position, target, ref velocity, released ? 0.12f : 0.4f);

            // ---- "沉—弹"（混元建议里说这条最被低估）----
            // 点火前 0.15s 镜头 Y 下沉 3cm（起落架受压），点火后 0.12s 弹起并过冲 1.5cm，再衰减归零。
            // 这是"被摁进座椅"的直接翻译，比单纯加抖动有效得多。
            float sink;
            if (!released)
            {
                sink = -0.03f * Mathf.Clamp01((t - (IdleEnd - 0.15f)) / 0.15f);
            }
            else
            {
                sink = Mathf.Lerp(-0.03f, 0.015f, Mathf.Clamp01(sinceIgnition / 0.12f)) * Mathf.Exp(-sinceIgnition * 2.2f);
            }

            cam.transform.position += Vector3.up * sink;

            // 🔴 关键修复：主角机必须**跟着镜头一起升空**。
            // 原来只有相机在爬升，飞机一直停在停机坪上 —— 于是"出大气前拉出到第三人称"时，
            // 镜头往下拉，看到的是一架停在原地的飞机（用户反馈的"接第一幕很生硬"根源之一）。
            if (craft != null)
            {
                var craftPos = new Vector3(0f, groundY + rise + 1.6f, -1.0f);
                craft.transform.position = Vector3.Lerp(craft.transform.position, craftPos,
                    1f - Mathf.Exp(-12f * Time.unscaledDeltaTime));
                // 点火后逐渐仰头（8 秒仰到 55°），和 LookPitch 的抬头节奏一致
                var pitchUp = Mathf.Lerp(0f, 55f, Mathf.Clamp01(sinceIgnition / 8f));
                craft.transform.rotation = Quaternion.Euler(-pitchUp, 0f, 0f);
            }

            // 先看地平线（塔架 / 岩群提供速度参照），升空后再逐渐仰头看天（巨舰会从上方掠过）。
            // 不能一上来就抬到 60°：那样画面里只剩天空，完全看不出"正在升空"（上一版真机截图确认过）。
            var lookUp = released ? LookPitch(sinceIgnition) : 1.5f;
            var yaw = Mathf.Sin(t * 0.15f) * 5f;   // 缓慢偏航：画面不呆板，也让更多舰队进框
            var desired = Quaternion.LookRotation(new Vector3(yaw, lookUp, 30f).normalized, Vector3.up);

            // 爬升中的侧倾：参考视频里座舱一直在轻微 bank，纯俯仰会读成"坐电梯"。
            // ⚠️ roll 必须并进**目标朝向**里再整体插值。早期版本写成"插值之后在当帧朝向上乘一个 roll"，
            // 等于每帧重新叠一次侧倾、只能靠插值慢慢衰减，相机 roll 一路积到 116°（抓图日志抓到），
            // 画面整个歪掉。
            if (released)
            {
                var roll = 4.5f * Mathf.Sin(sinceIgnition * 0.55f) + 1.8f * Mathf.Sin(sinceIgnition * 1.9f);
                roll *= 1f - Mathf.Clamp01((sinceIgnition - 18f) / 4f);
                desired *= Quaternion.Euler(0f, 0f, roll);
            }

            cam.transform.rotation = Quaternion.Slerp(cam.transform.rotation, desired, 1f - Mathf.Exp(-3.5f * Time.unscaledDeltaTime));

            // ---- 出大气前的"拉出"运镜（用户 2026-09-15 提的：别硬切到第一幕）----
            // 从座舱视角平滑拉成**追着主角机的第三人称**：观众最后看到的是
            // "主角的飞船冲进轨道"，而不是"画面突然换了个地方"。
            // ⚠️ 拉出窗口只留最后 ~1.8 秒，并且**故意和溶解变黑重叠**：
            // 地面是一块 2.5km 的局部补丁，镜头一旦拉高就会看见它的边缘（空场黑边）。
            // 把拉出放在画面已经暗下来的这段时间里，观众只看到"镜头往后拉"，
            // 看不到补丁边缘；而且主角机是地面的子物体，也不能靠下沉地面来做遮挡。
            var pullK = Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(TotalTime - 4.5f, TotalTime - 0.6f, t));
            if (pullK > 0.001f && craft != null)
            {
                var craftT = craft.transform;
                var back = craftT.position - craftT.forward * 24f + craftT.up * 8f;
                var lookAtCraft = craftT.position + craftT.forward * 22f;
                cam.transform.position = Vector3.Lerp(cam.transform.position, back, pullK);
                var craftRot = Quaternion.LookRotation((lookAtCraft - cam.transform.position).normalized, craftT.up);
                cam.transform.rotation = Quaternion.Slerp(cam.transform.rotation, craftRot, pullK);
            }

            pullOutK = pullK;
        }

        // ---- FOV：走路略窄 → 推力压住 → 点火前微收（沉—弹的前半拍）→ 0.15s 轰到 88° → easeOut 回落到 60° ----
        // 参数依据：混元4 的建议（手机端 84° 不够、必须给到位时间、回落不要回到 42° 否则有"刹车感"）。
        // 详见 docs/参考-混元4镜头与特效建议.md
        const float PeakFov = 88f;
        const float CruiseFov = 60f;
        const float PunchRamp = 0.15f;
        float targetFov;
        if (t < BoardEnd)
        {
            targetFov = baseFov - 4f;
        }
        else if (!released)
        {
            var preIgnition = Mathf.Clamp01((t - (IdleEnd - 0.15f)) / 0.15f);
            targetFov = Mathf.Lerp(Mathf.Lerp(baseFov - 2f, baseFov + 2f, startup), baseFov - 1.5f, preIgnition);
        }
        else if (sinceIgnition < PunchRamp)
        {
            targetFov = Mathf.Lerp(baseFov - 1.5f, PeakFov, sinceIgnition / PunchRamp);
        }
        else
        {
            targetFov = Mathf.Lerp(PeakFov, CruiseFov, 1f - Mathf.Exp(-(sinceIgnition - PunchRamp) * 1.4f));
        }

        cam.fieldOfView = Mathf.Lerp(cam.fieldOfView, targetFov, 1f - Mathf.Exp(-16f * Time.unscaledDeltaTime));

        // ---- 抖动：脚步 → 引擎冷启的轰鸣 → 点火爆震 → 衰减 ----
        float amp;
        if (t < BoardEnd)
        {
            // 登机段**完全不要机位抖动**：人走路不该有"手持爆炸镜头"。
            // 原来这里给 0.05，叠在步行摆动上就是用户反馈的"莫名其妙的抖动"。
            amp = 0f;
        }
        else if (!released)
        {
            amp = 0.05f + 0.22f * startup;
        }
        else
        {
            amp = 0.9f * Mathf.Exp(-sinceIgnition * 1.3f) + 0.06f;
            // 节奏总谱：爆震后刻意放缓到 40% 给喘息，出大气前 1.5s 抖幅归零（"一路抖到底等于没抖"）
            amp *= Mathf.Lerp(1f, 0.4f, Mathf.Clamp01((sinceIgnition - 8f) / 4f));
            amp *= 1f - Mathf.Clamp01((t - (SkyEnd - 1.5f)) / 1.5f);
        }

        shakePhase += Time.unscaledDeltaTime * (released ? 24f : t < BoardEnd ? 8f : 8f + 14f * startup);
        var shake = new Vector3(
            Mathf.PerlinNoise(shakePhase, 0.13f) - 0.5f,
            Mathf.PerlinNoise(0.87f, shakePhase) - 0.5f,
            0f) * amp;
        cam.transform.position += cam.transform.TransformDirection(shake * 0.5f);

        // ---- 天空：交给 SkyDirector 的关键帧表（颜色来自参考视频逐秒采样）----
        if (skyDirector != null)
        {
            skyDirector.CloudGlare = scenery != null ? scenery.InsideCloud : 0f;
            skyDirector.Tick(t);
        }

        // ---- 主角的穿梭机：登机进度 + 引擎启动（舱盖滑入 / 仪表台亮起 / 喷口推起来）----
        if (craft != null)
        {
            craft.SetBoarding(boarding);
            craft.SetStartup(released ? 1f : startup, released ? 0f : 1f);

            // 点火后 1 秒就收起停机坪光圈：真机抓图里它在 100m 高空还亮着一大片青色地板
            if (t > IdleEnd + 1f)
            {
                craft.HidePadRing();
            }
        }

        // 尘沙：按设定人类科技起飞**不起尘**（地面反馈交给能量涟漪），这里彻底关掉
        if (dust != null)
        {
            var emission = dust.emission;
            emission.rateOverTime = 0f;
        }

        // ---- 参照物：云层漂移 + 舰队升空 + 能量涟漪 ----
        if (scenery != null)
        {
            scenery.Tick(Time.unscaledDeltaTime);
        }

        // ---- 座舱层：爬进座舱、舱盖锁死的那一刻通电（头盔 HUD 亮起）----
        if (cockpit != null)
        {
            cockpit.Visible = t > BoardEnd;
            // 一旦镜头拉出座舱（变成追机视角），头盔界面就该收掉
            if (pullOutK > 0.45f)
            {
                cockpit.Visible = false;
            }
            if (cockpit.Visible)
            {
                var height = Mathf.Max(0f, cam.transform.position.y - groundY);
                // 爬升率由相机位移反推：镜头一旦瞬移（自动画质校准会重置演出）就会算出几万 m/s 的鬼数字，
                // 所以先按合理区间裁剪，再做一次低通，读数才不会跳成天文数字。
                var climbRate = (height - lastHeight) / Mathf.Max(0.0001f, Time.unscaledDeltaTime);
                climbRate = Mathf.Clamp(climbRate, -300f, 1200f);
                lastHeight = height;
                smoothSpeed = Mathf.Lerp(smoothSpeed, Mathf.Abs(climbRate), 1f - Mathf.Exp(-6f * Time.unscaledDeltaTime));

                // 高度读数走统一换算：世界单位是压缩过的（云层顶 950 单位 = 出大气 = 100km），
                // 直接把世界单位当米显示会让"出大气"那一刻只有 900 米（用户反馈的数值偏差）。
                cockpit.Altitude = HudScale.AltitudeMeters(height);
                cockpit.Speed = smoothSpeed;
                cockpit.Thrust = released
                    ? Mathf.Clamp01(0.72f + sinceIgnition * 0.08f)
                    : Mathf.Clamp01(0.15f + startup * 0.85f);
                cockpit.ShieldPct = Mathf.Clamp(100f - sinceIgnition * 1.2f, 62f, 100f);
                cockpit.StatusLine = released
                    ? "反重力环 满功率"
                    : startup > 0.97f ? "推进系统 就绪" : "推进系统 启动中";
            }
        }

        // ⚠️ 顺序不能反：Finish() 里会把 cockpit.Visible 置 false，
        // 如果先 Finish() 再走上面的座舱块，最后一帧又会把 Visible 设回 true，
        // 于是整段 CG（五幕）都顶着头盔 HUD 不消失（真机截图抓到的 bug）。
        if (t >= TotalTime)
        {
            Finish();
        }
    }

    /// <summary>
    /// 抬头角曲线（度）。参考视频节奏：点火后先看地平线回收（速度感），4s 后追舰队尾焰柱，
    /// 10s 后 45°+，出云前 60°+ 看天顶变黑；点火后约 2.6s 叠一个 +20° 钟形凸起
    /// = 巨舰贴顶掠过那一下（视频 25-29s）。
    /// </summary>
    private static float LookPitch(float sinceIgnition)
    {
        var pitch = Mathf.Lerp(6f, 26f, Mathf.Clamp01(sinceIgnition / 4f));
        pitch = Mathf.Lerp(pitch, 46f, Mathf.Clamp01((sinceIgnition - 4f) / 6f));
        pitch = Mathf.Lerp(pitch, 62f, Mathf.Clamp01((sinceIgnition - 10f) / 8f));
        var bell = Mathf.Exp(-Mathf.Pow((sinceIgnition - 2.6f) / 1.5f, 2f));
        return pitch + 20f * bell;
    }

    private void Finish()
    {
        finished = true;
        running = false;

        // ⚠️ 先把"必须收掉"的东西收掉，再做会创建物件的收尾构图。
        // 真机教训：SpaceVisuals.ComposeEnding 里 CreatePrimitive 抛异常，把后面
        // cockpit.Visible = false 一起跳过了 → 座舱 HUD 挂着不放，整个五幕都顶着头盔界面。
        if (cockpit != null)
        {
            cockpit.Visible = false;
        }

        if (craft != null)
        {
            craft.HideInterior();
            craft.gameObject.SetActive(false);
        }

        if (groundRoot != null)
        {
            groundRoot.SetActive(false);
        }

        if (dust != null)
        {
            dust.gameObject.SetActive(false);
        }

        RenderSettings.skybox = null;
        ShowSpaceProps();
        SpaceVisuals.ComposeEnding(cam);

        if (skyDirector != null)
        {
            skyDirector.Detach();   // 天空穹顶必须拆掉，否则会一直罩在太空场景外面
        }

        if (atmosphere != null)
        {
            atmosphere.SetFloat("_Density", 0.55f);   // 还原太空雾密度
        }

        if (cockpit != null)
        {
            cockpit.Visible = false;
        }

        // 座舱内构挂在相机上，必须显式关（`groundRoot.SetActive(false)` 管不到它）
        if (craft != null)
        {
            craft.HideInterior();
            craft.gameObject.SetActive(false);
        }

        if (cam != null)
        {
            var camera = cam.GetComponent<Camera>();
            if (camera != null)
            {
                camera.clearFlags = CameraClearFlags.SolidColor;
                camera.backgroundColor = new Color(0.012f, 0.016f, 0.043f);
                camera.fieldOfView = baseFov;
            }

            cam.transform.position = new Vector3(-10f, 20f, -86f);
            cam.transform.rotation = Quaternion.LookRotation(new Vector3(0f, 3f, 6f) - cam.transform.position, Vector3.up);
        }

        Debug.Log("[Launch] 升空完成 → 切回太空场景");
    }

    // ---------------------------------------------------------------- 地表场景

    private void BuildGround()
    {
        groundRoot = new GameObject("GroundScene");

        // 地面：带起伏的圆盘（程序化，够看就行）
        var mesh = BuildGroundMesh(2600f, 64);
        var ground = new GameObject("Ground");
        ground.transform.SetParent(groundRoot.transform, false);
        ground.AddComponent<MeshFilter>().mesh = mesh;
        var material = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        material.color = new Color(0.26f, 0.23f, 0.20f);
        material.SetFloat("_Smoothness", 0.1f);
        material.SetFloat("_Cull", 0f);      // 双面：绕序/法线判断失误时也不会整块地形消失

        // 地面贴图：纯色地面在高空看起来就是一块灰板（用户："地面也太简陋了"）。
        // 运行时生成一张可平铺的岩石/沙地贴图，按 55m 一格铺开 —— 近处有颗粒、远处有细节。
        var groundTex = BuildGroundTexture(256);
        if (groundTex != null)
        {
            material.mainTexture = groundTex;
            material.SetTexture("_BaseMap", groundTex);
            material.SetTextureScale("_BaseMap", new Vector2(2600f / 55f, 2600f / 55f));
            // ⚠️ 贴图带上颜色后，材质色必须回白：否则 0.26 的材质色再乘 0.16~0.36 的贴图色，
            // 地面会黑成一块板（第一轮抓图确认过）
            material.color = Color.white;
        }

        ground.AddComponent<MeshRenderer>().sharedMaterial = material;

        // 岩石与塔架：给升空提供视差参照（速度感的来源）
        var rnd = new System.Random(20260913);
        var rockMat = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        rockMat.color = new Color(0.20f, 0.18f, 0.17f);
        for (var i = 0; i < 140; i++)
        {
            var a = (float)rnd.NextDouble() * Mathf.PI * 2f;
            var d = 12f + (float)rnd.NextDouble() * 620f;
            var rock = GameObject.CreatePrimitive(PrimitiveType.Cube);
            rock.transform.SetParent(groundRoot.transform, false);
            var s = 1.5f + (float)rnd.NextDouble() * 9f;
            var rx = Mathf.Cos(a) * d;
            var rz = Mathf.Sin(a) * d;
            rock.transform.position = new Vector3(rx, SampleHeight(rx, rz) + s * 0.25f, rz);
            rock.transform.localScale = new Vector3(s, s * (0.4f + (float)rnd.NextDouble()), s * (0.6f + (float)rnd.NextDouble()));
            rock.transform.rotation = Random.rotationUniform;
            rock.GetComponent<MeshRenderer>().sharedMaterial = rockMat;
            Destroy(rock.GetComponent<Collider>());
        }

        // 几座塔架 + 顶部信号灯（远处地平线的参照物）
        var towerMat = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        towerMat.color = new Color(0.10f, 0.11f, 0.14f);
        var lampMat = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        lampMat.EnableKeyword("_EMISSION");
        lampMat.SetColor("_EmissionColor", new Color(1f, 0.35f, 0.25f) * 4f);
        for (var i = 0; i < 7; i++)
        {
            var a = (float)rnd.NextDouble() * Mathf.PI * 2f;
            var d = 90f + (float)rnd.NextDouble() * 320f;
            var x = Mathf.Cos(a) * d;
            var z = Mathf.Sin(a) * d;
            var h = 40f + (float)rnd.NextDouble() * 90f;
            var gy = SampleHeight(x, z);

            var tower = GameObject.CreatePrimitive(PrimitiveType.Cube);
            tower.transform.SetParent(groundRoot.transform, false);
            tower.transform.position = new Vector3(x, gy + h * 0.5f, z);
            tower.transform.localScale = new Vector3(6f, h, 6f);
            tower.GetComponent<MeshRenderer>().sharedMaterial = towerMat;
            Destroy(tower.GetComponent<Collider>());

            var lamp = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            // 不能挂在塔架下面：塔是非等比缩放（6, h, 6），灯会被拉成几十米高的白柱
            lamp.transform.SetParent(groundRoot.transform, false);
            lamp.transform.position = new Vector3(x, gy + h + 1.5f, z);
            lamp.transform.localScale = Vector3.one * 3.5f;
            lamp.GetComponent<MeshRenderer>().sharedMaterial = lampMat;
            Destroy(lamp.GetComponent<Collider>());
        }
    }

    /// <summary>分段折线路径采样（每段各自 smoothstep：走位不会忽快忽慢）。</summary>
    /// <summary>
    /// 程序化地面贴图（可平铺）：两层噪声叠出岩块/沙地的色斑，再加一点点"人工痕迹"
    /// （网格状的浅色线，读作停机坪周边的铺装）。够用就行 —— 目标是从高空看不是一块灰板。
    /// </summary>
    private static Texture2D BuildGroundTexture(int size)
    {
        var tex = new Texture2D(size, size, TextureFormat.RGBA32, true)
        {
            name = "GroundNoise",
            wrapMode = TextureWrapMode.Repeat,
            filterMode = FilterMode.Bilinear,
        };

        var pixels = new Color32[size * size];
        for (var y = 0; y < size; y++)
        {
            for (var x = 0; x < size; x++)
            {
                var u = (float)x / size;
                var v = (float)y / size;

                var coarse = Mathf.PerlinNoise(u * 6f, v * 6f);
                var fine = Mathf.PerlinNoise(u * 28f + 31.7f, v * 28f + 11.3f);
                var k = coarse * 0.7f + fine * 0.3f;

                // 深褐 → 灰褐 的岩土色域
                var c = Color.Lerp(new Color(0.16f, 0.14f, 0.12f), new Color(0.36f, 0.33f, 0.29f), k);

                // 铺装网格：每 1/8 张一条淡线
                var gx = Mathf.Abs(Mathf.Repeat(u * 8f, 1f) - 0.5f);
                var gy = Mathf.Abs(Mathf.Repeat(v * 8f, 1f) - 0.5f);
                var grid = Mathf.Max(0f, 1f - Mathf.Min(gx, gy) * 26f) * 0.10f;
                c += new Color(grid, grid, grid);

                pixels[y * size + x] = c;
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(true, false);
        return tex;
    }

    private static Vector3 SampleBoardPath(Vector3[] points, float k)
    {
        // ⚠️ 必须用 **Catmull-Rom**（经过控制点时保持速度），不能用"每段各自 SmoothStep"。
        // 后者在每个拐点速度归零 → 相机走两步顿一下，加上走路摆动就变成"莫名其妙的抖动"
        // （用户 2026-09-15 反馈的登机段抖动就是这个）。
        var n = points.Length;
        var f = Mathf.Clamp01(k) * (n - 1);
        var i = Mathf.Min(n - 2, Mathf.FloorToInt(f));
        var local = f - i;
        var p0 = points[Mathf.Max(0, i - 1)];
        var p1 = points[i];
        var p2 = points[i + 1];
        var p3 = points[Mathf.Min(n - 1, i + 2)];
        return 0.5f * ((2f * p1)
                       + (-p0 + p2) * local
                       + (2f * p0 - 5f * p1 + 4f * p2 - p3) * local * local
                       + (-p0 + 3f * p1 - 3f * p2 + p3) * local * local * local);
    }

    private static Mesh BuildGroundMesh(float radius, int rings)
    {
        var verts = new List<Vector3>();
        var tris = new List<int>();
        var segments = rings * 2;

        for (var r = 0; r <= rings; r++)
        {
            var rr = radius * (float)r / rings;
            for (var s = 0; s <= segments; s++)
            {
                var a = (float)s / segments * Mathf.PI * 2f;
                var x = Mathf.Cos(a) * rr;
                var z = Mathf.Sin(a) * rr;
                verts.Add(new Vector3(x, SampleHeight(x, z), z));
            }
        }

        for (var r = 0; r < rings; r++)
        {
            for (var s = 0; s < segments; s++)
            {
                var i0 = r * (segments + 1) + s;
                var i1 = i0 + 1;
                var i2 = i0 + segments + 1;
                var i3 = i2 + 1;
                tris.Add(i0); tris.Add(i2); tris.Add(i1);
                tris.Add(i1); tris.Add(i2); tris.Add(i3);
            }
        }

        var mesh = new Mesh { name = "GroundMesh" };
        mesh.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32;
        mesh.SetVertices(verts);
        mesh.SetTriangles(tris, 0);

        // 显式给"朝上"的法线 + 材质 Cull Off：
        // 地面网格是自己拼的，三角绕序一旦反过来，RecalculateNormals 就会给出朝下的法线
        // → 地表只吃到环境光、看上去像一层灰雾（一直找不到的"地面糊成一片"元凶之一）。
        var normals = new List<Vector3>(verts.Count);
        for (var i = 0; i < verts.Count; i++)
        {
            normals.Add(Vector3.up);
        }

        mesh.SetNormals(normals);
        mesh.RecalculateBounds();
        return mesh;
    }

    public static float SampleHeight(float x, float z)
    {
        // 低频起伏 + 少量细节，保证近处不穿帮
        var h = Mathf.PerlinNoise(x * 0.004f + 13.7f, z * 0.004f + 7.1f) * 26f;
        h += Mathf.PerlinNoise(x * 0.02f, z * 0.02f) * 5f;
        // 远处向上抬成环形山脊：没有地平线上的参照物，升空完全看不出高度变化
        var r = Mathf.Sqrt(x * x + z * z);
        h += Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(800f, 2500f, r)) * 260f;
        return h;
    }

    private void BuildSky()
    {
        // 天空交给 SkyDirector：关键帧颜色表来自参考视频逐秒采样。
        // 内置 Procedural 天空盒只有"厚度+tint"两个把手，插出来是白灰->黑的两段式天空。
        var host = new GameObject("SkyDirectorHost");
        host.transform.SetParent(groundRoot.transform, false);
        skyDirector = host.AddComponent<SkyDirector>();
        skyDirector.Attach(cam);
    }

    private void BuildDust()
    {
        var go = new GameObject("LaunchDust");
        go.transform.SetParent(groundRoot.transform, false);
        go.transform.position = new Vector3(0f, 2f, -30f);
        dust = go.AddComponent<ParticleSystem>();

        var main = dust.main;
        main.startLifetime = 3.5f;
        main.startSpeed = 26f;
        main.startSize = 14f;
        main.startColor = new Color(0.55f, 0.48f, 0.40f, 0.35f);
        main.maxParticles = 400;
        main.simulationSpace = ParticleSystemSimulationSpace.World;

        var shape = dust.shape;
        shape.shapeType = ParticleSystemShapeType.Cone;
        shape.angle = 35f;
        shape.radius = 18f;

        var emission = dust.emission;
        emission.rateOverTime = 0f;

        var renderer = go.GetComponent<ParticleSystemRenderer>();
        var shader = Shader.Find("Universal Render Pipeline/Particles/Unlit")
                     ?? Shader.Find("Universal Render Pipeline/Unlit");
        if (shader != null)
        {
            var mat = new Material(shader) { name = "LaunchDust_mat" };
            var dot = Resources.Load<Texture2D>("StarDot");
            if (dot != null)
            {
                mat.mainTexture = dot;
            }

            renderer.sharedMaterial = mat;
        }
    }

    // ---------------------------------------------------------------- 太空道具显隐

    private static readonly string[] SpacePropNames =
    {
        "Planet", "PlanetRing", "PlanetRingInner", "Star", "AsteroidBelt",
        "Stars_Cool", "Stars_Warm", "Stars_Dim", "carrier", "frigate_h", "frigate_e",
        "mothership_h", "mothership_e",
        // 注意：**不要**把 "Global Volume" 一起藏掉 —— 头盔 HUD 靠 HDR 颜色 + Bloom 发光，
        // 关掉 Volume 就退化成"贴在屏幕上的死板线条"（上一版真机就是这个观感）。
    };

    private void HideSpaceProps()
    {
        spaceProps.Clear();
        foreach (var name in SpacePropNames)
        {
            var go = GameObject.Find(name);
            if (go == null)
            {
                continue;
            }

            spaceProps.Add(go);
            go.SetActive(false);
        }
    }

    private void ShowSpaceProps()
    {
        foreach (var go in spaceProps)
        {
            if (go != null)
            {
                go.SetActive(true);
            }
        }
    }
}
