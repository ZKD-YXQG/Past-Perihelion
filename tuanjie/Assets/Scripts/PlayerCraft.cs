using System.Collections.Generic;
using UnityEngine;

/// <summary>
/// 主角的穿梭机 + 座舱内构（服务"登上飞机 → 启动 → 起飞"这三段演出）。
///
/// 外形：细长机身 + 后掠翼 + 透明座舱罩（只有框，符合"面罩全透明"的设定）+ 双引擎喷口 + 起落架。
/// 内构：座舱仪表台（一条 HDR 发光带）+ 两侧边梁 + 座舱罩横梁 + 两块**会滑进来关上的舱盖**。
///       内构挂在相机下 —— 镜头跟着飞机走，座舱才是"贴脸的"。
///
/// 对外只暴露三个方法：SetBoarding(k) / SetStartup(k) / SetAlert(on)，由 LaunchSequence 按时间驱动。
/// </summary>
public class PlayerCraft : MonoBehaviour
{
    public float Length = 11f;
    public float WingSpan = 9.5f;

    private Transform canopyPanelL, canopyPanelR, canopyArch;
    private Transform console, railL, railR, interiorRoot;
    private MeshRenderer[] navLights;
    private Material navMat, consoleMat, hullMat, lineMat, darkMat, glowMat;
    private Transform padRing;
    private Material padRingMat;
    private readonly List<Transform> plumes = new List<Transform>();
    private readonly List<Material> plumeMats = new List<Material>();
    private Transform root;
    private Camera boundCamera;

    public void Build(Transform camera, float groundY)
    {
        root = transform;
        if (camera != null)
        {
            boundCamera = camera.GetComponent<Camera>();
        }
        // 机体颜色不能太暗：贴地那段机腹常常背光，纯暗色会糊成一整块黑板（第一轮抓图确认过）
        hullMat = LitMaterial(new Color(0.26f, 0.29f, 0.34f), new Color(0.30f, 0.60f, 0.95f) * 0.22f);
        lineMat = LitMaterial(new Color(0.08f, 0.10f, 0.14f), new Color(0.5f, 1.4f, 1.9f) * 2.2f);
        darkMat = Unlit(new Color(0.035f, 0.040f, 0.055f, 1f));
        // 别给太高：HDR + Bloom 会把一条 1.6cm 的细线烧成一条刺眼的光带（上一轮抓图确认）
        glowMat = Unlit(new Color(0.22f, 0.58f, 0.78f, 1f));
        navMat = Unlit(new Color(1.6f, 0.25f, 0.2f, 1f));

        BuildHull();
        BuildPlumes();
        BuildPadRing(groundY);
        BuildInterior(camera);
        TryUseBlenderModel();
    }

