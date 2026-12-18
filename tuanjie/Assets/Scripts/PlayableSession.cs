using System.Collections.Generic;
using UnityEngine;

/// <summary>
/// 结算之后的玩家操控 + 新手教程。
///
/// 设计取向：
///   · demo 演完（敌方舰队超空间撤离）→ 玩家选第一/第三人称 → 直接进入可飞行状态
///   · 不做看板式教学：教程就是三个动作，全部在飞行中完成（转向 → 加速 → 穿环）
///   · 触屏优先（平板为主场），同时保留键盘，方便编辑器里快跑
///
/// 输入：
///   · 触屏：左半屏拖动 = 转向；右下角「推进」按住 = 加速；右上角「切换视角」
///   · 键盘：A/D 或 左右 = 转向，W/S 或 上下 = 俯仰，Shift/空格 = 加速，V = 切视角，R = 回起点
///   · 鼠标拖动（编辑器里没有触摸时最方便）
///
/// 两种视角共用同一套船体朝向，所以切换视角不会改变飞行手感：
///   第一人称 = 座舱位（船体前上方）+ 复用起飞段的头盔 HUD（CockpitOverlay）
///   第三人称 = 船体后上方跟随（有阻尼，转弯时自然甩出去一点）
/// </summary>
public class PlayableSession : MonoBehaviour
{
    public enum ViewMode
    {
        FirstPerson,
        ThirdPerson,
    }

    // ---------------------------------------------------------------- 飞行参数

    private const float MaxSpeed = 150f;
    private const float Accel = 34f;
    private const float Drag = 16f;
    private const float YawRate = 30f;
    private const float PitchRate = 22f;
    private const float SteerSmooth = 7f;
    private const float PlayRadius = 900f;

    private Camera cam;
    private Transform camTransform;
    private Transform ship;
    private CockpitOverlay cockpit;
    private ViewMode mode;

    private float speed;
    private float yaw;
    private float pitch;
    private float rollVisual;
    private Vector2 steer;
    private bool boosting;
    private Vector3 homePosition;
    private Quaternion homeRotation;
    private float shipRadius = 8f;
    private float elapsed;

    /// <summary>
    /// 分步限速：新手在"穿环"这一步用 150 m/s 是没法玩的（转弯半径 290m、环才 17m 半径）。
    /// 教程期间把上限压住，进入自由飞行再放开 —— 这是教程能不能被新人跑完的关键。
    /// </summary>
    private float SpeedCapForStep()
    {
        switch (step)
        {
            case 0:
            case 1: return 110f;
            case 2: return 80f;
            case 3:
            case 4: return 120f;
            default: return MaxSpeed;
        }
    }

    private int steerFinger = -1;
    private Vector2 steerStart;
    private bool steering;

    private int step;
    private float steerHeldTime;
    private readonly List<Transform> rings = new List<Transform>();
    private int ringIndex;

    private GUIStyle big;
    private GUIStyle body;
    private GUIStyle small;

    // ---------------------------------------------------------------- 武器

    private const float FireInterval = 0.11f;     // 射速 ≈ 9 发/秒
    private const float HeatPerShot = 7f;
    private const float HeatCoolPerSec = 26f;
    private const float OverheatCooldown = 1.6f;
    private const int DamagePerShot = 1;

    private readonly List<Transform> muzzles = new List<Transform>();
    private readonly List<Tracer> tracers = new List<Tracer>();
    private float fireTimer;
    private float weaponHeat;
    private bool overheated;
    private float overheatTimer;
    private bool firingNow;
    private float muzzleAlternate;
    private Material tracerMat;
    private Material flashMat;
    private int nextMuzzle;
    private float fireKick;

    /// <summary>拖曳光弹：一条朝目标拉长的加性面片，0.12 秒内淡出。</summary>
    private class Tracer
    {
        public Transform tr;
        public Material mat;
        public float life;
        public float maxLife;
        public Vector3 from;
        public Vector3 to;
    }

    /// <summary>训练目标：靶机 / 训练舱门。命中判定用"射线-球体"的角距近似，不依赖物理碰撞体。</summary>
    private class Target
    {
        public Transform tr;
        public float radius;
        public int hp;
        public int maxHp;
        public bool alive = true;
        public bool isDoor;
        public Material mat;
        public Material coreMat;
        public float hitFlash;
        public string label;
    }

    private readonly List<Target> targets = new List<Target>();
    private Target objective;      // 当前要打的目标（HUD 标记指向它）

    private Transform doorAnchor;
    private Transform canopySeat;        // 座舱罩（第一人称机位锚点）
    private Renderer canopyRenderer;
    private Transform planetTransform;   // 高度读数的参考天体
    private float planetRadius;

    private static readonly string[] StepTitles =
    {
        "第 1 步 · 转向",
        "第 2 步 · 推进",
        "第 3 步 · 跟随引导环",
        "第 4 步 · 机炮射击",
        "第 5 步 · 摧毁舱门",
        "教程完成 · 自由飞行",
    };

    private static readonly string[] StepHints =
    {
        "在屏幕左半边拖动 = 转向（键盘 A/D）",
        "按住右下角「推进」加速到 60 m/s 以上（键盘 W）",
        "依次穿过 3 个青色光环，HUD 标记会指向下一个",
        "用准星套住靶机，按住「开火」把它打掉（键盘 F / Ctrl）",
        "训练舱门装甲很厚，按住开火倾泻火力 · 这就是以后救空间站要用的手段",
        "你可以自由飞行了 · 随时按「回到结算」结束",
    };

    public bool Active { get; private set; }

    // ---------------------------------------------------------------- 生命周期

    public void Begin(Camera camera, ViewMode viewMode, Transform cgCamera)
    {
        cam = camera != null ? camera : Camera.main;
        camTransform = cam != null ? cam.transform : cgCamera;
        mode = viewMode;
        Active = true;
        elapsed = 0f;

        AcquireShip();
        AcquireCockpit();
        BuildRings();
        BuildTrainingTargets();

        step = 0;
        steerHeldTime = 0f;
        speed = 0f;
        yaw = ship != null ? ship.eulerAngles.y : 0f;
        pitch = 0f;
        ringIndex = 0;
        steer = Vector2.zero;

        if (cockpit != null)
        {
            cockpit.Visible = mode == ViewMode.FirstPerson;
            cockpit.StatusLine = StepTitles[0];
        }

        if (cam != null)
        {
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = new Color(0.01f, 0.02f, 0.04f, 1f);
        }
    }

