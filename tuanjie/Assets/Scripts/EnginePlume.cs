using UnityEngine;

/// <summary>
/// 引擎尾焰（双层粒子）。
///   内层：高亮短促的核心柱（additive，接近 Bloom 阈值 → 金白核心）
///   外层：长而慢的烟雾（alpha 混合 + 噪声扰动 → 橙红外缘）
/// 推力 0→1 联动粒子发射量、速度、尺寸与亮度 —— 起飞弹射时尾焰会明显"炸开"。
/// </summary>
public class EnginePlume : MonoBehaviour
{
    private ParticleSystem core;
    private ParticleSystem smoke;
    private ParticleSystemRenderer coreRenderer;
    private ParticleSystemRenderer smokeRenderer;
    private Material coreMaterial;
    private Material smokeMaterial;
    private Material columnMaterial;
    private Transform column;
    private float thrust = 1f;
    private float localScale = 1f;

    public float Thrust
    {
        get => thrust;
        set => thrust = Mathf.Clamp01(value);
    }

    public static EnginePlume Attach(GameObject ship, float worldScale, Color coreColor, Color smokeColor)
    {
        var go = new GameObject("EnginePlume");
        go.transform.SetParent(ship.transform, false);
        var plume = go.AddComponent<EnginePlume>();
        plume.Build(worldScale, coreColor, smokeColor);
        return plume;
    }

    /// <summary>
    /// 挂到"舰尾喷口"：父物体仍是舰体（保证发射方向 = 舰体 +Z 向后），
    /// 但位置用喷口锚点的局部坐标 —— 修掉"尾焰从舰体中心喷"的问题。
    /// </summary>
    public static EnginePlume AttachAt(Transform ship, Vector3 localPosition, float worldScale, Color coreColor, Color smokeColor)
    {
        var go = new GameObject("EnginePlume");
        go.transform.SetParent(ship, false);
        go.transform.localPosition = localPosition;
        go.transform.localRotation = Quaternion.identity;
        var plume = go.AddComponent<EnginePlume>();
        plume.Build(worldScale, coreColor, smokeColor);
        return plume;
    }

    /// <summary>在舰体里找 nozzle_XX 锚点（Blender 生成时写好的喷口位置）。</summary>
    public static System.Collections.Generic.List<Vector3> FindNozzleAnchors(Transform ship)
    {
        var list = new System.Collections.Generic.List<Vector3>();
        if (ship == null)
        {
            return list;
        }

        foreach (var t in ship.GetComponentsInChildren<Transform>())
        {
            if (t.name.StartsWith("nozzle_"))
            {
                list.Add(t.localPosition);
            }
        }

        return list;
    }