    /// <summary>
    /// 外观换成 Blender 生成的主角飞船（`Resources/Models/PlayerShip`），程序化盒体只留作兜底。
    ///
    /// 为什么必须做：起飞段（登机 / 停在停机坪 / 出大气前拉出到第三人称）看到的就是这架飞机，
    /// 只用盒子拼出来的舰体在这几处特别显眼 —— 用户反馈"主角飞船太简陋"说的就是它。
    /// 座舱**内构**仍然用程序化的那套（它挂在相机上、按 FOV 动态缩放，模型里没有等价物）。
    /// </summary>
    private void TryUseBlenderModel()
    {
        var prefab = Resources.Load<GameObject>("Models/PlayerShip");
        if (prefab == null)
        {
            return;
        }

        var model = Instantiate(prefab, root, false);
        model.name = "PlayerShipModel";
        model.transform.localPosition = Vector3.zero;
        model.transform.localRotation = Quaternion.identity;
        model.transform.localScale = Vector3.one;

        // ⚠️ 比例归一化：FBX 的导入比例受 Blender 单位/导出设置影响，不能假定 1:1。
        // 本地就踩过 —— 拉出运镜里主角机只剩一个小点（模型实际比期望小了上百倍）。
        // 这里按"机身长度 = 16 单位"反推缩放，换任何模型/导出设置都稳定。
        var bounds = ComputeLocalBounds(model);
        var bodyLength = Mathf.Max(bounds.size.x, bounds.size.z);
        if (bodyLength > 0.0001f)
        {
            model.transform.localScale *= 16f / bodyLength;
        }

        // 材质换成 URP（FBX 带的是 glTF PBR 材质，URP 下会变粉）
        var lit = Shader.Find("Universal Render Pipeline/Lit");
        if (lit != null)
        {
            // 机身比可玩模式更亮一档：出大气那几秒是**纯黑太空**背景，
            // 深灰舰体会直接糊进黑场（抓图里只剩一个小亮点），必须靠亮度和自发光把剪影读出来。
            var hull = LitMaterial(new Color(0.46f, 0.50f, 0.60f), new Color(0.20f, 0.55f, 0.75f) * 0.6f);
            var accent = LitMaterial(new Color(0.20f, 0.72f, 0.95f), new Color(0.35f, 1.60f, 2.10f));
            var engine = LitMaterial(new Color(0.9f, 1f, 1f), new Color(1.10f, 2.60f, 3.00f));
            foreach (var r in model.GetComponentsInChildren<Renderer>())
            {
                var mats = r.sharedMaterials;
                for (var i = 0; i < mats.Length; i++)
                {
                    var n = mats[i] != null ? mats[i].name.ToLowerInvariant() : string.Empty;
                    mats[i] = n.Contains("accent") ? accent
                        : n.Contains("engine") ? engine
                        : n.Contains("glass") ? darkMat
                        : hull;
                }

                r.sharedMaterials = mats;
            }
        }

        // 程序化盒体只留"看不见的碰撞/锚点"用途，直接收掉渲染
        foreach (var r in root.GetComponentsInChildren<Renderer>())
        {
            if (r.transform.IsChildOf(model.transform))
            {
                continue;
            }

            // 尾焰和停机坪光圈要留着：它们是效果，不是"机体外观"
            if (r.GetComponentInParent<EnginePlume>() != null ||
                r.gameObject.name.ToLowerInvariant().Contains("ring"))
            {
                continue;
            }

            r.enabled = false;
        }
    }

    /// <summary>把一组 Renderer 的包围盒换算到 root 的局部空间（用于归一化缩放）。</summary>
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

    /// <summary>
    /// 座舱内构固定在相机前 0.9m，如果用同一套坐标，**FOV 一轰开就占满半个屏幕**
    /// （点火瞬间 42°→84°，座舱边梁会从"边框"变成"两堵墙"）。
    ///
    /// 关键：**只能缩放横向（x/y），不能缩放 z**。
    /// 屏幕位置取决于 x / (z·tan(fov/2))：如果 x、z 一起等比放大，分母多出来的 tan 项没人抵消，
    /// 内构反而会往画面中间挤（真机抓图验证过：FOV 88° 时座舱框挤进画面、底部光带窜到中间）。
    /// 保持 z 不变、只按 tan 比值放大 x/y，屏幕位置才真的钉住。
    /// </summary>
    private void LateUpdate()
    {
        if (interiorRoot == null || boundCamera == null)
        {
            return;
        }

        var reference = Mathf.Tan(21f * Mathf.Deg2Rad);   // 基准 42° 视角
        var current = Mathf.Tan(Mathf.Clamp(boundCamera.fieldOfView, 10f, 120f) * 0.5f * Mathf.Deg2Rad);
        var k = current / reference;
        interiorRoot.localScale = new Vector3(k, k, 1f);
    }

    // ---------------------------------------------------------------- 外形