    public void Stop()
    {
        Active = false;
        foreach (var ring in rings)
        {
            if (ring != null)
            {
                Destroy(ring.gameObject);
            }
        }

        rings.Clear();

        foreach (var t in targets)
        {
            if (t.tr != null)
            {
                Destroy(t.tr.gameObject);
            }
        }

        targets.Clear();
        objective = null;

        foreach (var t in tracers)
        {
            if (t.tr != null)
            {
                Destroy(t.tr.gameObject);
            }
        }

        tracers.Clear();

        if (cockpit != null)
        {
            cockpit.Visible = false;
        }
    }

    /// <summary>
    /// 玩家飞船：优先用 Blender 生成的 `Resources/Models/PlayerShip`
    /// （连续放样机身 + 玻璃座舱 + 后掠翼 + 双引擎 + 双机炮，带 nozzle_/muzzle_ 锚点）。
    /// 找不到模型时退回场景里的 frigate_h / carrier，保证在旧工程里也能跑。
    /// </summary>
    private void AcquireShip()
    {
        var prefab = Resources.Load<GameObject>("Models/PlayerShip");
        if (prefab != null)
        {
            var instance = Instantiate(prefab);
            instance.name = "PlayerShip";
            ship = instance.transform;
            // 同 PlayerCraft：FBX 导入比例不可假定，按"机身长度 = 16 单位"归一化
            var b = ComputeLocalBounds(instance);
            var bodyLength = Mathf.Max(b.size.x, b.size.z);
            if (bodyLength > 0.0001f)
            {
                instance.transform.localScale *= 16f / bodyLength;
            }

            // 先量出尺度（尾焰和相机偏移都要用），再装材质/尾焰/炮口
            var firstRenderer = instance.GetComponentInChildren<Renderer>();
            if (firstRenderer != null)
            {
                shipRadius = Mathf.Max(3f, firstRenderer.bounds.extents.magnitude);
            }

            ApplyUrpMaterials(instance);       // FBX 里是 Standard 材质，进 URP 会变紫，必须换
            AttachEnginePlumes(instance);
            CacheMuzzleAnchors(instance);
        }
        else
        {
            var go = GameObject.Find("frigate_h") ?? GameObject.Find("frigateH") ?? GameObject.Find("carrier");
            if (go == null)
            {
                return;
            }

            ship = go.transform;
        }

        if (ship != null)
        {
            var r = ship.GetComponentInChildren<Renderer>();
            if (r != null)
            {
                shipRadius = Mathf.Max(3f, r.bounds.extents.magnitude);
            }
        }

        var start = camTransform != null
            ? camTransform.position + camTransform.forward * (shipRadius * 6f) + Vector3.up * (shipRadius * 12f)
            : ship.position;
        var look = camTransform != null ? camTransform.forward : Vector3.forward;

        ship.position = start;
        ship.rotation = Quaternion.LookRotation(look, Vector3.up);
        homePosition = start;
        homeRotation = ship.rotation;
    }

    private void AcquireCockpit()
    {
        cockpit = Object.FindFirstObjectByType<CockpitOverlay>();
        if (cockpit == null)
        {
            var go = new GameObject("CockpitOverlay");
            cockpit = go.AddComponent<CockpitOverlay>();
        }
    }

    // ---------------------------------------------------------------- 模型装配

    /// <summary>
    /// FBX 里带的是 glTF 的 PBR 材质，Unity 导入后是 Standard → URP 下会变粉。
    /// 这里按材质名替换成运行时 URP 材质：机身/装甲/玻璃/自发光各一套。
    /// </summary>
    private void ApplyUrpMaterials(GameObject model)
    {
        var lit = Shader.Find("Universal Render Pipeline/Lit");
        if (lit == null)
        {
            return;
        }

        var hull = new Material(lit) { name = "PlayerHull_mat" };
        hull.SetColor("_BaseColor", new Color(0.30f, 0.33f, 0.40f));
        hull.SetFloat("_Metallic", 0.55f);
        hull.SetFloat("_Smoothness", 0.55f);

        var panel = new Material(lit) { name = "PlayerPanel_mat" };
        panel.SetColor("_BaseColor", new Color(0.46f, 0.50f, 0.58f));
        panel.SetFloat("_Metallic", 0.65f);
        panel.SetFloat("_Smoothness", 0.68f);

        var accent = new Material(lit) { name = "PlayerAccent_mat" };
        accent.SetColor("_BaseColor", new Color(0.12f, 0.55f, 0.75f));
        accent.EnableKeyword("_EMISSION");
        accent.SetColor("_EmissionColor", new Color(0.14f, 0.82f, 1.05f));   // HDR → Bloom（别太烫，否则翼尖糊成一团白）

        var engine = new Material(lit) { name = "PlayerEngine_mat" };
        engine.SetColor("_BaseColor", new Color(0.9f, 1.0f, 1.0f));
        engine.EnableKeyword("_EMISSION");
        engine.SetColor("_EmissionColor", new Color(0.8f, 2.2f, 2.6f));

        var glass = new Material(lit) { name = "PlayerGlass_mat" };
        glass.SetColor("_BaseColor", new Color(0.10f, 0.28f, 0.42f, 0.42f));
        glass.SetFloat("_Metallic", 0.2f);
        glass.SetFloat("_Smoothness", 0.92f);
        glass.SetFloat("_Surface", 1f);
        glass.SetFloat("_Blend", 0f);
        glass.SetFloat("_SrcBlend", (float)UnityEngine.Rendering.BlendMode.SrcAlpha);
        glass.SetFloat("_DstBlend", (float)UnityEngine.Rendering.BlendMode.OneMinusSrcAlpha);
        glass.SetFloat("_ZWrite", 0f);
        glass.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
        glass.renderQueue = (int)UnityEngine.Rendering.RenderQueue.Transparent;

        foreach (var r in model.GetComponentsInChildren<Renderer>())
        {
            var mats = r.sharedMaterials;
            for (var i = 0; i < mats.Length; i++)
            {
                var n = mats[i] != null ? mats[i].name.ToLowerInvariant() : string.Empty;
                if (n.Contains("glass"))
                {
                    mats[i] = glass;
                }
                else if (n.Contains("engine"))
                {
                    mats[i] = engine;
                }
                else if (n.Contains("accent"))
                {
                    mats[i] = accent;
                }
                else if (n.Contains("panel"))
                {
                    mats[i] = panel;
                }
                else
                {
                    mats[i] = hull;
                }
            }

            r.sharedMaterials = mats;
            r.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            r.receiveShadows = false;
        }
    }

