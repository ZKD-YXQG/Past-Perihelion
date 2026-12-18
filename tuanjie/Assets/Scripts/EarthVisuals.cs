using UnityEngine;

/// <summary>
/// 把场景里那颗"蓝球"换成一颗像样的地球：NASA 日面/夜灯贴图 + 云层壳 + 两层大气壳。
///
/// 分工：
///   · 表面（Earth.shader）—— 昼夜分界、夜面城市灯、海面镜面、晨昏线暖色
///   · 云壳（EarthClouds.shader）—— 全球云图，比地表转得快一点点
///   · 大气（Atmosphere.shader ×2）—— 内层紧而亮、外层松而淡，菲涅尔边缘光 + 向阳加亮
///
/// 全部程序化挂载：不动场景资产，避免"改坏了整个 CG"。
/// 材质走 Resources 里的材质资产（只用 Shader.Find 会在构建时被剥离）。
/// </summary>
public class EarthVisuals : MonoBehaviour
{
    private Transform surface;
    private Transform clouds;
    private Transform atmoInner;
    private Transform atmoOuter;
    private Material surfaceMat;
    private Material cloudMat;
    private Material innerMat;
    private Material outerMat;
    private Light sun;
    private float spin;

    private const float CloudSpinFactor = 1.25f;   // 云比地表快一点

    private void Awake()
    {
        surface = transform;
        sun = FindSun();
        AlignSunWithStar();

        var earthProto = Resources.Load<Material>("Earth");
        var cloudProto = Resources.Load<Material>("EarthClouds");
        var atmoProto = Resources.Load<Material>("Atmosphere");

        var dayTex = Resources.Load<Texture2D>("Textures/earth_day");
        var nightTex = Resources.Load<Texture2D>("Textures/earth_night");
        var cloudTex = Resources.Load<Texture2D>("Textures/earth_clouds");

        if (earthProto == null)
        {
            Debug.LogWarning("[Earth] 找不到 Earth 材质资产，保持原样");
            return;
        }

        surfaceMat = new Material(earthProto) { name = "EarthSurface_rt" };
        if (dayTex != null)
        {
            surfaceMat.SetTexture("_DayTex", dayTex);
        }

        if (nightTex != null)
        {
            surfaceMat.SetTexture("_NightTex", nightTex);
        }

        var renderer = GetComponent<MeshRenderer>();
        if (renderer != null)
        {
            renderer.sharedMaterial = surfaceMat;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
            renderer.receiveShadows = false;
        }

        // 云壳：比表面大 0.4%
        if (cloudProto != null)
        {
            var go = MakeShell("EarthClouds", 1.004f);
            cloudMat = new Material(cloudProto) { name = "EarthClouds_rt" };
            if (cloudTex != null)
            {
                cloudMat.SetTexture("_CloudTex", cloudTex);
            }

            cloudMat.SetFloat("_Opacity", 0.80f);
            go.GetComponent<MeshRenderer>().sharedMaterial = cloudMat;
            clouds = go.transform;
        }

        // 大气：两层壳
        if (atmoProto != null)
        {
            var inner = MakeShell("AtmosphereInner", 1.025f);
            innerMat = new Material(atmoProto) { name = "AtmosphereInner_rt" };
            innerMat.SetColor("_Color", new Color(0.20f, 0.44f, 0.95f, 1f));
            innerMat.SetFloat("_Power", 6.5f);      // 边缘光要"贴边"，否则又是一圈厚环
            innerMat.SetFloat("_Intensity", 0.55f);
            innerMat.SetFloat("_SunBoost", 1.4f);   // 向阳侧更亮（真实的行星大气就是这样）
            innerMat.SetFloat("_AlphaMax", 0.35f);
            inner.GetComponent<MeshRenderer>().sharedMaterial = innerMat;
            atmoInner = inner.transform;

            var outer = MakeShell("AtmosphereOuter", 1.09f);
            outerMat = new Material(atmoProto) { name = "AtmosphereOuter_rt" };
            outerMat.SetColor("_Color", new Color(0.12f, 0.26f, 0.72f, 1f));
            outerMat.SetFloat("_Power", 5.0f);
            outerMat.SetFloat("_Intensity", 0.35f);
            outerMat.SetFloat("_SunBoost", 1.5f);
            outerMat.SetFloat("_AlphaMax", 0.18f);
            outerMat.SetFloat("_Forward", 0.7f);
            outer.GetComponent<MeshRenderer>().sharedMaterial = outerMat;
            atmoOuter = outer.transform;
        }

        ApplySunDirection();
    }

    /// <summary>
    /// 场景里的"Star"是那颗看得见的橙色恒星，而平行光的方向原来是随手写的 —— 两者对不上，
    /// 结果地球的昼夜分界和"太阳在哪边"矛盾。这里把平行光方向对齐到恒星方位，
    /// 所有物体（地球、舰船）的光照就都统一了。
    /// </summary>
    private void AlignSunWithStar()
    {
        var star = GameObject.Find("Star");
        if (star == null || sun == null)
        {
            return;
        }

        var toStar = (star.transform.position - transform.position).normalized;
        if (toStar.sqrMagnitude < 0.001f)
        {
            return;
        }

        sun.transform.rotation = Quaternion.LookRotation(-toStar, Vector3.up);
    }

    private void Update()
    {
        // 云比地表多转一点点（差速自转）——"活的地球"最便宜的一招
        spin += Time.deltaTime * 4f * CloudSpinFactor;
        if (clouds != null)
        {
            clouds.localRotation = Quaternion.Euler(0f, spin, 0f);
        }

        ApplySunDirection();
    }

    private void ApplySunDirection()
    {
        if (sun == null)
        {
            return;
        }

        var dir = -sun.transform.forward;   // 从行星指向太阳
        var v = new Vector4(dir.x, dir.y, dir.z, 0f);

        if (surfaceMat != null) surfaceMat.SetVector("_SunDirWS", v);
        if (cloudMat != null) cloudMat.SetVector("_SunDirWS", v);
        if (innerMat != null) innerMat.SetVector("_SunDirWS", v);
        if (outerMat != null) outerMat.SetVector("_SunDirWS", v);
    }

    private GameObject MakeShell(string name, float scale)
    {
        var go = new GameObject(name);
        go.transform.SetParent(transform, false);
        go.transform.localScale = Vector3.one * scale;
        go.transform.localPosition = Vector3.zero;

        // 用球体网格 + 顶点法线（法线要朝外，边缘光才正确）
        var filter = go.AddComponent<MeshFilter>();
        var source = GetComponent<MeshFilter>();
        if (source != null && source.sharedMesh != null)
        {
            filter.sharedMesh = source.sharedMesh;
        }
        else
        {
            // 兜底：直接用运行时球体网格（不要用 Resources.GetBuiltinResource<Mesh>，名字各版本不一致）
            var temp = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            filter.sharedMesh = temp.GetComponent<MeshFilter>().sharedMesh;
            Destroy(temp);
        }

        var renderer = go.AddComponent<MeshRenderer>();
        renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        renderer.receiveShadows = false;
        return go;
    }

    private static Light FindSun()
    {
        var go = GameObject.Find("Sun Light");
        if (go != null)
        {
            var light = go.GetComponent<Light>();
            if (light != null)
            {
                return light;
            }
        }

        return RenderSettings.sun;
    }
}