    private void BuildHull()
    {
        // 机身：三段（前锥 / 中段 / 尾段）拼出收腰的穿梭机轮廓
        var nose = Box("Nose", new Vector3(0f, 1.55f, 4.4f), new Vector3(1.5f, 1.15f, 3.2f), hullMat);
        nose.transform.localRotation = Quaternion.Euler(0f, 45f, 0f);
        Box("Body", new Vector3(0f, 1.5f, 1.2f), new Vector3(2.3f, 1.7f, 5.2f), hullMat);
        Box("Tail", new Vector3(0f, 1.6f, -3.1f), new Vector3(3.1f, 1.9f, 2.6f), hullMat);

        // 后掠翼（两片）+ 垂尾
        var wingL = Box("WingL", new Vector3(-2.6f, 1.35f, -1.2f), new Vector3(3.6f, 0.32f, 3.4f), hullMat);
        wingL.transform.localRotation = Quaternion.Euler(0f, 22f, -6f);
        var wingR = Box("WingR", new Vector3(2.6f, 1.35f, -1.2f), new Vector3(3.6f, 0.32f, 3.4f), hullMat);
        wingR.transform.localRotation = Quaternion.Euler(0f, -22f, 6f);
        var fin = Box("Fin", new Vector3(0f, 3.0f, -3.6f), new Vector3(0.28f, 1.9f, 1.7f), hullMat);
        fin.transform.localRotation = Quaternion.Euler(-18f, 0f, 0f);

        // 座舱罩框：**只留框**（玻璃全透明，符合设定）
        var canopy = Box("CanopyFrame", new Vector3(0f, 2.45f, 1.9f), new Vector3(1.55f, 0.18f, 2.6f), darkMat);
        canopy.transform.localRotation = Quaternion.Euler(-8f, 0f, 0f);
        Box("CanopySpine", new Vector3(0f, 2.6f, 1.9f), new Vector3(0.14f, 0.14f, 2.6f), darkMat);

        // 引擎舱 + 喷口
        Box("EngineL", new Vector3(-1.15f, 1.5f, -4.4f), new Vector3(1.1f, 1.1f, 1.8f), hullMat);
        Box("EngineR", new Vector3(1.15f, 1.5f, -4.4f), new Vector3(1.1f, 1.1f, 1.8f), hullMat);

        // 机体发光能量线（人类科技高于 COD13 的视觉语言）
        Box("LineL", new Vector3(-1.18f, 1.5f, 1.0f), new Vector3(0.10f, 0.10f, 4.6f), lineMat);
        Box("LineR", new Vector3(1.18f, 1.5f, 1.0f), new Vector3(0.10f, 0.10f, 4.6f), lineMat);
        Box("LineFin", new Vector3(0f, 3.0f, -3.62f), new Vector3(0.10f, 1.5f, 0.10f), lineMat);

        // 起落架
        foreach (var p in new[]
                 {
                     new Vector3(-1.5f, 0.45f, 2.6f), new Vector3(1.5f, 0.45f, 2.6f),
                     new Vector3(0f, 0.45f, -3.4f),
                 })
        {
            Box("Strut", p, new Vector3(0.34f, 0.9f, 0.34f), darkMat);
        }

        // 翼尖航行灯（警报时闪红）
        navLights = new[]
        {
            Box("NavL", new Vector3(-4.2f, 1.45f, -0.6f), new Vector3(0.42f, 0.22f, 0.22f), navMat),
            Box("NavR", new Vector3(4.2f, 1.45f, -0.6f), new Vector3(0.42f, 0.22f, 0.22f), navMat),
        };
    }

    private void BuildPlumes()
    {
        var proto = Resources.Load<Material>("PlumeColumn");
        if (proto == null)
        {
            return;
        }

        for (var i = 0; i < 2; i++)
        {
            var go = new GameObject($"Plume{i}");
            go.transform.SetParent(root, false);
            go.transform.localPosition = new Vector3(i == 0 ? -1.15f : 1.15f, 1.5f, -5.3f);
            go.transform.localRotation = Quaternion.Euler(0f, 180f, 0f);
            go.transform.localScale = new Vector3(1f, 1f, 2.2f);

            go.AddComponent<MeshFilter>().mesh = BuildCone(16, 0.42f, 0.12f, 1f);
            var material = new Material(proto) { name = $"PlayerPlume{i}" };
            material.SetColor("_CoreColor", new Color(0.75f, 1.9f, 2.4f, 1f));
            material.SetColor("_EdgeColor", new Color(0.4f, 1.0f, 1.5f, 1f));
            material.SetFloat("_Intensity", 0f);

            var renderer = go.AddComponent<MeshRenderer>();
            renderer.sharedMaterial = material;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            renderer.receiveShadows = false;

            plumes.Add(go.transform);
            plumeMats.Add(material);
        }
    }

    private void BuildPadRing(float groundY)
    {
        var proto = Resources.Load<Material>("EnergyRing");
        if (proto == null)
        {
            return;
        }

        var ring = GameObject.CreatePrimitive(PrimitiveType.Quad);
        ring.name = "PadRing";
        ring.transform.SetParent(root.parent != null ? root.parent : root, false);
        ring.transform.position = new Vector3(0f, groundY + 0.6f, 0f);
        ring.transform.rotation = Quaternion.Euler(90f, 0f, 0f);
        ring.transform.localScale = new Vector3(120f, 120f, 1f);
        Destroy(ring.GetComponent<Collider>());

        padRingMat = new Material(proto) { name = "PadRing_mat" };
        padRingMat.SetFloat("_Pulse", 0.82f);
        padRingMat.SetFloat("_RingWidth", 0.035f);
        padRingMat.SetFloat("_Intensity", 0.35f);
        padRingMat.SetFloat("_Inner", 0.02f);   // 内圈余辉关掉：不然整块停机坪会被染成一片青色
        padRingMat.SetColor("_Color", new Color(1.4f, 0.35f, 0.3f, 1f));   // 待命：警戒红
        var renderer = ring.GetComponent<MeshRenderer>();
        renderer.sharedMaterial = padRingMat;
        renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        padRing = ring.transform;
    }