    /// <summary>把尾焰挂在模型的 nozzle_00 / nozzle_01 锚点上（和起飞段同一套 EnginePlume）。</summary>
    private void AttachEnginePlumes(GameObject model)
    {
        var attached = 0;
        foreach (var t in model.GetComponentsInChildren<Transform>())
        {
            if (!t.name.StartsWith("nozzle_"))
            {
                continue;
            }

            EnginePlume.AttachAt(t.parent != null ? t.parent : model.transform, t.localPosition,
                shipRadius > 0f ? shipRadius * 0.35f : 3f,
                new Color(0.75f, 1.7f, 2.2f), new Color(0.35f, 0.75f, 1.0f));
            attached++;
        }

        if (attached == 0)
        {
            EnginePlume.Attach(model, shipRadius > 0f ? shipRadius * 0.9f : 8f,
                new Color(0.75f, 1.7f, 2.2f), new Color(0.35f, 0.75f, 1.0f));
        }
    }

    private void CacheMuzzleAnchors(GameObject model)
    {
        foreach (var t in model.GetComponentsInChildren<Transform>())
        {
            if (t.name.StartsWith("muzzle_"))
            {
                muzzles.Add(t);
            }

            // 座舱罩：第一人称机位就坐在它里面（不这么做，相机会卡在机身/机翼中间，
            // 画面里全是自家零件 —— 编辑器抓图里第一人称只剩两片机翼就是这样来的）
            if (canopySeat == null && t.name.ToLowerInvariant().Contains("canopy"))
            {
                canopySeat = t;
                canopyRenderer = t.GetComponent<Renderer>();
            }
        }
    }

    // ---------------------------------------------------------------- 训练目标

    /// <summary>
    /// 建立训练物件：3 个引导环（第 3 步）→ 3 架靶机（第 4 步）→ 1 扇训练舱门（第 5 步）。
    /// 舱门是给后面剧情埋的伏笔：主角之后要用同一套武器轰开卡死的空间站机库门。
    /// </summary>
    private void BuildTrainingTargets()
    {
        var proto = Resources.Load<Material>("EnergyRing");
        var forward = ship != null ? ship.forward : Vector3.forward;
        var right = ship != null ? ship.right : Vector3.right;
        var up = Vector3.up;
        var origin = ship != null ? ship.position : Vector3.zero;

        // ---- 靶机：三个不同高度/横向偏移的小目标 ----
        for (var i = 0; i < 3; i++)
        {
            // 横向偏移别太大：±34m 在 210m 处就是 ±9°，已经超出辅助瞄准锥，
            // 手游触屏上"要先把机头精确转过去"是很挫败的手感。
            var side = (i - 1) * 20f;
            var dist = 210f + i * 55f;
            var pos = origin + forward * dist + right * side + up * (8f + i * 12f);
            targets.Add(BuildTarget($"靶机 {i + 1}", pos, 7.5f, 3, false, proto, ship));
        }

        // ---- 训练舱门：一块大装甲板（打起来要持续输出）----
        var doorPos = origin + forward * 420f + up * 6f;
        var door = BuildTarget("训练舱门", doorPos, 22f, 14, true, proto, ship);
        targets.Add(door);
        doorAnchor = door.tr;
    }

    private Target BuildTarget(string label, Vector3 pos, float radius, int hp, bool isDoor,
        Material proto, Transform faceTo)
    {
        var go = GameObject.CreatePrimitive(PrimitiveType.Quad);
        go.name = "Target_" + label;
        Destroy(go.GetComponent<Collider>());
        go.transform.position = pos;
        var scale = radius * 2.4f;
        go.transform.localScale = new Vector3(scale, scale, 1f);
        if (faceTo != null)
        {
            go.transform.rotation = Quaternion.LookRotation(faceTo.forward, Vector3.up);
        }

        var mat = proto != null ? new Material(proto) { name = "Target_mat_" + label } : null;
        if (mat != null)
        {
            mat.SetColor("_Color", isDoor ? new Color(1.5f, 0.75f, 0.55f, 1f) : new Color(1.6f, 0.55f, 0.45f, 1f));
            mat.SetFloat("_RingWidth", isDoor ? 0.03f : 0.07f);
            mat.SetFloat("_Pulse", isDoor ? 0.9f : 0.6f);
            mat.SetFloat("_Intensity", isDoor ? 1.4f : 1.2f);
            mat.SetFloat("_Inner", isDoor ? 0.85f : 0.12f);
            go.GetComponent<MeshRenderer>().sharedMaterial = mat;
        }

        var r = go.GetComponent<MeshRenderer>();
        r.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        r.receiveShadows = false;

        return new Target
        {
            tr = go.transform,
            radius = radius,
            hp = hp,
            maxHp = hp,
            isDoor = isDoor,
            mat = mat,
            label = label,
        };
    }

    // ---------------------------------------------------------------- 开火

    private void EnsureEffectMaterial()
    {
        if (tracerMat != null)
        {
            return;
        }

        var shader = Shader.Find("Universal Render Pipeline/Particles/Unlit")
                     ?? Shader.Find("Unlit/Transparent");
        if (shader == null)
        {
            return;
        }

        tracerMat = new Material(shader) { name = "Tracer_mat" };
        tracerMat.color = new Color(0.65f, 1.5f, 2.4f, 1f) * 2.2f;
        if (tracerMat.HasProperty("_BaseColor"))
        {
            tracerMat.SetColor("_BaseColor", new Color(0.65f, 1.5f, 2.4f, 1f) * 2.2f);
        }

        if (tracerMat.HasProperty("_Surface"))
        {
            tracerMat.SetFloat("_Surface", 1f);
            tracerMat.SetFloat("_Blend", 2f);         // Additive
            tracerMat.SetFloat("_SrcBlend", (float)UnityEngine.Rendering.BlendMode.SrcAlpha);
            tracerMat.SetFloat("_DstBlend", (float)UnityEngine.Rendering.BlendMode.One);
            tracerMat.SetFloat("_ZWrite", 0f);
            tracerMat.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
            tracerMat.renderQueue = (int)UnityEngine.Rendering.RenderQueue.Transparent;
        }
    }

