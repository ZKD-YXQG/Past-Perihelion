using UnityEngine;

/// <summary>
/// 天空导演：把"参考视频逐秒采样的天空颜色"变成一张关键帧表，驱动 LaunchSkyDome。
///
/// 这张表是整个升空段观感的总开关。颜色不是拍脑袋定的：
/// 用 ffmpeg 对参考视频 1fps 抽帧后，在每帧的 (0.5w,0.07h)/(0.5w,0.27h)/(0.5w,0.46h)
/// 等位置取样得到的 sRGB 值，再按演出时间轴（0-34s 对应视频 24-100s）归位。
/// 改动任何一格之前，先去看 docs/参考-COD13升空段施工规格-v2.md 里的采样表。
///
/// 六段天空曲线（演出时间）：
///   0-12s  地表黄昏：天顶灰蓝、地平线暖橙
///   12-20s 爬升初期：暖橙地平线带上移、天顶转苍白
///   20-24s 云内：整屏青灰（teal），辉光收弱
///   24-26s 出云瞬间：奶白眩光闪（曝光抬到 1.35）
///   26-29s 云顶之上：**深蓝**（#325278 一族）+ 被夕阳染橙的云顶
///   29-34s 大气稀薄：石板蓝 -> 提亮的黑（#101211，不是纯黑）
/// </summary>
public class SkyDirector : MonoBehaviour
{
    private struct Key
    {
        public float t;
        public Color zenith;
        public Color mid;
        public Color horizon;
        public Color glow;
        public float glowPower;
        public float glowWidth;
        public float sunIntensity;
        public float sunElev;      // 度
        public float sunAzim;      // 度，0 = 镜头正前方，负 = 左
        public float exposure;
    }

    private static Color Hex(string s)
    {
        Color c;
        if (!ColorUtility.TryParseHtmlString(s, out c))
        {
            c = Color.magenta;
        }

        // ⚠️ 本工程是 **Gamma 色彩空间**（ProjectSettings 里 m_ActiveColorSpace: 0），
        // 管线不会在末段做 linear→sRGB 转换，所以采样值必须**原样**使用。
        // 早期版本在这里做了 GammaToLinearSpace：结果 #4E6E92 被当成 0.076 的线性值直接写屏，
        // 显示出来是 #132849 的黑蓝 —— 抓图里整片天空发黑就是这个原因（日志里 zen=132849 可复现）。
        return new Color(c.r, c.g, c.b, 1f);
    }