    // ---------------------------------------------------------------- 座舱内构（贴相机）

    private void BuildInterior(Transform camera)
    {
        if (camera == null)
        {
            return;
        }

        var holder = new GameObject("CockpitInterior");
        holder.transform.SetParent(camera, false);
        interiorRoot = holder.transform;

        // 尺寸按"相机在 z=0.85 处的视锥"算：竖直半高 ≈ 0.30、水平半宽 ≈ 0.54。
        // 座舱件只允许出现在这些边界之外 —— 设定是"全透明座舱"，不能挡视野（上一版挡了 80%，抓图确认过）。
        const float zPlane = 0.85f;

        // 仪表台：只露下缘一条唇 + 一条 HDR 发光带
        console = BoxIn(interiorRoot, "Console", new Vector3(0f, -0.46f, zPlane + 0.15f),
            new Vector3(2.40f, 0.30f, 0.70f), darkMat);
        BoxIn(interiorRoot, "ConsoleGlow", new Vector3(0f, -0.315f, zPlane + 0.10f),
            new Vector3(1.10f, 0.012f, 0.30f), glowMat);

        // 两侧边梁：贴着水平视锥边缘（|x| ≈ 0.62 > 0.54 → 只在最边缘露一条）
        // 注意 depth 要小（0.10）：盒体一深，它的内侧面就会在视野里铺成一大片"墙"
        // （上一轮抓图里左右各 28% 的黑边就是它）
        railL = BoxIn(interiorRoot, "RailL", new Vector3(-0.64f, -0.06f, zPlane), new Vector3(0.06f, 0.80f, 0.10f), darkMat);
        railL.localRotation = Quaternion.Euler(0f, 0f, 10f);
        railR = BoxIn(interiorRoot, "RailR", new Vector3(0.64f, -0.06f, zPlane), new Vector3(0.06f, 0.80f, 0.10f), darkMat);
        railR.localRotation = Quaternion.Euler(0f, 0f, -10f);

        // 座舱罩横梁：贴顶部视锥边缘（|y| ≈ 0.30 → 放在 0.37）
        canopyArch = BoxIn(interiorRoot, "CanopyArch", new Vector3(0f, 0.37f, zPlane + 0.10f),
            new Vector3(1.60f, 0.05f, 0.12f), darkMat);
        canopyArch.localRotation = Quaternion.Euler(12f, 0f, 0f);

        // 两块滑进来的舱盖面板：平时在画面外（±1.5），关上时停在最边缘（±0.52）
        canopyPanelL = BoxIn(interiorRoot, "CanopyL", new Vector3(-1.50f, 0.00f, zPlane + 0.05f),
            new Vector3(0.10f, 1.10f, 0.12f), darkMat);
        canopyPanelR = BoxIn(interiorRoot, "CanopyR", new Vector3(1.50f, 0.00f, zPlane + 0.05f),
            new Vector3(0.10f, 1.10f, 0.12f), darkMat);
    }

    private static Transform BoxIn(Transform parent, string name, Vector3 pos, Vector3 size, Material material)
    {
        var box = GameObject.CreatePrimitive(PrimitiveType.Cube);
        box.name = name;
        box.transform.SetParent(parent, false);
        box.transform.localPosition = pos;
        box.transform.localScale = size;
        box.GetComponent<MeshRenderer>().sharedMaterial = material;
        box.GetComponent<MeshRenderer>().shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        box.GetComponent<MeshRenderer>().receiveShadows = false;
        Destroy(box.GetComponent<Collider>());
        return box.transform;
    }

    // ---------------------------------------------------------------- 动画接口

    /// <summary>k: 0 = 还没登机（舱盖敞开、内构不可见）→ 1 = 坐好、舱盖锁死。</summary>
    public void SetBoarding(float k)
    {
        var close = Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(0.55f, 1f, k));
        if (canopyPanelL != null)
        {
            canopyPanelL.localPosition = new Vector3(Mathf.Lerp(-1.50f, -0.58f, close), 0f, 0.90f);
        }

