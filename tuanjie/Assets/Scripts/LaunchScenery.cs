using System.Collections.Generic;
using UnityEngine;

/// <summary>
/// 起飞场景的"参照物三件套"（对照用户提供的 COD13 升空参考 + 无人深空的地表→轨道连续性）：
///
///   1) **城市与山脊** —— 升空必须有参照物才看得出在动。建筑合并成 2 个网格（2 个 drawcall），
///      带自发光（黄昏城市灯火），远处地形向上抬成山脊，给出"我在一颗行星上"的尺度。
///   2) **云层** —— 5 层滚动面片（3000m 级），相机从 600m 的爬升里一层层穿过去；
///      穿云之后云层淡出，交给黑色太空（和天空盒的插值对齐）。
///   3) **舰队同时升空** —— 旗舰从头顶掠过（COD13 的标志性镜头）+ 两艘远景舰，
///      尾流复用 PlumeColumn，**不起尘**：地面只用一圈圈能量涟漪（EnergyRing）代替尘土。
///
/// 全部程序化生成、全部挂在 groundRoot 下 —— 演出结束 LaunchSequence 一把 SetActive(false) 收工。
/// </summary>
public class LaunchScenery : MonoBehaviour
{
    public delegate float HeightAt(float x, float z);

    private class Ship
    {
        public Transform root;
        public GameObject body;
        public Vector3 from;
        public Vector3 to;
        public float startTime;
        public float travel;
        public float yPow;
        public float groundY;
        public bool pace;        // 升空后改为"跟着镜头并肩飞"：贯穿全片的视觉母题（千问建议）
        public float paceSide;   // 侧向偏移（米，负=左侧）
        public Transform ripple;
        public Material rippleMat;
    }

    private HeightAt heightAt;
    private Transform root;
    private float t;
    private bool active;

    private readonly List<Transform> cloudDecks = new List<Transform>();
    private readonly List<Material> cloudMats = new List<Material>();
    private readonly List<float> cloudBaseOpacity = new List<float>();
    private readonly List<Ship> ships = new List<Ship>();

    private static readonly Color WarmLight = new Color(1.0f, 0.74f, 0.42f, 1f);
    private static readonly Color CoolLight = new Color(0.48f, 0.86f, 1.0f, 1f);

    public void Begin(Transform parent, HeightAt height)
    {
        heightAt = height;
        root = new GameObject("LaunchScenery").transform;
        root.SetParent(parent, false);

        BuildCity();
        BuildClouds();
        BuildFleet();
        active = true;
    }

    public void Stop()
    {
        active = false;
    }

    /// <summary>相机是否夹在某层云里（0-1）。LaunchSequence 用它触发"出云眩光"。</summary>
    public float InsideCloud { get; private set; }

    private readonly List<float> cloudHollow = new List<float>();

    public void Tick(float dt)
    {
        if (!active)
        {
            return;
        }

        t += dt;
        UpdateClouds();
        UpdateFleet();
    }

    // ---------------------------------------------------------------- 城市 / 山脊