    /// <summary>
    /// 机炮：按住连续射击；命中判定用"射线到目标球心的最短距离"，**不用物理碰撞体** ——
    /// 上一轮真机就吃过"引擎剥掉 Collider"的亏，武器链路不能再依赖碰撞体。
    /// </summary>
    private void FireWeapons(float dt)
    {
        EnsureEffectMaterial();

        var wantFire = firingNow
                       || Input.GetKey(KeyCode.F)
                       || Input.GetKey(KeyCode.LeftControl)
                       || Input.GetKey(KeyCode.RightControl);

        // 过热：连续扫射会停火，逼玩家点射（也是给玩家的一条隐性教学）
        if (overheated)
        {
            overheatTimer -= dt;
            if (overheatTimer <= 0f)
            {
                overheated = false;
                weaponHeat = 0f;
            }
        }
        else
        {
            weaponHeat = Mathf.Max(0f, weaponHeat - HeatCoolPerSec * dt);
        }

        fireTimer -= dt;
        if (!wantFire || overheated || fireTimer > 0f || ship == null)
        {
            return;
        }

        fireTimer = FireInterval;
        weaponHeat += HeatPerShot;
        if (weaponHeat >= 100f)
        {
            weaponHeat = 100f;
            overheated = true;
            overheatTimer = OverheatCooldown;
        }

        // 交替从左右炮口出弹，视觉上更像"双炮"
        Vector3 from;
        if (muzzles.Count > 0)
        {
            var m = muzzles[nextMuzzle % muzzles.Count];
            nextMuzzle++;
            from = m.position;
        }
        else
        {
            from = ship.position + ship.forward * (shipRadius * 0.8f);
        }

        // 命中判定：在射向锥里找最近的目标
        var dir = ship.forward;
        Target hit = null;
        var hitDist = float.MaxValue;
        var range = 900f;
        foreach (var t in targets)
        {
            if (!t.alive || t.tr == null)
            {
                continue;
            }

            var toTarget = t.tr.position - from;
            var along = Vector3.Dot(toTarget, dir);
            if (along <= 0f || along > range)
            {
                continue;
            }

            var perp = (toTarget - dir * along).magnitude;
            // 目标半径 + **辅助瞄准锥**：触屏上要玩家把准星精确压在几十米外的小目标上是不现实的，
            // 主流手机射击游戏都给 5°~8° 的吸附。这里按 6.5° 展开成"距离越远容差越大"。
            var assist = Mathf.Tan(8f * Mathf.Deg2Rad) * along;
            if (perp <= t.radius * 0.95f + assist && along < hitDist)
            {
                hit = t;
                hitDist = along;
            }
        }

        var to = hit != null ? hit.tr.position : from + dir * 500f;
        SpawnTracer(from, to);
        fireKick = Mathf.Min(1f, fireKick + 0.5f);

        if (hit != null)
        {
            DamageTarget(hit, DamagePerShot);
        }
    }

    private void DamageTarget(Target t, int damage)
    {
        if (!t.alive)
        {
            return;
        }

        t.hp -= damage;
        t.hitFlash = 0.18f;
        SpawnFlash(t.tr.position, t.radius * 0.55f, 0.16f);

        if (t.hp > 0)
        {
            if (t.mat != null)
            {
                t.mat.SetFloat("_Intensity", 2.6f);   // 受击闪一下
            }

            return;
        }

        t.alive = false;
        if (t.mat != null)
        {
            t.mat.SetFloat("_Intensity", 0f);
        }

        SpawnFlash(t.tr.position, t.radius * 1.8f, 0.45f);
        if (t.tr != null)
        {
            t.tr.gameObject.SetActive(false);
        }

        if (System.Environment.GetEnvironmentVariable("SOLAR_SHOT") == "1")
        {
            Debug.Log($"[Weapon] 已摧毁 {t.label}（剩余：靶机 {AliveTargets(false)} / 舱门 {AliveTargets(true)}）");
        }

        // 打完了就换下一个目标（HUD 标记跟着走）
        if (objective == t)
        {
            objective = null;
        }
    }

    private void SpawnTracer(Vector3 from, Vector3 to)
    {
        if (tracerMat == null)
        {
            return;
        }

        var go = GameObject.CreatePrimitive(PrimitiveType.Quad);
        Destroy(go.GetComponent<Collider>());
        var dir = to - from;
        var len = dir.magnitude;
        go.transform.position = from + dir * 0.5f;
        go.transform.rotation = Quaternion.LookRotation(dir.normalized, Vector3.up);
        go.transform.localScale = new Vector3(0.7f, len, 1f);
        var r = go.GetComponent<MeshRenderer>();
        r.sharedMaterial = tracerMat;
        r.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        r.receiveShadows = false;

        tracers.Add(new Tracer { tr = go.transform, mat = tracerMat, life = 0.12f, maxLife = 0.12f, from = from, to = to });
    }

    private void SpawnFlash(Vector3 pos, float size, float life)
    {
        if (tracerMat == null)
        {
            return;
        }

        var go = GameObject.CreatePrimitive(PrimitiveType.Quad);
        Destroy(go.GetComponent<Collider>());
        go.transform.position = pos;
        go.transform.localScale = Vector3.one * size * 2f;
        var r = go.GetComponent<MeshRenderer>();
        r.sharedMaterial = tracerMat;
        r.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        r.receiveShadows = false;
        tracers.Add(new Tracer { tr = go.transform, mat = tracerMat, life = life, maxLife = life, from = pos, to = pos });
    }

    private void UpdateTracers(float dt)
    {
        for (var i = tracers.Count - 1; i >= 0; i--)
        {
            var t = tracers[i];
            if (t.tr == null)
            {
                tracers.RemoveAt(i);
                continue;
            }

            t.life -= dt;
            if (t.life <= 0f)
            {
                Destroy(t.tr.gameObject);
                tracers.RemoveAt(i);
                continue;
            }

            // 光弹是"朝相机看"的细面片：不这么做，侧面看就是一条纸带
            if (camTransform != null && (t.to - t.from).sqrMagnitude < 0.01f)
            {
                t.tr.rotation = Quaternion.LookRotation(camTransform.forward, Vector3.up);
            }

            var k = t.life / Mathf.Max(0.001f, t.maxLife);
            t.tr.localScale = new Vector3(t.tr.localScale.x, t.tr.localScale.y, t.tr.localScale.z);
            if (k < 0.5f)
            {
                t.tr.localScale *= 0.82f;   // 收细 = 淡出（不做材质实例，省一次 draw 状态切换）
            }
        }
    }