        if (canopyPanelR != null)
        {
            canopyPanelR.localPosition = new Vector3(Mathf.Lerp(1.50f, 0.58f, close), 0f, 0.90f);
        }

        // 内构随登机渐显（还没爬进去时看不到仪表台）
        var show = Mathf.SmoothStep(0f, 1f, Mathf.InverseLerp(0.45f, 0.95f, k));
        if (console != null)
        {
            console.gameObject.SetActive(show > 0.02f);
        }

        if (railL != null)
        {
            railL.gameObject.SetActive(show > 0.02f);
        }

        if (railR != null)
        {
            railR.gameObject.SetActive(show > 0.02f);
        }

        if (canopyArch != null)
        {
            canopyArch.gameObject.SetActive(show > 0.02f);
        }
    }

    /// <summary>startup: 0→1 引擎从冷机推到满推力；alert: 待命期机翼灯闪红。</summary>
    public void SetStartup(float startup, float alert)
    {
        for (var i = 0; i < plumeMats.Count; i++)
        {
            plumeMats[i].SetFloat("_Intensity", Mathf.Lerp(0.05f, 1.25f, startup));
        }

        if (navMat != null)
        {
            var pulse = 0.35f + 0.65f * Mathf.Abs(Mathf.Sin(Time.time * 3.4f));
            var a = Mathf.Lerp(0.35f, pulse, alert);
            navMat.SetColor("_BaseColor", new Color(1.6f * a, 0.25f * a, 0.2f * a, 1f));
        }

        if (padRingMat != null)
        {
            // 待命闪红 → 启动转青并逐渐变亮 → 起飞后交给 LaunchScenery 的涟漪
            var pulse = 0.5f + 0.5f * Mathf.Abs(Mathf.Sin(Time.time * (2.2f + startup * 6f)));
            padRingMat.SetColor("_Color", Color.Lerp(new Color(1.4f, 0.35f, 0.3f, 1f),
                new Color(0.5f, 1.3f, 1.7f, 1f), startup));
            padRingMat.SetFloat("_Intensity", Mathf.Lerp(0.35f, 1.1f, startup) * pulse);
        }
    }

    /// <summary>演出结束：座舱内构是挂在相机上的，必须显式关掉，否则会一路顶到五幕剧情里。</summary>
    public void HideInterior()
    {
        if (interiorRoot != null)
        {
            interiorRoot.gameObject.SetActive(false);
        }
    }

    /// <summary>离地之后收起停机坪的环形光 —— 否则爬升全程脚底下压着一块发亮的蓝色地板。</summary>
    public void HidePadRing()
    {
        if (padRing != null)
        {
            padRing.gameObject.SetActive(false);
        }
    }

    // ---------------------------------------------------------------- 工具

    private MeshRenderer Box(string name, Vector3 pos, Vector3 size, Material material)
    {
        var box = GameObject.CreatePrimitive(PrimitiveType.Cube);
        box.name = name;
        box.transform.SetParent(root, false);
        box.transform.localPosition = pos;
        box.transform.localScale = size;
        var renderer = box.GetComponent<MeshRenderer>();
        renderer.sharedMaterial = material;
        renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        renderer.receiveShadows = false;
        Destroy(box.GetComponent<Collider>());
        return renderer;
    }

    private static Material LitMaterial(Color baseColor, Color emission)
    {
        var material = new Material(Shader.Find("Universal Render Pipeline/Lit"));
        material.color = baseColor;
        material.SetFloat("_Smoothness", 0.35f);
        material.SetFloat("_Cull", 0f);
        material.EnableKeyword("_EMISSION");
        material.SetColor("_EmissionColor", emission);
        return material;
    }

    private static Material Unlit(Color color)
    {
        var proto = Resources.Load<Material>("CockpitDark");
        var material = proto != null
            ? new Material(proto)
            : new Material(Shader.Find("Universal Render Pipeline/Unlit"));
        material.color = color;
        material.SetColor("_BaseColor", color);
        return material;
    }

    private static Mesh BuildCone(int segments, float baseRadius, float tipRadius, float length)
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

        var mesh = new Mesh { name = "PlayerPlumeCone" };
        mesh.SetVertices(verts);
        mesh.SetUVs(0, uvs);
        mesh.SetTriangles(tris, 0);
        mesh.RecalculateNormals();
        mesh.RecalculateBounds();
        return mesh;
    }
}