    private void BuildCity()
    {
        var warm = new MeshBuilder();
        var cool = new MeshBuilder();
        var rnd = new System.Random(20260913);

        // 起飞台：一圈带发光边缘的平台（脚下有东西，才有"站在星球上"的实感）
        var padMat = LitMaterial(new Color(0.10f, 0.11f, 0.13f), new Color(0.30f, 0.70f, 0.95f) * 0.12f);
        var pad = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
        pad.name = "LaunchPad";
        pad.transform.SetParent(root, false);
        pad.transform.position = new Vector3(0f, heightAt(0f, 0f) + 0.6f, 0f);
        pad.transform.localScale = new Vector3(86f, 1.2f, 86f);
        pad.GetComponent<MeshRenderer>().sharedMaterial = padMat;
        Destroy(pad.GetComponent<Collider>());

        // 建筑群：环形分布，避开起飞台正下方。
        // 距离必须够远（400m 起）：上一版从 190m 开始、楼高 330m，镜头贴地时整屏都是"发光积木"。
        for (var i = 0; i < 150; i++)
        {
            var a = (float)rnd.NextDouble() * Mathf.PI * 2f;
            var d = 420f + (float)rnd.NextDouble() * 1900f;
            var x = Mathf.Cos(a) * d;
            var z = Mathf.Sin(a) * d;
            var spire = rnd.NextDouble() < 0.07;
            var w = 22f + (float)rnd.NextDouble() * 46f;
            var dep = 22f + (float)rnd.NextDouble() * 46f;
            var h = spire ? 130f + (float)rnd.NextDouble() * 150f : 16f + (float)rnd.NextDouble() * 62f;
            var gy = heightAt(x, z);

            var target = rnd.NextDouble() < 0.55 ? warm : cool;
            target.Box(new Vector3(x, gy + h * 0.5f, z), new Vector3(w, h, dep),
                Quaternion.Euler(0f, (float)rnd.NextDouble() * 360f, 0f));

            if (spire)
            {
                target.Box(new Vector3(x, gy + h + 22f, z), new Vector3(w * 0.35f, 44f, dep * 0.35f),
                    Quaternion.Euler(0f, (float)rnd.NextDouble() * 360f, 0f));
            }
        }

        // 自发光只给一点点：上一版给到 0.9 倍，整座城市像一片自发光塑料板
        AddMergedMesh("CityWarm", warm, LitMaterial(new Color(0.09f, 0.095f, 0.12f), WarmLight * 0.22f));
        AddMergedMesh("CityCool", cool, LitMaterial(new Color(0.085f, 0.10f, 0.13f), CoolLight * 0.20f));
    }

    private void AddMergedMesh(string name, MeshBuilder builder, Material material)
    {
        if (builder.IsEmpty)
        {
            return;
        }

        var go = new GameObject(name);
        go.transform.SetParent(root, false);
        go.AddComponent<MeshFilter>().mesh = builder.Build(name + "Mesh");
        var renderer = go.AddComponent<MeshRenderer>();
        renderer.sharedMaterial = material;
        renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        renderer.receiveShadows = false;
    }

    // ---------------------------------------------------------------- 云层

    private void BuildClouds()
    {
        var prototype = Resources.Load<Material>("CloudLayer");
        if (prototype == null)
        {
            Debug.LogWarning("[Scenery] 找不到 CloudLayer 材质资产，跳过云层");
            return;
        }

        // 关键：噪声阈值要高、要"团块化"。上一版阈值 0.5 左右 = 几乎全屏覆盖，
        // 5 层叠起来就是一层均匀灰雾，既不像云也把天空和地面全糊掉了。
        var textures = new[]
        {
            BuildCloudTexture(1319, 2.4f, 0.52f),
            BuildCloudTexture(7717, 1.9f, 0.50f),
            BuildCloudTexture(4241, 3.0f, 0.54f),
        };

        // 高度都落在"爬升 620m"的范围内 —— 要真的穿过去，而不是只从旁边看
        var heights = new[] { 200f, 380f, 620f, 950f };
        // 面片必须铺得很大：小面片（5km）从下面看，边缘会在地平线上方压出一条**直线**，
        // 读起来像"天上多了一条地平线"。铺到 12km 级之后，边缘跑出可视范围，只剩云本身。
        var sizes = new[] { 16000f, 15000f, 13000f, 12000f };
        // 不透明度要够（0.5~0.85）：云才像云。之前为了躲"糊成一片"压到 0.2，结果云几乎看不见 ——
        // 那个问题的真正原因是噪声阈值太低（全屏覆盖），不是不透明度。
        var opacities = new[] { 0.75f, 0.64f, 0.54f, 0.45f };

        for (var i = 0; i < heights.Length; i++)
        {
            var go = GameObject.CreatePrimitive(PrimitiveType.Quad);
            go.name = $"CloudDeck{i}";
            go.transform.SetParent(root, false);
            go.transform.position = new Vector3(0f, heightAt(0f, 0f) + heights[i], 0f);
            go.transform.rotation = Quaternion.Euler(90f, i * 37f, 0f);   // 水平铺开
            go.transform.localScale = new Vector3(sizes[i], sizes[i], 1f);
            Destroy(go.GetComponent<Collider>());

            var material = new Material(prototype) { name = $"CloudDeck{i}_mat" };
            material.mainTexture = textures[i % textures.Length];
            material.SetColor("_Tint", Color.Lerp(new Color(0.96f, 0.93f, 0.90f), new Color(0.84f, 0.88f, 0.97f),
                i / (float)(heights.Length - 1)));
            // 双面受光：从下往上看是夕阳染的暖底，从上往下看是太阳打亮的白顶。
            // 参考视频 30-80s 的云全是这个结构；单色云是"纸片感"的主因之一。
            material.SetColor("_TopTint", new Color(0.95f, 0.97f, 1.00f));
            material.SetColor("_BottomTint", Color.Lerp(new Color(0.85f, 0.55f, 0.36f),
                new Color(0.72f, 0.62f, 0.58f), i / (float)(heights.Length - 1)));
            material.SetFloat("_Opacity", opacities[i]);
            material.SetFloat("_EdgeSoft", 0.7f);
            material.SetFloat("_Contrast", 2.4f + i * 0.2f);

            var renderer = go.GetComponent<MeshRenderer>();
            renderer.sharedMaterial = material;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            renderer.receiveShadows = false;

            cloudDecks.Add(go.transform);
            cloudMats.Add(material);
            cloudBaseOpacity.Add(opacities[i]);
            cloudHollow.Add(0f);
        }

        BuildPlumePillars();
    }

