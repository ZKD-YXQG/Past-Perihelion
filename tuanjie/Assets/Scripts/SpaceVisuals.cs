using UnityEngine;

/// <summary>
/// 太空背景的运行时修补。
///
/// 星空是"一堆广告牌面片"拼的，如果材质上没有柔光圆点贴图，每颗星就是一个**硬边白方块**
/// （用户原话："这个方形的星空也很怪"）。场景里的三层星空本来在编辑器里贴了贴图，
/// 但路径/材质一旦变化就会退回方块 —— 这里在运行时兜一层，保证永远是圆点。
/// </summary>
public static class SpaceVisuals
{
    private static readonly string[] StarLayers = { "Stars_Cool", "Stars_Warm", "Stars_Dim" };

    public static void ApplyStarDots()
    {
        // 运行时生成圆点贴图，原因有两个：
        //   ① 资产版 StarDot.png 带 mipmap，星星在屏幕上只有几个像素时采样到的是**被平均过的**
        //      mip（整块接近白色）→ 又变回白方块（上一轮抓图确认）；
        //   ② 顺手把材质改成加性混合，黑边彻底消失（不依赖 alpha 通道）。
        var dot = BuildDotTexture(32);

        var patched = 0;
        foreach (var name in StarLayers)
        {
            var go = GameObject.Find(name);
            if (go == null)
            {
                continue;
            }

            var renderer = go.GetComponent<MeshRenderer>();
            if (renderer == null || renderer.sharedMaterial == null)
            {
                continue;
            }

            // 用副本，别改到场景资产本体
            var material = new Material(renderer.sharedMaterial);
            material.mainTexture = dot;
            if (material.HasProperty("_BaseMap"))
            {
                material.SetTexture("_BaseMap", dot);
            }

            var c = material.color;
            material.color = new Color(c.r, c.g, c.b, 1f);

            if (material.HasProperty("_Surface"))
            {
                material.SetFloat("_Surface", 1f);
                material.SetFloat("_Blend", 2f);      // Additive
                material.SetFloat("_SrcBlend", (float)UnityEngine.Rendering.BlendMode.SrcAlpha);
                material.SetFloat("_DstBlend", (float)UnityEngine.Rendering.BlendMode.One);
                material.SetFloat("_ZWrite", 0f);
                material.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
                material.renderQueue = (int)UnityEngine.Rendering.RenderQueue.Transparent;
            }

            renderer.sharedMaterial = material;
            patched++;
        }

        if (patched > 0)
        {
            Debug.Log($"[Space] 星空已换成柔光圆点（{patched} 层）");
        }
    }