    private void Build(float scale, Color coreColor, Color smokeColor)
    {
        localScale = Mathf.Max(0.1f, scale);

        // ---- 内层：核心亮柱 ----
        var coreGo = new GameObject("Core");
        coreGo.transform.SetParent(transform, false);
        core = coreGo.AddComponent<ParticleSystem>();
        var coreMain = core.main;
        coreMain.startLifetime = 0.22f;
        coreMain.startSpeed = 18f * localScale;
        coreMain.startSize = 0.42f * localScale;
        coreMain.startColor = new Color(coreColor.r * 2.2f, coreColor.g * 2.0f, coreColor.b * 1.6f, 1f);
        coreMain.simulationSpace = ParticleSystemSimulationSpace.World;
        coreMain.maxParticles = 220;

        var coreEmission = core.emission;
        coreEmission.rateOverTime = 140f;

        var coreShape = core.shape;
        coreShape.shapeType = ParticleSystemShapeType.Cone;
        coreShape.angle = 7f;
        coreShape.radius = 0.18f * localScale;

        var coreSize = core.sizeOverLifetime;
        coreSize.enabled = true;
        coreSize.size = new ParticleSystem.MinMaxCurve(1f, AnimationCurve.EaseInOut(0f, 1f, 1f, 0.2f));

        var coreColorOverLife = core.colorOverLifetime;
        coreColorOverLife.enabled = true;
        var gradient = new Gradient();
        gradient.SetKeys(
            new[] { new GradientColorKey(Color.white, 0f), new GradientColorKey(coreColor, 1f) },
            new[] { new GradientAlphaKey(1f, 0f), new GradientAlphaKey(0.65f, 0.35f), new GradientAlphaKey(0f, 1f) });
        coreColorOverLife.color = new ParticleSystem.MinMaxGradient(gradient);

        coreRenderer = coreGo.GetComponent<ParticleSystemRenderer>();
        coreRenderer.sharedMaterial = coreMaterial = MakeParticleMaterial("PlumeCore_mat", coreColor, true);
        coreRenderer.renderMode = ParticleSystemRenderMode.Stretch;
        // 拉伸倍率必须小：贴尾视角下相机离喷口只有 1~2 单位，拉伸一大就糊满屏幕
        coreRenderer.velocityScale = 0.018f;
        coreRenderer.lengthScale = 1.1f;
        coreRenderer.sortingFudge = -5f;

        // ---- 外层：烟雾 ----
        var smokeGo = new GameObject("Smoke");
        smokeGo.transform.SetParent(transform, false);
        smoke = smokeGo.AddComponent<ParticleSystem>();
        var smokeMain = smoke.main;
        smokeMain.startLifetime = 1.1f;
        smokeMain.startSpeed = 6.5f * localScale;
        smokeMain.startSize = 0.8f * localScale;
        smokeMain.startColor = new Color(smokeColor.r, smokeColor.g, smokeColor.b, 0.22f);
        smokeMain.simulationSpace = ParticleSystemSimulationSpace.World;
        smokeMain.maxParticles = 260;

        var smokeEmission = smoke.emission;
        smokeEmission.rateOverTime = 42f;

        var smokeShape = smoke.shape;
        smokeShape.shapeType = ParticleSystemShapeType.Cone;
        smokeShape.angle = 16f;
        smokeShape.radius = 0.35f * localScale;

        var smokeSize = smoke.sizeOverLifetime;
        smokeSize.enabled = true;
        smokeSize.size = new ParticleSystem.MinMaxCurve(1f, AnimationCurve.EaseInOut(0f, 0.5f, 1f, 1.6f));

        var noise = smoke.noise;
        noise.enabled = true;
        noise.strength = 1.6f;
        noise.frequency = 0.55f;

        smokeRenderer = smokeGo.GetComponent<ParticleSystemRenderer>();
        smokeRenderer.sharedMaterial = smokeMaterial = MakeParticleMaterial("PlumeSmoke_mat", smokeColor, false);
        smokeRenderer.renderMode = ParticleSystemRenderMode.Billboard;

        BuildColumn(localScale, coreColor, smokeColor);
    }

    /// <summary>
    /// 尾流柱：沿 +Z 的锥体网格 + PlumeColumn shader（滚动噪声 / 边缘淡出 / 加性混合）。
    /// 这是广告牌粒子做不出的"连续喷流"层 —— 视觉上最像"引擎在推"的那一层。
    /// </summary>
    private void BuildColumn(float scale, Color core, Color edge)
    {
        var go = new GameObject("Column");
        go.transform.SetParent(transform, false);

        var filter = go.AddComponent<MeshFilter>();
        filter.mesh = BuildConeMesh(24, 0.5f * scale, 0.08f * scale, 1f);

        // 必须走材质资产：只靠 Shader.Find 的 shader 会被构建剥离，运行时是 null
        columnMaterial = Resources.Load<Material>("PlumeColumn");
        if (columnMaterial == null)
        {
            var shader = Shader.Find("SolarSystem/PlumeColumn");
            if (shader != null)
            {
                columnMaterial = new Material(shader) { name = "PlumeColumn_mat" };
            }
        }

        if (columnMaterial == null)
        {
            Debug.LogWarning("[EnginePlume] 尾流柱材质不可用，跳过该层（不影响其它层）");
            Destroy(go);
            return;
        }

        columnMaterial.SetColor("_CoreColor", new Color(core.r * 2.6f, core.g * 2.1f, core.b * 1.5f, 1f));
        columnMaterial.SetColor("_EdgeColor", new Color(edge.r * 1.2f, edge.g, edge.b * 0.7f, 1f));

        var renderer = go.AddComponent<MeshRenderer>();
        renderer.sharedMaterial = columnMaterial;
        renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        renderer.receiveShadows = false;

        column = go.transform;
        column.localScale = new Vector3(1f, 1f, 6f * scale);
    }