    /// <summary>
    /// 参考视频 30-50s 的招牌画面：数条**竖在天里的尾焰柱**（先起飞的舰留下的），
    /// 相机爬升时从旁边擦过去 = 最强的高度参照。柱体固定在世界空间，不跟相机走。
    /// </summary>
    private void BuildPlumePillars()
    {
        var proto = Resources.Load<Material>("PlumeColumn");
        if (proto == null)
        {
            return;
        }

        // 真机上 CreatePrimitive 可能因引擎剥掉 MeshCollider 而抛异常：兜住它，
        // 最坏情况是"少几条尾焰柱"，不能让整个云层构建流程连带失败。
        try
        {
            BuildPlumePillarsInternal(proto);
        }
        catch (System.Exception e)
        {
            Debug.LogWarning("[Scenery] 尾焰柱创建失败（忽略）：" + e.Message);
        }
    }

    private void BuildPlumePillarsInternal(Material proto)
    {
        var spots = new[]
        {
            new Vector3(260f, 0f, 900f), new Vector3(-420f, 0f, 780f),
            new Vector3(680f, 0f, 1500f), new Vector3(-900f, 0f, 1600f),
            new Vector3(60f, 0f, 2100f),
        };

        for (var i = 0; i < spots.Length; i++)
        {
            var cone = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            cone.name = "PlumePillar" + i;
            cone.transform.SetParent(root, false);
            Destroy(cone.GetComponent<Collider>());
            var h = 1100f + i * 120f;
            cone.transform.position = new Vector3(spots[i].x, heightAt(spots[i].x, spots[i].z) + h * 0.5f, spots[i].z);
            cone.transform.localScale = new Vector3(26f + i * 6f, h * 0.5f, 26f + i * 6f);

            var mat = new Material(proto) { name = cone.name + "_mat" };
            // 本项目设定是能量尾流：冷白-青，不用化学火箭的橙
            mat.SetColor("_CoreColor", new Color(0.85f, 1.65f, 2.10f, 1f));
            mat.SetColor("_EdgeColor", new Color(0.45f, 0.95f, 1.35f, 1f));
            mat.SetFloat("_Intensity", 0.85f);
            mat.SetFloat("_FadePower", 0.55f);    // 柱身上下都亮（不是喷口衰减型）
            mat.SetFloat("_ScrollSpeed", 0.7f);
            var renderer = cone.GetComponent<MeshRenderer>();
            renderer.sharedMaterial = mat;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            renderer.receiveShadows = false;
        }
    }

    private void UpdateClouds()
    {
        // 各层不同速度横向漂移（风），并随天空变黑淡出
        // 云层淡出跟着新的时间轴走（起飞后 21s 开始、29s 淡完）
        // 云顶之海要留到出大气前一刻（参考视频 80s 脚下还有云海），不能 21s 就淡完
        var fade = 1f - Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(26f, 31.5f, t));