    /// <summary>三个引导环：沿初始航向排开、左右交错，让玩家真的要做一次转向修正。</summary>
    private void BuildRings()
    {
        var proto = Resources.Load<Material>("EnergyRing");
        var forward = ship != null ? ship.forward : Vector3.forward;
        var right = ship != null ? ship.right : Vector3.right;
        var origin = ship != null ? ship.position : Vector3.zero;

        for (var i = 0; i < 3; i++)
        {
            var go = GameObject.CreatePrimitive(PrimitiveType.Quad);
            go.name = "TutorialRing" + i;
            Destroy(go.GetComponent<Collider>());
            var side = (i % 2 == 0 ? 1f : -1f) * 14f;
            // 环之间别隔太远（原来 130m 间隔 + 150m/s 速度，新人第一次基本都会冲过头）
            go.transform.position = origin + forward * (110f + i * 100f) + right * side + Vector3.up * (i * 5f);
            go.transform.localScale = Vector3.one * 42f;

            if (proto != null)
            {
                var mat = new Material(proto) { name = "TutorialRing_mat" + i };
                mat.SetColor("_Color", new Color(0.55f, 1.45f, 1.75f, 1f));
                mat.SetFloat("_RingWidth", 0.07f);
                mat.SetFloat("_Intensity", 1.2f);
                mat.SetFloat("_Pulse", 0.55f);
                mat.SetFloat("_Inner", 0.05f);
                go.GetComponent<MeshRenderer>().sharedMaterial = mat;
            }

            var r = go.GetComponent<MeshRenderer>();
            r.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            r.receiveShadows = false;
            rings.Add(go.transform);
        }
    }

    // ---------------------------------------------------------------- 每帧

    private void Update()
    {
        if (!Active || ship == null || camTransform == null)
        {
            return;
        }

        var dt = Mathf.Min(0.05f, Time.unscaledDeltaTime);
        elapsed += dt;

        ReadInput(dt);
        FlyShip(dt);
        FireWeapons(dt);
        UpdateTracers(dt);
        UpdateCamera(dt);
        UpdateTutorial(dt);
        UpdateHud();
        BillboardRings();
    }

    private void ReadInput(float dt)
    {
        var targetSteer = Vector2.zero;
        var boostNow = Input.GetKey(KeyCode.LeftShift) || Input.GetKey(KeyCode.Space);

        // 自动抓图专用：合成一个"温和右转 + 推进"的输入，让教程能自己往下走，
        // 这样无人值守也能抓到第 2/3 步和引导环标记（SOLAR_AUTOPLAY=1/2 时生效）。
        var auto = System.Environment.GetEnvironmentVariable("SOLAR_AUTOPLAY");
        if (auto == "1" || auto == "2")
        {
            // 自动跑图：朝"当前该去的地方"开（第 3 步是引导环，第 4/5 步是训练目标），
            // 比例控制转向；没有明确目标就轻微摆动。这样无人值守也能把整段教程真跑完。
            Vector3? goal = null;
            if (step == 2 && ringIndex < rings.Count && rings[ringIndex] != null)
            {
                goal = rings[ringIndex].position;
            }
            else if (objective != null && objective.tr != null)
            {
                goal = objective.tr.position;
            }

            if (goal.HasValue && ship != null)
            {
                var local = ship.InverseTransformPoint(goal.Value);
                var yawErr = Mathf.Atan2(local.x, local.z) * Mathf.Rad2Deg;
                var pitchErr = Mathf.Atan2(local.y, Mathf.Max(0.01f, local.z)) * Mathf.Rad2Deg;
                targetSteer = new Vector2(
                    Mathf.Clamp(yawErr / 18f, -1f, 1f),
                    Mathf.Clamp(pitchErr / 18f, -1f, 1f));
            }
            else
            {
                targetSteer = new Vector2(Mathf.Sin(elapsed * 0.35f) * 0.55f, Mathf.Sin(elapsed * 0.2f) * 0.15f);
            }

            boostNow = speed < SpeedCapForStep() * 0.95f;
            steer = Vector2.Lerp(steer, targetSteer, 1f - Mathf.Exp(-SteerSmooth * dt));
            boosting = boostNow;
            firingNow = true;     // 自动跑图时也要把武器教程推下去
            steering = true;      // 否则第 1 步（需要转向手势）永远过不去
            return;
        }

        steering = false;
        for (var i = 0; i < Input.touchCount; i++)
        {
            var touch = Input.GetTouch(i);
            if (touch.position.x > Screen.width * 0.62f)
            {
                continue;
            }

            if (touch.phase == TouchPhase.Began)
            {
                steerFinger = touch.fingerId;
                steerStart = touch.position;
            }
            else if (touch.fingerId == steerFinger &&
                     (touch.phase == TouchPhase.Moved || touch.phase == TouchPhase.Stationary))
            {
                steering = true;
                var delta = touch.position - steerStart;
                var span = Mathf.Max(80f, Screen.width * 0.16f);
                targetSteer = new Vector2(
                    Mathf.Clamp(delta.x / span, -1f, 1f),
                    Mathf.Clamp(delta.y / span, -1f, 1f));
            }
            else if (touch.fingerId == steerFinger && touch.phase == TouchPhase.Ended)
            {
                steerFinger = -1;
            }
        }

        if (Input.GetMouseButton(0) && Input.mousePosition.x < Screen.width * 0.62f)
        {
            if (Input.GetMouseButtonDown(0))
            {
                steerStart = Input.mousePosition;
            }

            steering = true;
            var delta = (Vector2)Input.mousePosition - steerStart;
            var span = Mathf.Max(80f, Screen.width * 0.16f);
            targetSteer = new Vector2(
                Mathf.Clamp(delta.x / span, -1f, 1f),
                Mathf.Clamp(delta.y / span, -1f, 1f));
        }

        var keyYaw = (Input.GetKey(KeyCode.D) || Input.GetKey(KeyCode.RightArrow) ? 1f : 0f)
                     - (Input.GetKey(KeyCode.A) || Input.GetKey(KeyCode.LeftArrow) ? 1f : 0f);
        var keyPitch = (Input.GetKey(KeyCode.S) || Input.GetKey(KeyCode.DownArrow) ? 1f : 0f)
                       - (Input.GetKey(KeyCode.W) || Input.GetKey(KeyCode.UpArrow) ? 1f : 0f);
        if (Mathf.Abs(keyYaw) > 0.01f || Mathf.Abs(keyPitch) > 0.01f)
        {
            targetSteer = Vector2.Lerp(targetSteer, new Vector2(keyYaw, -keyPitch), 0.9f);
            steering = true;
        }

        if ((Input.GetKey(KeyCode.W) || Input.GetKey(KeyCode.UpArrow)))
        {
            boostNow = true;
        }

        if (Input.GetKeyDown(KeyCode.V))
        {
            ToggleView();
        }

        if (Input.GetKeyDown(KeyCode.R))
        {
            ship.position = homePosition;
            ship.rotation = homeRotation;
            speed = 0f;
        }

        boosting = boostNow || boostHeld;
        steer = Vector2.Lerp(steer, targetSteer, 1f - Mathf.Exp(-SteerSmooth * dt));
    }