    private static Texture2D BuildDotTexture(int size)
    {
        var tex = new Texture2D(size, size, TextureFormat.RGBA32, false)
        {
            name = "StarDotRuntime",
            wrapMode = TextureWrapMode.Clamp,
            filterMode = FilterMode.Bilinear,
            // 关键：**不要 mipmap**（这就是方块星的真凶）
        };

        var pixels = new Color32[size * size];
        for (var y = 0; y < size; y++)
        {
            for (var x = 0; x < size; x++)
            {
                var dx = (x + 0.5f) / size * 2f - 1f;
                var dy = (y + 0.5f) / size * 2f - 1f;
                var d = Mathf.Sqrt(dx * dx + dy * dy);
                var a = Mathf.Clamp01(Mathf.Exp(-d * d * 5.5f));
                pixels[y * size + x] = new Color32(255, 255, 255, (byte)(a * 255f));
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);
        return tex;
    }

    /// <summary>
    /// 恒星本体：确保是自发光的橙色球（它一旦变暗整段太空戏就没了主光感），
    /// 并把它挪到**主镜头背后偏上**的位置 —— 光照方向要和它一致，
    /// 否则地球正好背光、小行星全成黑剪影（上一轮抓图就是这个状态）。
    /// </summary>
    public static void PlaceKeyStar()
    {
        var star = GameObject.Find("Star");
        if (star == null)
        {
            return;
        }

        // 恒星本体是**远景**：放到 5km 外的左上方向、本体缩小。
        // 原来放在 (-60,34,-150)（离主战场 150m），一颗直径几十米的球在近处看起来
        // 就是个"柔白大球"而不是"过曝的太阳" —— 参考视频里太阳是左上角一个点 + 眩光。
        star.transform.position = new Vector3(-2600f, 900f, 4200f);
        star.transform.localScale = Vector3.one * 26f;

        var renderer = star.GetComponent<MeshRenderer>();
        if (renderer != null && renderer.sharedMaterial != null)
        {
            var material = renderer.sharedMaterial;
            material.EnableKeyword("_EMISSION");
            // HDR 拉高 → 交给 Bloom 推出眩光；本体保持小
            // 14 倍 HDR 会被 Bloom 推成一个 14° 的"柔白大球"（抓图确认）。
            // 太阳要读成"过曝的点"，所以本体亮度收到 5 倍，剩下的靠后期眩光。
            material.SetColor("_EmissionColor", new Color(1f, 0.80f, 0.52f) * 5f);
            material.color = new Color(1f, 0.88f, 0.62f);
        }
    }

    /// <summary>
    /// 行星护盾：剧情里"地球护盾被攻击"需要它存在，但之前那层灰白太厚，把地球糊成一团雾。
    /// 压到只剩边缘一层薄光。
    /// </summary>
    public static void SoftenPlanetShield()
    {
        var shield = GameObject.Find("PlanetShield");
        if (shield == null)
        {
            return;
        }

        var renderer = shield.GetComponent<MeshRenderer>();
        if (renderer == null || renderer.sharedMaterial == null)
        {
            return;
        }

        var material = renderer.sharedMaterial;
        var c = material.color;
        material.color = new Color(c.r, c.g, c.b, 0.045f);
        if (material.HasProperty("_BaseColor"))
        {
            material.SetColor("_BaseColor", new Color(c.r, c.g, c.b, 0.045f));
        }

        shield.transform.localScale = Vector3.one * 1.045f;   // 从 1.14 收薄，别再糊住地球
    }

    /// <summary>
    /// 演出收尾的太空构图（参考视频 90-100s）：
    ///   ① 地球不是悬在正中的发光小球，而是一条**弧边压在画面右下**（limb 构图）；
    ///   ② 太阳从左上进画，带 lens flare 环；
    ///   ③ 小行星带推远 4 倍并压暗 —— 读成"远处一条带"，不是糊在镜头前的纸屑；
    ///   ④ 星空提亮，黑场里必须有星。
    /// </summary>
    /// <summary>
    /// 收尾构图的**安全外壳**：真机上这些程序化物件一旦创建失败（例如引擎剥掉了 MeshCollider），
    /// 异常会顺着调用栈把调用方剩下的收尾动作全部跳过 —— 上一版就是这样导致座舱 HUD 一直挂在屏幕上。
    /// 所以这里统一兜住：构图失败最多没有特效，绝不能影响演出流程。
    /// </summary>
    public static void ComposeEnding(Camera cam)
    {
        try
        {
            ComposeEndingInternal(cam);
        }
        catch (System.Exception e)
        {
            Debug.LogWarning("[Ending] 收尾构图失败（已忽略，流程继续）：" + e.Message);
        }
    }

    private static void ComposeEndingInternal(Camera cam)
    {
        if (cam == null)
        {
            cam = Camera.main;
        }

        if (cam == null)
        {
            return;
        }

        var fwd = cam.transform.forward;
        var right = cam.transform.right;
        var up = cam.transform.up;

        // ① 行星 limb：球心放到右下方向，视半径约 40° → 弧边横切右下角
        var planet = GameObject.Find("Planet");
        if (planet != null)
        {
            foreach (var b in planet.GetComponents<MonoBehaviour>())
            {
                b.enabled = false;   // 冻住自转/轨道脚本，构图才稳
            }

            // 地球在**下方**、太阳在**左上**（参考视频 94-100s 的构图）。
            // ⚠️ 必须用世界坐标，不能用"相机前 3000m"：升空结束后五幕太空戏会把相机重新对准
            // 原点附近的舰队，相机相对坐标算出来的地球会飘到画面顶上（抓图里"地球在天上"）。
            // 球心距原点约 3.8km、半径 2.4km → 弧边落在舰队下方约 8°。
            // ⚠️ 尺度是真机验证才暴露的问题：半径 2400 的球放在离原点 3.8km 处，
            // 相机（舰队附近）到地表只有 ~1.4km → 大气壳把整个画面糊成一片白
            // （真机截图 `device/t3.jpeg`）。这里按"弧边落在舰队下方 15° 左右"反推：
            // 角半径 ≈ 15°、距离 2km → 半径 ≈ 520。
            planet.transform.position = new Vector3(300f, -1060f, 1700f);
            planet.transform.localScale = Vector3.one * 1040f;
        }

        // ② 太阳眩光广告牌（加性 + HDR，Bloom 推出星芒）
        var flare = GameObject.Find("EndingSunFlare");
        if (flare == null)
        {
            flare = GameObject.CreatePrimitive(PrimitiveType.Quad);
            flare.name = "EndingSunFlare";
            Object.Destroy(flare.GetComponent<Collider>());
            var renderer = flare.GetComponent<MeshRenderer>();
            var shader = Shader.Find("Universal Render Pipeline/Particles/Unlit")
                         ?? Shader.Find("Unlit/Transparent");
            var mat = new Material(shader) { name = "EndingSunFlare_mat" };
            mat.mainTexture = BuildFlareTexture(256);
            var hdr = new Color(1f, 0.86f, 0.62f, 1f) * 3.2f;
            mat.color = hdr;
            if (mat.HasProperty("_BaseColor"))
            {
                mat.SetColor("_BaseColor", hdr);
            }

            if (mat.HasProperty("_Surface"))
            {
                mat.SetFloat("_Surface", 1f);
                mat.SetFloat("_Blend", 2f);
                mat.SetFloat("_SrcBlend", (float)UnityEngine.Rendering.BlendMode.SrcAlpha);
                mat.SetFloat("_DstBlend", (float)UnityEngine.Rendering.BlendMode.One);
                mat.SetFloat("_ZWrite", 0f);
                mat.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
                mat.renderQueue = (int)UnityEngine.Rendering.RenderQueue.Transparent;
            }

            renderer.sharedMaterial = mat;
            renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
        }

        flare.transform.position = new Vector3(-1700f, 1250f, 3400f);
        flare.transform.rotation = Quaternion.LookRotation(-fwd);
        // ⚠️ 广告牌不能大：520m 摆在 4km 外＝视直径 7°+，加上贴图的柔核就变成
        // 一个"白鸡蛋"而不是太阳。收到 150 是个 2° 的光点，剩下的眩光交给 Bloom。
        flare.transform.localScale = Vector3.one * 150f;

        // ③ 小行星带推远压暗
        var belt = GameObject.Find("AsteroidBelt");
        if (belt != null && planet != null)
        {
            // ⚠️ 不要 scale *= 4：那会把**碎块本身**放大 4 倍，从相机看反而更像"近处的石头"。
            // 推远靠 position，块体要缩小。
            foreach (var child in belt.GetComponentsInChildren<Transform>())
            {
                if (child != belt.transform)
                {
                    child.localScale *= 0.35f;
                }
            }
            foreach (var r in belt.GetComponentsInChildren<Renderer>())
            {
                if (r.sharedMaterial == null)
                {
                    continue;
                }

                var m = new Material(r.sharedMaterial);
                m.color = new Color(m.color.r * 0.22f, m.color.g * 0.22f, m.color.b * 0.22f, m.color.a);
                r.sharedMaterial = m;
            }
        }

        // ④ 星空提亮
        foreach (var name in StarLayers)
        {
            var go = GameObject.Find(name);
            if (go == null)
            {
                continue;
            }

            var r = go.GetComponent<MeshRenderer>();
            if (r == null || r.sharedMaterial == null)
            {
                continue;
            }

            var m = new Material(r.sharedMaterial);
            m.color = new Color(m.color.r * 1.8f, m.color.g * 1.8f, m.color.b * 1.8f, m.color.a);
            r.sharedMaterial = m;
        }

    }

    /// <summary>太阳眩光贴图：高斯核 + 一圈淡彩虹环（参考视频 94-100s 的 lens flare）。</summary>
    private static Texture2D BuildFlareTexture(int size)
    {
        var tex = new Texture2D(size, size, TextureFormat.RGBA32, false)
        {
            name = "SunFlareRuntime",
            wrapMode = TextureWrapMode.Clamp,
            filterMode = FilterMode.Bilinear,
        };

        var pixels = new Color32[size * size];
        for (var y = 0; y < size; y++)
        {
            for (var x = 0; x < size; x++)
            {
                var dx = (x + 0.5f) / size * 2f - 1f;
                var dy = (y + 0.5f) / size * 2f - 1f;
                var d = Mathf.Sqrt(dx * dx + dy * dy);
                var core = Mathf.Exp(-d * d * 42f);
                var ring = Mathf.Exp(-Mathf.Pow((d - 0.55f) / 0.05f, 2f)) * 0.22f;
                var hue = Mathf.Atan2(dy, dx) / (2f * Mathf.PI) + 0.5f;
                var rc = 0.5f + 0.5f * Mathf.Cos(hue * 6.283f);
                var gc = 0.5f + 0.5f * Mathf.Cos((hue + 0.33f) * 6.283f);
                var bc = 0.5f + 0.5f * Mathf.Cos((hue + 0.66f) * 6.283f);
                var a = Mathf.Clamp01(core + ring);
                var r = Mathf.Clamp01(core + ring * rc);
                var g = Mathf.Clamp01(core + ring * gc);
                var b = Mathf.Clamp01(core + ring * bc);
                pixels[y * size + x] = new Color32((byte)(r * 255), (byte)(g * 255), (byte)(b * 255), (byte)(a * 255));
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);
        return tex;
    }
}