        // 相机夹在某层云里时把该层临时掏空并触发眩光：
        // 否则"坐在云里"会持续好几秒、整屏灰糊（上一版抓图 t=23-33 的观感）
        var cam = Camera.main;
        var camY = cam != null ? cam.transform.position.y : 0f;
        var inside = 0f;
        for (var d = 0; d < cloudDecks.Count; d++)
        {
            if (cloudDecks[d] == null)
            {
                continue;
            }

            var gap = Mathf.Abs(camY - cloudDecks[d].position.y);
            // ⚠️ Mathf.SmoothStep(from,to,t) 是把 from→to 按 t 插值（返回 25~70 之间的值），
            // 不是"以 25/70 为边界的 0→1 过渡"。写成 SmoothStep(25,70,gap) 时，相机离云一远
            // 就得到 w = 1-70 = -69 → 不透明度被乘到 42、眩光 -62 → 云变成**不透明纯黑**，
            // 整屏被一块噪声边缘的黑盖住（抓图里 12~18s 那片黑就是它）。
            var w = 1f - Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(25f, 70f, gap));
            inside = Mathf.Max(inside, w);
            cloudHollow[d] = w;
        }

        InsideCloud = inside;

        for (var i = 0; i < cloudMats.Count; i++)
        {
            var speed = 0.00035f * (1f + i * 0.35f);
            cloudMats[i].SetTextureOffset("_MainTex", new Vector2(t * speed, t * speed * 0.4f));
            var hollow = i < cloudHollow.Count ? cloudHollow[i] : 0f;
            cloudMats[i].SetFloat("_Opacity", cloudBaseOpacity[i] * fade * (1f - 0.8f * hollow));
            cloudMats[i].SetFloat("_Glare", hollow * 0.9f);

            if (cloudDecks[i] != null && cloudDecks[i].gameObject.activeSelf != fade > 0.01f)
            {
                cloudDecks[i].gameObject.SetActive(fade > 0.01f);
            }
        }
    }

    private static Texture2D BuildCloudTexture(int seed, float scale, float threshold)
    {
        const int size = 192;
        var tex = new Texture2D(size, size, TextureFormat.RGBA32, false)
        {
            wrapMode = TextureWrapMode.Clamp,
            filterMode = FilterMode.Bilinear,
            name = "CloudNoise",
        };

        var offset = seed % 997;
        var pixels = new Color32[size * size];
        for (var y = 0; y < size; y++)
        {
            for (var x = 0; x < size; x++)
            {
                var u = x / (float)size;
                var v = y / (float)size;
                var n = 0f;
                var amp = 1f;
                var total = 0f;
                var f = scale;
                for (var octave = 0; octave < 4; octave++)
                {
                    n += Mathf.PerlinNoise(offset + u * f, offset + v * f) * amp;
                    total += amp;
                    amp *= 0.5f;
                    f *= 2.03f;
                }

                n /= total;

                // 4 层平均之后噪声方差很小（大多落在 0.45~0.55），直接卡阈值会"一张云都出不来"：
                // 先拉对比度把分布摊开，再用很窄的渐变带推到满 alpha。
                n = Mathf.Clamp01((n - 0.5f) * 2.8f + 0.5f);
                var a = Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(threshold, threshold + 0.10f, n));
                pixels[y * size + x] = new Color32(255, 255, 255, (byte)(Mathf.Clamp01(a) * 255f));
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);

        // 自检：覆盖率太低 = 云看不见（这个坑踩过一次，留一行日志省得下次再猜）
        var covered = 0;
        for (var i = 0; i < pixels.Length; i++)
        {
            if (pixels[i].a > 128)
            {
                covered++;
            }
        }

        Debug.Log($"[Scenery] 云噪声 seed={seed} 覆盖率={covered * 100f / pixels.Length:F1}%");
        return tex;
    }

    // ---------------------------------------------------------------- 舰队

    private void BuildFleet()
    {
        var plumeProto = Resources.Load<Material>("PlumeColumn");
        var ringProto = Resources.Load<Material>("EnergyRing");

        // 1 号旗舰：从右侧"斜着压过去"，高度晚一步才起来（yPow）。
        //    不能走镜头正上方 —— 抬头角只有 30°，飞过顶就等于飞出画面（上一版就是只剩一小截船影）。
        // 航线要压在镜头正前方偏一点：之前 x=700 起飞点让旗舰跑到了座舱框外面，窗口里看不到它
        // 起点提前到 2.5s：混元4 指出的第一个结构性缺失就是"0-7.5s 画面里没有会动的巨物，
        // 天际线是静的，既给不了尺度也给不了压力" —— 让登机段的背景里就有一艘巨舰在紧急升空。
        AddShip(new Vector3(320f, 100f, 2200f), new Vector3(460f, 2800f, -600f), 2.5f, 16f, 2.4f, 1.6f, plumeProto, ringProto);
        // 2/3 号：远景同时升空，给"舰队紧急升空"的规模感（距离够远才不会变成巨物贴脸）
        AddShip(new Vector3(1500f, 110f, 2600f), new Vector3(1650f, 3000f, 3300f), 9.5f, 18f, 1.3f, 1f, plumeProto, ringProto);
        AddShip(new Vector3(-1700f, 100f, 2800f), new Vector3(-1800f, 3200f, 3500f), 11.5f, 18f, 1.2f, 1f, plumeProto, ringProto);
    }

    private void AddShip(Vector3 from, Vector3 to, float startTime, float travel, float scale, float yPow,
        Material plumeProto, Material ringProto)
    {
        from.y += heightAt(from.x, from.z);
        to.y += heightAt(0f, 0f);

        var shipRoot = new GameObject("FleetShip").transform;
        shipRoot.SetParent(root, false);
        shipRoot.position = from;

        var ship = new Ship
        {
            root = shipRoot,
            from = from,
            to = to,
            startTime = startTime,
            travel = travel,
            yPow = yPow,
            groundY = from.y,
        };

        // 旗舰（第一艘）负责"贯穿全片"：升空后跟到镜头侧上方，一路陪到太空
        if (ships.Count == 0)
        {
            ship.pace = true;
            ship.paceSide = -190f;
        }

        BuildHull(shipRoot, scale);

        // 尾流：3 个喷口，复用 PlumeColumn（加性 + HDR → Bloom 出光）
        if (plumeProto != null)
        {
            for (var i = 0; i < 3; i++)
            {
                var plume = new GameObject($"Plume{i}");
                plume.transform.SetParent(shipRoot, false);
                plume.transform.localPosition = new Vector3((i - 1) * 30f * scale, 0f, -150f * scale);
                plume.transform.localRotation = Quaternion.Euler(0f, 180f, 0f);   // 锥体朝船尾

                var material = new Material(plumeProto) { name = $"FleetPlume{i}_mat" };
                material.SetColor("_CoreColor", new Color(0.70f, 1.90f, 2.40f, 1f));
                material.SetColor("_EdgeColor", new Color(0.38f, 0.85f, 1.25f, 1f));
                material.SetFloat("_Intensity", 0.8f);

                // 锥底半径别太大：从侧面看过去，锥口会变成一个又圆又亮的实心盘（上一版就是这样）
                plume.AddComponent<MeshFilter>().mesh = BuildConeMesh(20, 5.2f * scale, 1.4f * scale, 1f);
                var renderer = plume.AddComponent<MeshRenderer>();
                renderer.sharedMaterial = material;
                renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
                renderer.receiveShadows = false;
                plume.transform.localScale = new Vector3(1f, 1f, 230f * scale);
            }
        }

        ship.body = shipRoot.gameObject;
        shipRoot.gameObject.SetActive(false);
        ships.Add(ship);

        // 地面能量涟漪（取代扬尘）
        if (ringProto != null)
        {
            var ring = GameObject.CreatePrimitive(PrimitiveType.Quad);
            ring.name = "EnergyRing";
            ring.transform.SetParent(root, false);
            ring.transform.position = new Vector3(from.x, from.y - 6f, from.z);
            ring.transform.rotation = Quaternion.Euler(90f, 0f, 0f);
            ring.transform.localScale = new Vector3(900f * scale, 900f * scale, 1f);
            Destroy(ring.GetComponent<Collider>());

            var material = new Material(ringProto) { name = "EnergyRing_mat" };
            material.SetColor("_Color", new Color(0.5f, 1.25f, 1.6f, 1f));
            material.SetFloat("_Intensity", 0.9f);
            material.SetFloat("_RingWidth", 0.045f);
            ring.GetComponent<MeshRenderer>().sharedMaterial = material;
            ring.GetComponent<MeshRenderer>().shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            ring.SetActive(false);

            ship.ripple = ring.transform;
            ship.rippleMat = material;
        }
    }

    private void BuildHull(Transform parent, float scale)
    {
        // 优先用 Blender 生成的真舰体模型（Assets/Resources/Models/carrier.fbx）。
        // 程序化盒子只是兜底：真模型有分段舰体、舰桥、机库开口，远看就不是一块砖。
        var prefab = Resources.Load<GameObject>("Models/carrier");
        if (prefab != null)
        {
            BuildHullFromModel(parent, scale, prefab);
            return;
        }

        var hullMat = LitMaterial(new Color(0.10f, 0.12f, 0.16f), new Color(0.35f, 0.75f, 1f) * 0.25f);
        var lineMat = LitMaterial(new Color(0.08f, 0.10f, 0.14f), new Color(0.55f, 1.5f, 1.9f) * 1.3f);

        // 舰体：主舰体 + 上层甲板 + 舰底龙骨 + **45° 旋转的楔形舰艏**（不然整艘船就是个方盒子）
        AddBox(parent, "Hull", new Vector3(0f, 0f, 30f * scale), new Vector3(74f, 30f, 340f) * scale, hullMat);
        AddBox(parent, "Deck", new Vector3(0f, 20f * scale, 10f * scale), new Vector3(48f, 16f, 200f) * scale, hullMat);
        AddBox(parent, "Keel", new Vector3(0f, -22f * scale, 30f * scale), new Vector3(40f, 18f, 170f) * scale, hullMat);
        AddBox(parent, "Bow", new Vector3(0f, 2f * scale, 240f * scale), new Vector3(52f, 26f, 120f) * scale, hullMat,
            Quaternion.Euler(0f, 45f, 0f));

        // 机库/引擎舱 + 两侧翼（把剪影打开，远看就不是一块砖）
        AddBox(parent, "EngineBlock", new Vector3(0f, -4f * scale, -200f * scale), new Vector3(66f, 26f, 70f) * scale, hullMat);
        AddBox(parent, "PylonL", new Vector3(-58f * scale, 6f * scale, -60f * scale), new Vector3(46f, 7f, 96f) * scale, hullMat);
        AddBox(parent, "PylonR", new Vector3(58f * scale, 6f * scale, -60f * scale), new Vector3(46f, 7f, 96f) * scale, hullMat);
        AddBox(parent, "Dorsal", new Vector3(0f, 34f * scale, -30f * scale), new Vector3(30f, 14f, 120f) * scale, hullMat);

        // 能量线：舰体侧面的发光条（人类科技高于 COD13 的关键视觉）
        AddBox(parent, "LineL", new Vector3(-38f * scale, 4f * scale, 30f * scale), new Vector3(2.5f, 3f, 280f) * scale, lineMat);
        AddBox(parent, "LineR", new Vector3(38f * scale, 4f * scale, 30f * scale), new Vector3(2.5f, 3f, 280f) * scale, lineMat);
        AddBox(parent, "BridgeLine", new Vector3(0f, 42f * scale, -30f * scale), new Vector3(20f, 2.5f, 100f) * scale, lineMat);
    }

    /// <summary>真模型路线：实例化 FBX + 换 URP 材质（FBX 自带的是内置 Standard，URP 下会渲染成粉紫） + 喷口锚点挂尾流。</summary>
    private void BuildHullFromModel(Transform parent, float scale, GameObject prefab)
    {
        var model = Instantiate(prefab, parent);
        model.name = "Hull";
        model.transform.localPosition = Vector3.zero;
        model.transform.localRotation = Quaternion.Euler(3f, 180f, 5f);

        // 空间场景里航母用 0.32 倍；这里要"行星级别的巨舰"，所以再放大一档
        var modelScale = scale * 4f;
        model.transform.localScale = Vector3.one * modelScale;

        var texture = Resources.Load<Texture2D>("Textures/carrier_hull");
        var material = LitMaterial(Color.white, new Color(0.10f, 0.14f, 0.22f));
        if (texture != null)
        {
            material.mainTexture = texture;
            material.SetTexture("_BaseMap", texture);
        }

        foreach (var renderer in model.GetComponentsInChildren<Renderer>())
        {
            renderer.sharedMaterial = material;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            renderer.receiveShadows = false;
        }

        // 喷口锚点（Blender 生成时写好的 nozzle_XX）→ 尾流挂在那里，而不是舰体中心
        var anchors = new List<Transform>();
        foreach (var t in model.GetComponentsInChildren<Transform>())
        {
            if (t.name.StartsWith("nozzle_"))
            {
                anchors.Add(t);
            }
        }

        var plumeProto = Resources.Load<Material>("PlumeColumn");
        if (plumeProto == null || anchors.Count == 0)
        {
            return;
        }

        foreach (var anchor in anchors)
        {
            var local = parent.InverseTransformPoint(anchor.position);
            var plume = new GameObject("Plume");
            plume.transform.SetParent(parent, false);
            plume.transform.localPosition = local;
            plume.transform.localRotation = Quaternion.Euler(0f, 180f, 0f);   // 锥体朝船尾

            var mat = new Material(plumeProto) { name = "FleetPlume_mat" };
            mat.SetColor("_CoreColor", new Color(0.70f, 1.90f, 2.40f, 1f));
            mat.SetColor("_EdgeColor", new Color(0.38f, 0.85f, 1.25f, 1f));
            mat.SetFloat("_Intensity", 0.8f);

            plume.AddComponent<MeshFilter>().mesh = BuildConeMesh(20, 5.2f * modelScale, 1.4f * modelScale, 1f);
            var renderer = plume.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = mat;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            renderer.receiveShadows = false;
            plume.transform.localScale = new Vector3(1f, 1f, 42f * modelScale);
        }
    }

    private void AddBox(Transform parent, string name, Vector3 localPos, Vector3 size, Material material)
    {
        AddBox(parent, name, localPos, size, material, Quaternion.identity);
    }

    private void AddBox(Transform parent, string name, Vector3 localPos, Vector3 size, Material material, Quaternion rotation)
    {
        var box = GameObject.CreatePrimitive(PrimitiveType.Cube);
        box.name = name;
        box.transform.SetParent(parent, false);
        box.transform.localPosition = localPos;
        box.transform.localRotation = rotation;
        box.transform.localScale = size;
        box.GetComponent<MeshRenderer>().sharedMaterial = material;
        box.GetComponent<MeshRenderer>().shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        box.GetComponent<MeshRenderer>().receiveShadows = false;
        Destroy(box.GetComponent<Collider>());
    }

    private void UpdateFleet()
    {
        for (var i = 0; i < ships.Count; i++)
        {
            var ship = ships[i];
            var k = Mathf.Clamp01((t - ship.startTime) / ship.travel);

            if (!ship.body.activeSelf && k > 0f && k < 0.995f)
            {
                ship.body.SetActive(true);
                if (ship.ripple != null)
                {
                    ship.ripple.gameObject.SetActive(true);
                }
            }

            if (!ship.body.activeSelf)
            {
                continue;
            }

            // 先猛后缓：点火瞬间拔起，之后匀速 → 读作"紧急升空"
            var ease = 1f - Mathf.Pow(1f - k, 1.7f);
            var horizontal = Vector3.Lerp(ship.from, ship.to, ease);
            var y = Mathf.Lerp(ship.from.y, ship.to.y, Mathf.Pow(ease, ship.yPow));
            ship.root.position = new Vector3(horizontal.x, y, horizontal.z);
            ship.root.rotation = Quaternion.Euler(-6f * (1f - k), 0f, 0f);

            // 旗舰升到一定高度后改为"并肩飞"：跟着镜头侧上方走。
            // 依据千问 3.8 Max 对着 COD13 分镜联系表的结论 ——
            // "巨舰/尾迹从未离开画面超过 2 格，它是尺度的尺子、威胁的计时器、构图的锚点"。
            // 我们原来让它在穿云段就消失，等于把这条母题丢了。
            if (ship.pace && k > 0.55f)
            {
                var cam = Camera.main;
                if (cam != null)
                {
                    var side = cam.transform.right * ship.paceSide
                               + Vector3.up * 42f
                               + cam.transform.forward * 320f;
                    ship.root.position = Vector3.Lerp(ship.root.position, cam.transform.position + side,
                        1f - Mathf.Exp(-1.2f * Time.deltaTime));
                }
            }

            // 涟漪：3.4 秒推一圈，推到边缘就收
            if (ship.ripple != null && ship.rippleMat != null)
            {
                var pulse = Mathf.Clamp01((t - ship.startTime) / 3.4f);
                ship.rippleMat.SetFloat("_Pulse", pulse * 1.05f);
                ship.rippleMat.SetFloat("_Intensity", Mathf.Lerp(1.1f, 0f, pulse));
                if (pulse >= 1f)
                {
                    ship.ripple.gameObject.SetActive(false);
                }
            }

            if (k >= 0.995f)
            {
                // 只有"远景舰"才收掉；旗舰要一路陪到太空（母题贯穿）
                if (!ship.pace)
                {
                    ship.body.SetActive(false);
                }
            }
        }
    }

    // ---------------------------------------------------------------- 工具

    private static Material LitMaterial(Color baseColor, Color emission)
    {
        var material = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        material.color = baseColor;
        material.SetFloat("_Smoothness", 0.25f);
        material.SetFloat("_Cull", 0f);      // 合并网格的绕序不好逐面校验，双面渲染最稳
        material.EnableKeyword("_EMISSION");
        material.SetColor("_EmissionColor", emission);
        return material;
    }

    private static Mesh BuildConeMesh(int segments, float baseRadius, float tipRadius, float length)
    {
        var verts = new List<Vector3>();
        var uvs = new List<Vector2>();
        var tris = new List<int>();

        for (var i = 0; i <= segments; i++)
        {
            var f = (float)i / segments;
            var a = f * Mathf.PI * 2f;
            var dir = new Vector3(Mathf.Cos(a), Mathf.Sin(a), 0f);
            verts.Add(dir * baseRadius);
            uvs.Add(new Vector2(f, 0f));
            verts.Add(dir * tipRadius + Vector3.forward * length);
            uvs.Add(new Vector2(f, 1f));
        }

        for (var i = 0; i < segments; i++)
        {
            var b = i * 2;
            tris.Add(b); tris.Add(b + 1); tris.Add(b + 3);
            tris.Add(b); tris.Add(b + 3); tris.Add(b + 2);
        }

        var mesh = new Mesh { name = "FleetPlumeCone" };
        mesh.SetVertices(verts);
        mesh.SetUVs(0, uvs);
        mesh.SetTriangles(tris, 0);
        mesh.RecalculateNormals();
        mesh.RecalculateBounds();
        return mesh;
    }

    /// <summary>把成百上千个盒子合并成一个网格（城市 = 2 个 drawcall，移动端友好）。</summary>
    private class MeshBuilder
    {
        private readonly List<Vector3> verts = new List<Vector3>();
        private readonly List<int> tris = new List<int>();

        public bool IsEmpty => verts.Count == 0;

        public void Box(Vector3 center, Vector3 size, Quaternion rotation)
        {
            var baseIndex = verts.Count;
            var h = size * 0.5f;

            for (var i = 0; i < 8; i++)
            {
                var corner = new Vector3(
                    (i & 1) == 0 ? -h.x : h.x,
                    (i & 2) == 0 ? -h.y : h.y,
                    (i & 4) == 0 ? -h.z : h.z);
                verts.Add(center + rotation * corner);
            }

            // 12 个三角形（角点顺序：按位取 x/y/z）
            int[] faces =
            {
                0, 2, 3, 0, 3, 1,   // -z
                4, 5, 7, 4, 7, 6,   // +z
                0, 1, 5, 0, 5, 4,   // -y
                2, 6, 7, 2, 7, 3,   // +y
                0, 4, 6, 0, 6, 2,   // -x
                1, 3, 7, 1, 7, 5,   // +x
            };

            for (var i = 0; i < faces.Length; i++)
            {
                tris.Add(baseIndex + faces[i]);
            }
        }

        public Mesh Build(string name)
        {
            var mesh = new Mesh { name = name };
            mesh.indexFormat = verts.Count > 65000
                ? UnityEngine.Rendering.IndexFormat.UInt32
                : UnityEngine.Rendering.IndexFormat.UInt16;
            mesh.SetVertices(verts);
            mesh.SetTriangles(tris, 0);
            mesh.RecalculateNormals();
            mesh.RecalculateBounds();
            return mesh;
        }
    }
}