    private void FlyShip(float dt)
    {
        yaw += steer.x * YawRate * dt;
        pitch = Mathf.Clamp(pitch - steer.y * PitchRate * dt, -70f, 70f);

        // 视觉侧倾：转弯时压坡度（纯 yaw/pitch 会像"平移的摄像机"）
        rollVisual = Mathf.Lerp(rollVisual, -steer.x * 26f, 1f - Mathf.Exp(-4f * dt));
        ship.rotation = Quaternion.Euler(pitch, yaw, rollVisual);

        var cap = SpeedCapForStep();
        if (boosting || step >= 5)
        {
            speed = Mathf.MoveTowards(speed, cap, Accel * dt);
        }
        else
        {
            speed = Mathf.MoveTowards(speed, cap * 0.18f, Drag * dt);
        }

        speed = Mathf.Min(speed, cap);

        ship.position += ship.forward * (speed * dt);

        var offset = ship.position - homePosition;
        if (offset.magnitude > PlayRadius)
        {
            ship.position -= offset.normalized * (offset.magnitude - PlayRadius);
        }
    }

    private void UpdateCamera(float dt)
    {
        var sway = Mathf.Sin(elapsed * 2.1f) * 0.02f + Mathf.Sin(elapsed * 5.3f) * 0.008f;
        // 开火后座：机头轻微上抬 + 相机抖一下（不抖的话机炮像"喷水枪"）
        fireKick = Mathf.Max(0f, fireKick - dt * 6f);
        var kick = fireKick * 0.6f;
        if (mode == ViewMode.FirstPerson)
        {
            // 坐在座舱罩里：优先用模型自带的 canopy 锚点，退而求其次才用"机身尺度估算"
            var seat = canopySeat != null
                ? canopySeat.position + ship.forward * 0.35f + ship.up * 0.30f
                : ship.position + ship.forward * (shipRadius * 0.22f) + ship.up * (shipRadius * 0.30f);
            seat -= ship.forward * kick * 0.35f;
            camTransform.position = Vector3.Lerp(camTransform.position, seat, 1f - Mathf.Exp(-16f * dt));
            var look = ship.rotation * Quaternion.Euler(sway * 40f - kick * 1.6f, sway * 30f + kick * 1.0f, 0f);
            camTransform.rotation = Quaternion.Slerp(camTransform.rotation, look, 1f - Mathf.Exp(-14f * dt));

            // 第一人称下把座舱玻璃收掉：隔着半透明玻璃看出去会糊一层，且近平面会切面
            if (canopyRenderer != null && canopyRenderer.enabled)
            {
                canopyRenderer.enabled = false;
            }
        }
        else
        {
            if (canopyRenderer != null && !canopyRenderer.enabled)
            {
                canopyRenderer.enabled = true;
            }

            // 第三人称：拉远一点、抬高一点，让整条船落在画面下半部（贴太近会只剩两个引擎）
            // 距离同时给一个**绝对下限**：模型包围盒估出来的 radius 一旦偏小（换模型/改缩放都可能），
            // "按 radius 乘系数"就会把相机怼到机身上 —— 真机试玩就是这么翻车的。
            var back = Mathf.Max(shipRadius * 6.8f, 60f);
            var high = Mathf.Max(shipRadius * 2.4f, 18f);
            var offset = ship.position - ship.forward * back + ship.up * high;
            camTransform.position = Vector3.Lerp(camTransform.position, offset, 1f - Mathf.Exp(-6f * dt));
            var look = Quaternion.LookRotation(
                (ship.position + ship.forward * (shipRadius * 4.5f + 40f) - camTransform.position).normalized, Vector3.up);
            look *= Quaternion.Euler(-kick * 1.2f, kick * 0.8f, 0f);
            camTransform.rotation = Quaternion.Slerp(camTransform.rotation, look, 1f - Mathf.Exp(-8f * dt));
        }
    }

    private void BillboardRings()
    {
        for (var i = 0; i < rings.Count; i++)
        {
            if (rings[i] != null && rings[i].gameObject.activeSelf)
            {
                rings[i].rotation = Quaternion.LookRotation(camTransform.forward, Vector3.up);
            }
        }
    }

    private void UpdateTutorial(float dt)
    {
        switch (step)
        {
            case 0:
                // 只看转向量本身：阈值 0.35 已经能滤掉键盘抖动，
                // 再额外要求"手势标志"会让自动演示/外接手柄这类输入源永远过不了这一步。
                steerHeldTime = Mathf.Abs(steer.x) > 0.35f ? steerHeldTime + dt : 0f;
                if (steerHeldTime > 0.6f)
                {
                    SetStep(1);
                }

                break;
            case 1:
                if (speed >= 60f)
                {
                    SetStep(2);
                }

                break;
            case 2:
                if (ringIndex >= rings.Count)
                {
                    SetStep(3);
                }

                break;
            case 3:
                // 打光 3 架靶机
                if (AliveTargets(isDoor: false) == 0)
                {
                    SetStep(4);
                }

                break;
            case 4:
                // 打穿训练舱门
                if (AliveTargets(isDoor: true) == 0)
                {
                    SetStep(5);
                }

                break;
        }

        if (step == 2 && ringIndex < rings.Count)
        {
            var ring = rings[ringIndex];
            // 判定半径给到 30m（环半径 21m）：新人擦着环边过也算数，
            // 教程要的是"学会对准 + 靠近"，不是考驾照。
            if (ring != null && Vector3.Distance(ship.position, ring.position) < 30f)
            {
                ring.gameObject.SetActive(false);
                ringIndex++;
                if (ringIndex >= rings.Count)
                {
                    SetStep(3);
                }
            }
        }

        // HUD 的"当前目标"：第 4 步指靶机、第 5 步指舱门
        if (step == 3 || step == 4)
        {
            var wantDoor = step == 4;
            if (objective == null || !objective.alive || objective.isDoor != wantDoor)
            {
                objective = null;
                foreach (var t in targets)
                {
                    if (t.alive && t.isDoor == wantDoor && t.tr != null)
                    {
                        objective = t;
                        break;
                    }
                }
            }
        }
        else
        {
            objective = null;
        }
    }

    private int AliveTargets(bool isDoor)
    {
        var n = 0;
        foreach (var t in targets)
        {
            if (t.alive && t.isDoor == isDoor)
            {
                n++;
            }
        }

        return n;
    }