    private static readonly Key[] Keys =
    {
        // 0-12s：参考视频的地面段是**阴天/烟尘漫射光**，不是晴天直射 —— 太阳压到很弱，
        // 靠 glowPower 把天光铺开（这里给 2.0+ 会立刻变成"大晴天"，空气感和参考对不上）。
        new Key { t = 0f,   zenith = Hex("#4E6E92"), mid = Hex("#8FB0C8"), horizon = Hex("#C7D9E7"), glow = Hex("#E8C79A"), glowPower = 0.55f, glowWidth = 0.18f, sunIntensity = 0.80f, sunElev = 14f, sunAzim = 18f,  exposure = 1.05f },
        new Key { t = 7.5f, zenith = Hex("#4E6E92"), mid = Hex("#8FB0C8"), horizon = Hex("#C7D9E7"), glow = Hex("#E8C79A"), glowPower = 0.65f, glowWidth = 0.17f, sunIntensity = 0.90f, sunElev = 12f, sunAzim = 16f,  exposure = 1.05f },
        new Key { t = 12f,  zenith = Hex("#7E93A8"), mid = Hex("#9FBCCB"), horizon = Hex("#D9B088"), glow = Hex("#F0A860"), glowPower = 0.90f, glowWidth = 0.12f, sunIntensity = 2.2f, sunElev = 7f,  sunAzim = 12f,  exposure = 1.10f },
        new Key { t = 17f,  zenith = Hex("#A9B4BE"), mid = Hex("#A1B7C4"), horizon = Hex("#E0B088"), glow = Hex("#F2A85E"), glowPower = 1.10f, glowWidth = 0.10f, sunIntensity = 2.6f, sunElev = 6f,  sunAzim = 8f,   exposure = 1.15f },
        new Key { t = 21f,  zenith = Hex("#5E8A8C"), mid = Hex("#578489"), horizon = Hex("#6E9AA0"), glow = Hex("#9FB8B4"), glowPower = 0.50f, glowWidth = 0.20f, sunIntensity = 1.4f, sunElev = 8f,  sunAzim = 0f,   exposure = 1.00f },
        new Key { t = 24f,  zenith = Hex("#A8B4B6"), mid = Hex("#BCC6C6"), horizon = Hex("#DADEDD"), glow = Hex("#F5E9C8"), glowPower = 1.70f, glowWidth = 0.30f, sunIntensity = 3.2f, sunElev = 10f, sunAzim = -8f,  exposure = 1.35f },
        new Key { t = 26f,  zenith = Hex("#24406B"), mid = Hex("#395A7D"), horizon = Hex("#86A8C2"), glow = Hex("#F2C48A"), glowPower = 0.90f, glowWidth = 0.14f, sunIntensity = 3.0f, sunElev = 16f, sunAzim = -16f, exposure = 1.15f },
        // 29s 之后进入太空：**地平辉光和太阳全部熄掉**。太空里没有"地平线"，
        // 留着那圈暖橙会被读成"日出"；太阳交给太空段自己的 flare 广告牌，
        // 两边都不关的话同一帧会出现两颗太阳。sunIntensity 必须归零而不是"调小"——
        // 光晕在 48 次幂下仍有几度宽，调到 0.3 也会在画面底部留一块散光。
        new Key { t = 29f,  zenith = Hex("#131A24"), mid = Hex("#222B34"), horizon = Hex("#38444E"), glow = Hex("#000000"), glowPower = 0.00f, glowWidth = 0.12f, sunIntensity = 0.00f, sunElev = 26f, sunAzim = -24f, exposure = 0.95f },
        new Key { t = 31.5f,zenith = Hex("#0C0F13"), mid = Hex("#10141A"), horizon = Hex("#161B21"), glow = Hex("#000000"), glowPower = 0.00f, glowWidth = 0.10f, sunIntensity = 0.00f, sunElev = 34f, sunAzim = -30f, exposure = 0.80f },
        new Key { t = 34f,  zenith = Hex("#0B0D10"), mid = Hex("#0D1014"), horizon = Hex("#101418"), glow = Hex("#000000"), glowPower = 0.00f, glowWidth = 0.10f, sunIntensity = 0.00f, sunElev = 38f, sunAzim = -34f, exposure = 0.75f },
    };

    private Material material;
    private Transform dome;
    private Camera cam;
    private int lastLogBucket = -1;

    /// <summary>云内眩光（0-1），由 LaunchScenery 按"相机是否夹在云层里"写入。</summary>
    public float CloudGlare { get; set; }

    public void Attach(Camera camera)
    {
        cam = camera;

        // 优先用 Resources 里的材质资产：只靠 Shader.Find 的 shader 会被真机构建剥离，
        // 到了鸿蒙设备上天空会直接消失（这个坑 CloudLayer 已经踩过一次）。
        var asset = Resources.Load<Material>("LaunchSkyDome");
        if (asset != null)
        {
            material = new Material(asset) { name = "LaunchSkyDome_mat" };
        }
        else
        {
            var shader = Shader.Find("SolarSystem/LaunchSkyDome");
            if (shader == null)
            {
                Debug.LogWarning("[Sky] 找不到 LaunchSkyDome shader，天空将退回相机清屏色");
                return;
            }

            material = new Material(shader) { name = "LaunchSkyDome_mat" };
        }

        var go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
        go.name = "LaunchSkyDome";
        Destroy(go.GetComponent<Collider>());
        dome = go.transform;
        // 内置球直径是 1，所以 localScale = 2 × 半径。半径必须留在远裁剪面以内，
        // 否则整个穹顶会被裁掉、只剩清屏色（相机 far=5000，这里取 40%）。
        var radius = cam != null ? cam.farClipPlane * 0.40f : 1200f;
        dome.localScale = Vector3.one * (radius * 2f);
        go.GetComponent<MeshRenderer>().sharedMaterial = material;
        go.GetComponent<MeshRenderer>().shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        go.GetComponent<MeshRenderer>().receiveShadows = false;

        if (cam != null)
        {
            cam.clearFlags = CameraClearFlags.SolidColor;
            cam.backgroundColor = Color.black;
        }
    }

    /// <summary>演出结束（切换回太空）时把穹顶拆掉，否则它会一直罩在太空场景外面。</summary>
    public void Detach()
    {
        if (dome != null)
        {
            Destroy(dome.gameObject);
            dome = null;
        }

        material = null;
    }

    private void LateUpdate()
    {
        // 穹顶永远套在相机上（半径 6000，远裁剪面之内）
        if (dome != null && cam != null)
        {
            dome.position = cam.transform.position;
        }
    }