    /// <summary>程序化锥体（底半径 → 尖半径，沿 +Z，UV.y 为轴向）。</summary>
    private static Mesh BuildConeMesh(int segments, float baseRadius, float tipRadius, float length)
    {
        var verts = new System.Collections.Generic.List<Vector3>();
        var uvs = new System.Collections.Generic.List<Vector2>();
        var tris = new System.Collections.Generic.List<int>();

        for (var i = 0; i <= segments; i++)
        {
            var t = (float)i / segments;
            var a = t * Mathf.PI * 2f;
            var dir = new Vector3(Mathf.Cos(a), Mathf.Sin(a), 0f);
            verts.Add(dir * baseRadius);
            uvs.Add(new Vector2(t, 0f));
            verts.Add(dir * tipRadius + Vector3.forward * length);
            uvs.Add(new Vector2(t, 1f));
        }

        for (var i = 0; i < segments; i++)
        {
            var b = i * 2;
            tris.Add(b); tris.Add(b + 1); tris.Add(b + 3);
            tris.Add(b); tris.Add(b + 3); tris.Add(b + 2);
        }

        var mesh = new Mesh { name = "PlumeCone" };
        mesh.SetVertices(verts);
        mesh.SetUVs(0, uvs);
        mesh.SetTriangles(tris, 0);
        mesh.RecalculateNormals();
        mesh.RecalculateBounds();
        return mesh;
    }

    private static Material MakeParticleMaterial(string name, Color tint, bool additive)
    {
        // URP 的粒子 Unlit；找不到就退回普通 Unlit（一样能出效果）
        var shader = Shader.Find("Universal Render Pipeline/Particles/Unlit")
                     ?? Shader.Find("Universal Render Pipeline/Unlit");
        var material = new Material(shader) { name = name };

        // 柔光圆点贴图：没有贴图时粒子是硬边方块（星空也是同样的问题）
        var dot = Resources.Load<Texture2D>("StarDot");
        if (dot != null)
        {
            material.mainTexture = dot;
            if (material.HasProperty("_BaseMap"))
            {
                material.SetTexture("_BaseMap", dot);
            }
        }

        if (material.HasProperty("_BaseColor"))
        {
            material.SetColor("_BaseColor", additive
                ? new Color(tint.r * 2.5f, tint.g * 2.2f, tint.b * 1.8f, 1f)
                : new Color(tint.r, tint.g, tint.b, 0.35f));
        }

        if (material.HasProperty("_Surface"))
        {
            material.SetFloat("_Surface", 1f);      // transparent
            material.SetFloat("_Blend", additive ? 1f : 0f);
            material.SetFloat("_AlphaClip", 0f);
            material.SetFloat("_SrcBlend", (float)UnityEngine.Rendering.BlendMode.SrcAlpha);
            material.SetFloat("_DstBlend", (float)(additive
                ? UnityEngine.Rendering.BlendMode.One
                : UnityEngine.Rendering.BlendMode.OneMinusSrcAlpha));
            material.SetFloat("_ZWrite", 0f);
            material.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
            material.renderQueue = (int)UnityEngine.Rendering.RenderQueue.Transparent;
        }

        return material;
    }

    private void Update()
    {
        if (core == null || smoke == null)
        {
            return;
        }

        // 推力联动：发射量 / 速度 / 尺寸 / 亮度
        var coreEmission = core.emission;
        coreEmission.rateOverTime = Mathf.Lerp(0f, 140f, thrust);
        var coreMain = core.main;
        coreMain.startSpeed = Mathf.Lerp(5f, 18f, thrust) * localScale;
        coreMain.startSize = Mathf.Lerp(0.18f, 0.55f, thrust) * localScale;

        var smokeEmission = smoke.emission;
        smokeEmission.rateOverTime = Mathf.Lerp(0f, 42f, thrust);
        var smokeMain = smoke.main;
        smokeMain.startSpeed = Mathf.Lerp(2.5f, 7.5f, thrust) * localScale;
        smokeMain.startSize = Mathf.Lerp(0.35f, 1.0f, thrust) * localScale;

        if (coreMaterial != null && coreMaterial.HasProperty("_BaseColor"))
        {
            var c = Color.Lerp(new Color(1f, 0.4f, 0.15f), new Color(2.4f, 2.0f, 1.4f), thrust);
            coreMaterial.SetColor("_BaseColor", c);
        }

        // 尾流柱：推力越大越长越亮
        if (column != null)
        {
            var length = Mathf.Lerp(2.0f, 11f, thrust) * localScale;
            column.localScale = new Vector3(1f, 1f, length);
        }

        if (columnMaterial != null)
        {
            columnMaterial.SetFloat("_Intensity", Mathf.Lerp(0.12f, 1.5f, thrust));
            columnMaterial.SetFloat("_ScrollSpeed", Mathf.Lerp(0.6f, 2.6f, thrust));
        }
    }
}