    /// <summary>离行星表面的高度（世界单位）。找不到行星就退回"离出生点的高度"。</summary>
    private static Bounds ComputeLocalBounds(GameObject go)
    {
        var renderers = go.GetComponentsInChildren<Renderer>();
        if (renderers.Length == 0)
        {
            return new Bounds(Vector3.zero, Vector3.one);
        }

        var b = renderers[0].bounds;
        for (var i = 1; i < renderers.Length; i++)
        {
            b.Encapsulate(renderers[i].bounds);
        }

        var t = go.transform;
        var center = t.InverseTransformPoint(b.center);
        var size = t.InverseTransformVector(b.size);
        size = new Vector3(Mathf.Abs(size.x), Mathf.Abs(size.y), Mathf.Abs(size.z));
        return new Bounds(center, size);
    }

    private float AltitudeAboveSurface()
    {
        if (planetTransform == null)
        {
            planetTransform = GameObject.Find("Planet")?.transform;
            if (planetTransform != null)
            {
                // 项目约定：行星是半径 0.5 的球，缩放 = 直径（见 AutoQualityTuner 的大气参数）
                planetRadius = planetTransform.localScale.x * 0.5f;
            }
        }

        if (planetTransform == null || planetRadius <= 0f)
        {
            return ship.position.y - homePosition.y;
        }

        return (ship.position - planetTransform.position).magnitude - planetRadius;
    }

    private void SetStep(int value)
    {
        step = Mathf.Clamp(value, 0, StepTitles.Length - 1);
        steerHeldTime = 0f;

        // ⚠️ 进入"穿环"这一步时**重新摆放**引导环到机头前方。
        // 原因：前两步（转向/加速）玩家是直线加速的，等他到第 3 步时往往已经冲过了固定摆位的环，
        // HUD 一上来就提示"目标在身后" —— 真机试玩就是这样，新人会直接懵。
        if (step == 2)
        {
            LayoutRingsAhead();
        }

        // 同理：进入"轰舱门"这一步时把舱门摆到机头前方。
        // 玩家在第 4 步是追着靶机打的，方向很随意，舱门如果留在原地就可能在身后几千度之外。
        if (step == 4 && doorAnchor != null && ship != null)
        {
            doorAnchor.position = ship.position + ship.forward * 330f + Vector3.up * 8f;
            var look = Quaternion.LookRotation(ship.forward, Vector3.up);
            doorAnchor.rotation = look;
        }

        if (cockpit != null)
        {
            cockpit.StatusLine = StepTitles[step];
        }

        // 自动抓图时把步骤流转打进日志：不依赖截图就能确认教程能不能被走完
        if (System.Environment.GetEnvironmentVariable("SOLAR_SHOT") == "1")
        {
            Debug.Log($"[Tutorial] 进入 {StepTitles[step]}");
        }
    }

    /// <summary>把三个引导环重新摆到当前机头前方（左右交错），并复位计数与可见性。</summary>
    private void LayoutRingsAhead()
    {
        if (ship == null || rings.Count == 0)
        {
            return;
        }

        var forward = ship.forward;
        var right = ship.right;
        var origin = ship.position;
        for (var i = 0; i < rings.Count; i++)
        {
            if (rings[i] == null)
            {
                continue;
            }

            var side = (i % 2 == 0 ? 1f : -1f) * 14f;
            rings[i].position = origin + forward * (110f + i * 100f) + right * side + Vector3.up * (i * 5f);
            rings[i].gameObject.SetActive(true);
        }

        ringIndex = 0;
    }

    private void UpdateHud()
    {
        if (cockpit == null)
        {
            return;
        }

        // ⚠️ 高度必须是"离行星表面的高度"，不是世界 Y 坐标。
        // 上一版直接写 ship.position.y，船飞到行星上方后世界 Y 是负的 → HUD 显示负高度。
        cockpit.Altitude = HudScale.AltitudeMeters(AltitudeAboveSurface());
        cockpit.Speed = speed;
        cockpit.Thrust = Mathf.Clamp01(speed / MaxSpeed);
        cockpit.ShieldPct = 100f;
        cockpit.Visible = mode == ViewMode.FirstPerson;
    }

    public void ToggleView()
    {
        mode = mode == ViewMode.FirstPerson ? ViewMode.ThirdPerson : ViewMode.FirstPerson;
        if (cockpit != null)
        {
            cockpit.Visible = mode == ViewMode.FirstPerson;
        }
    }

    // ---------------------------------------------------------------- UI

    /// <summary>OnGUI 里的「推进」按钮用 RepeatButton 实现"按住生效"，这里存它的状态。</summary>
    private bool boostHeld;