    public void Tick(float t)
    {
        if (material == null)
        {
            return;
        }

        var a = Keys[0];
        var b = Keys[Keys.Length - 1];
        for (var i = 0; i < Keys.Length - 1; i++)
        {
            if (t >= Keys[i].t && t <= Keys[i + 1].t)
            {
                a = Keys[i];
                b = Keys[i + 1];
                break;
            }
        }

        var k = Mathf.Clamp01((t - a.t) / Mathf.Max(0.001f, b.t - a.t));
        k = k * k * (3f - 2f * k);   // smoothstep，避免关键帧之间出现折线感

        var glare = Mathf.Clamp01(CloudGlare);

        // 抓图时打一行状态，方便事后核对"天空到底有没有被驱动"
        // （只在 SOLAR_SHOT=1 的自动抓图里输出，正常游玩不刷日志）
        if (lastLogBucket != Mathf.FloorToInt(t * 0.5f))
        {
            lastLogBucket = Mathf.FloorToInt(t * 0.5f);
            if (System.Environment.GetEnvironmentVariable("SOLAR_SHOT") == "1")
            {
                var camY = cam != null ? cam.transform.position.y : -1f;
                var domeY = dome != null ? dome.position.y : -1f;
                Debug.Log($"[Sky] t={t:F1} zen={ColorUtility.ToHtmlStringRGB(Color.Lerp(a.zenith, b.zenith, k))} " +
                          $"glare={glare:F2} camY={camY:F0} domeY={domeY:F0}");
            }
        }

        material.SetColor("_Zenith", Color.Lerp(a.zenith, b.zenith, k));
        material.SetColor("_Mid", Color.Lerp(a.mid, b.mid, k));
        material.SetColor("_Horizon", Color.Lerp(a.horizon, b.horizon, k));
        material.SetColor("_Glow", Color.Lerp(a.glow, b.glow, k));

        // 诊断开关：把整颗穹顶染成洋红，用来一次性回答"天穹到底有没有被别的东西挡住"。
        // 打开后若画面仍是黑的 → 挡住它的是几何体；若变洋红 → 穹顶可见，问题在颜色曲线。
        if (System.Environment.GetEnvironmentVariable("SOLAR_SKY_DEBUG") == "1")
        {
            material.SetColor("_Zenith", Color.magenta);
            material.SetColor("_Mid", Color.magenta);
            material.SetColor("_Horizon", Color.magenta);
            material.SetFloat("_SunIntensity", 0f);
        }
        material.SetFloat("_GlowPower", Mathf.Lerp(a.glowPower, b.glowPower, k) + glare * 1.2f);
        material.SetFloat("_GlowWidth", Mathf.Lerp(a.glowWidth, b.glowWidth, k) + glare * 0.25f);
        material.SetFloat("_SunIntensity", Mathf.Lerp(a.sunIntensity, b.sunIntensity, k) + glare * 1.5f);
        material.SetFloat("_Exposure", Mathf.Lerp(a.exposure, b.exposure, k) + glare * 0.35f);

        var elev = Mathf.Lerp(a.sunElev, b.sunElev, k) * Mathf.Deg2Rad;
        var azim = Mathf.Lerp(a.sunAzim, b.sunAzim, k) * Mathf.Deg2Rad;
        var dir = new Vector3(Mathf.Sin(azim) * Mathf.Cos(elev), Mathf.Sin(elev), Mathf.Cos(azim) * Mathf.Cos(elev));
        material.SetVector("_SunDir", new Vector4(dir.x, dir.y, dir.z, 0f));

        // 主光方向跟着太阳走：舰体/云层的受光面才和天空对得上
        var sun = GameObject.Find("Directional Light");
        if (sun != null)
        {
            sun.transform.rotation = Quaternion.LookRotation(-dir, Vector3.up);
        }
    }

#if UNITY_EDITOR
    /// <summary>把材质落成 Resources 资产，避免真机构建时 shader 被剥离。</summary>
    [UnityEditor.MenuItem("Solar/烘焙 LaunchSkyDome 材质到 Resources")]
    private static void BakeMaterial()
    {
        var shader = Shader.Find("SolarSystem/LaunchSkyDome");
        if (shader == null)
        {
            return;
        }

        var mat = new Material(shader) { name = "LaunchSkyDome" };
        UnityEditor.AssetDatabase.CreateAsset(mat, "Assets/Resources/LaunchSkyDome.mat");
        UnityEditor.AssetDatabase.SaveAssets();
    }
#endif
}