    private void EnsureStyles()
    {
        if (big != null)
        {
            return;
        }

        big = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(Screen.height * 0.032f) };
        body = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(Screen.height * 0.024f) };
        small = new GUIStyle(GUI.skin.label) { fontSize = Mathf.RoundToInt(Screen.height * 0.019f) };
    }

    private void OnGUI()
    {
        if (!Active)
        {
            return;
        }

        EnsureStyles();
        DrawTutorialBanner();
        DrawTouchControls();
        DrawNextRingMarker();
        DrawReticle();
        DrawObjectiveMarker();
        DrawTelemetry();
    }

    /// <summary>准星：无论第一/第三人称都画在屏幕中心（武器是"对着机头前方"打的，准星必须固定）。</summary>
    private void DrawReticle()
    {
        if (step < 3)
        {
            return;
        }

        var cx = Screen.width * 0.5f;
        var cy = Screen.height * 0.5f;
        var len = Screen.height * 0.022f;
        var thick = Mathf.Max(2f, Screen.height * 0.0035f);
        var col = overheated ? new Color(1f, 0.45f, 0.35f) : new Color(0.55f, 0.95f, 1f);
        GUI.color = col;
        GUI.DrawTexture(new Rect(cx - thick * 0.5f, cy - len, thick, len), Texture2D.whiteTexture);
        GUI.DrawTexture(new Rect(cx - thick * 0.5f, cy + thick, thick, len), Texture2D.whiteTexture);
        GUI.DrawTexture(new Rect(cx - len, cy - thick * 0.5f, len, thick), Texture2D.whiteTexture);
        GUI.DrawTexture(new Rect(cx + thick, cy - thick * 0.5f, len, thick), Texture2D.whiteTexture);
        GUI.color = Color.white;
    }

    /// <summary>当前目标标记：方框 + 距离 + 血条。没有它，触屏上根本不知道该打哪个。</summary>
    private void DrawObjectiveMarker()
    {
        if (objective == null || !objective.alive || objective.tr == null || cam == null)
        {
            return;
        }

        var sp = cam.WorldToScreenPoint(objective.tr.position);
        var dist = Vector3.Distance(ship.position, objective.tr.position);
        if (sp.z <= 0f)
        {
            GUI.Label(new Rect(Screen.width * 0.5f - 160f, Screen.height * 0.28f, 320f, 40f),
                objective.label + " 在身后，掉头", body);
            return;
        }

        var x = Mathf.Clamp(sp.x, 80f, Screen.width - 80f);
        var y = Mathf.Clamp(Screen.height - sp.y, 80f, Screen.height - 80f);
        var box = new Rect(x - 46f, y - 46f, 92f, 92f);
        GUI.color = new Color(1f, 0.72f, 0.45f, 0.9f);
        GUI.Box(box, GUIContent.none);
        GUI.color = Color.white;
        GUI.Label(new Rect(box.x - 40f, box.y - 36f, box.width + 80f, 30f), objective.label, small);
        GUI.Label(new Rect(box.x, box.yMax + 2f, box.width, 30f), $"{dist:F0} m", small);

        // 血条（靶机 3 格、舱门 14 格 → 统一成百分比更直观）
        var hp = Mathf.Clamp01(objective.hp / (float)Mathf.Max(1, objective.maxHp));
        var barBg = new Rect(box.x - 30f, box.yMax + 30f, 152f, 10f);
        GUI.color = new Color(0.15f, 0.18f, 0.22f);
        GUI.DrawTexture(barBg, Texture2D.whiteTexture);
        GUI.color = new Color(0.95f, 0.45f, 0.35f);
        GUI.DrawTexture(new Rect(barBg.x, barBg.y, barBg.width * hp, barBg.height), Texture2D.whiteTexture);
        GUI.color = Color.white;
    }

    private void DrawTutorialBanner()
    {
        var w = Screen.width * 0.52f;
        var rect = new Rect((Screen.width - w) * 0.5f, Screen.height * 0.035f, w, Screen.height * 0.125f);
        GUI.Box(rect, GUIContent.none);
        GUI.Label(new Rect(rect.x + 16f, rect.y + 6f, rect.width - 32f, rect.height * 0.46f), StepTitles[step], big);
        GUI.Label(new Rect(rect.x + 16f, rect.y + rect.height * 0.50f, rect.width - 32f, rect.height * 0.46f),
            StepHints[step], small);
    }

    private void DrawTouchControls()
    {
        var size = Mathf.Min(Screen.height * 0.22f, Screen.width * 0.14f);
        var br = new Rect(Screen.width - size - 42f, Screen.height - size - 42f, size, size);
        var prev = GUI.color;
        GUI.color = boosting ? new Color(0.55f, 0.95f, 1f) : new Color(0.78f, 0.86f, 0.95f);
        boostHeld = GUI.RepeatButton(br, "推进", GUI.skin.button);
        GUI.color = prev;

        GUI.Label(new Rect(br.x - 10f, br.y - Screen.height * 0.038f, size + 20f, Screen.height * 0.04f),
            $"{speed:F0} m/s", small);

        // 开火按钮（第 4 步起才出现）：放在推进按钮上方，右手拇指够得到
        if (step >= 3)
        {
            var fw = size * 0.78f;
            var fr = new Rect(br.x + (size - fw) * 0.5f, br.y - fw - Screen.height * 0.055f, fw, fw);
            GUI.color = overheated ? new Color(0.6f, 0.35f, 0.32f)
                : (firingNow ? new Color(1f, 0.65f, 0.45f) : new Color(0.95f, 0.55f, 0.42f));
            firingNow = GUI.RepeatButton(fr, overheated ? "过热" : "开火", GUI.skin.button);
            GUI.color = prev;

            // 热量条：让"点射"这件事看得见
            var heatBg = new Rect(fr.x, fr.y - 16f, fr.width, 10f);
            GUI.color = new Color(0.15f, 0.18f, 0.22f);
            GUI.DrawTexture(heatBg, Texture2D.whiteTexture);
            GUI.color = overheated ? new Color(1f, 0.4f, 0.35f) : new Color(1f, 0.8f, 0.35f);
            GUI.DrawTexture(new Rect(heatBg.x, heatBg.y, heatBg.width * Mathf.Clamp01(weaponHeat / 100f), heatBg.height),
                Texture2D.whiteTexture);
            GUI.color = Color.white;
        }
        else
        {
            firingNow = false;
        }

        if (step == 0)
        {
            GUI.Label(new Rect(30f, Screen.height - Screen.height * 0.14f, Screen.width * 0.34f, Screen.height * 0.10f),
                "在这半屏拖动转向", body);
        }

        if (GUI.Button(new Rect(Screen.width - 210f, Screen.height * 0.035f, 170f, 52f), "切换视角"))
        {
            ToggleView();
        }
    }

    /// <summary>下一个引导环的屏幕标记（方位 + 距离）。没有它，触屏上很难找到环在哪。</summary>
    private void DrawNextRingMarker()
    {
        if (step != 2 || ringIndex >= rings.Count || rings[ringIndex] == null || cam == null)
        {
            return;
        }

        var ring = rings[ringIndex];
        var sp = cam.WorldToScreenPoint(ring.position);
        var dist = Vector3.Distance(ship.position, ring.position);
        if (sp.z <= 0f)
        {
            GUI.Label(new Rect(Screen.width * 0.5f - 140f, Screen.height * 0.5f, 280f, 40f), "目标在身后，掉头", body);
            return;
        }

        var x = Mathf.Clamp(sp.x, 70f, Screen.width - 70f);
        var y = Mathf.Clamp(Screen.height - sp.y, 70f, Screen.height - 70f);
        var box = new Rect(x - 55f, y - 55f, 110f, 110f);
        GUI.color = new Color(0.55f, 0.95f, 1f, 0.85f);
        GUI.Box(box, GUIContent.none);
        GUI.color = Color.white;
        GUI.Label(new Rect(box.x - 20f, box.y - 34f, box.width + 40f, 30f), $"引导环 {ringIndex + 1}/3", small);
        GUI.Label(new Rect(box.x, box.yMax + 2f, box.width, 30f), $"{dist:F0} m", small);
    }

    private void DrawTelemetry()
    {
        var fps = 1f / Mathf.Max(0.0001f, Time.unscaledDeltaTime);
        var lines = $"FPS {fps:F0}\n速度 {speed:F0} m/s\n" +
                    $"高度 {HudScale.FormatAltitude(HudScale.AltitudeMeters(AltitudeAboveSurface()))}\n" +
                    (mode == ViewMode.FirstPerson ? "视角 第一人称" : "视角 第三人称");
        GUI.Label(new Rect(34f, Screen.height * 0.035f, 280f, Screen.height * 0.26f), lines, body);
    }
}
