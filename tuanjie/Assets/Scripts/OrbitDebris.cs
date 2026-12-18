using UnityEngine;

/// <summary>
/// 近地轨道"碎石带"改造。
///
/// 设定纠正（用户）：这场战争发生在**地球近地轨道**，故事不是太阳系外围。
/// 那么"一圈密密麻麻的小行星"就说不通了 —— 近地轨道上满是巡航舰、护航舰和被打爆的残骸，
/// 不该是一圈天然小行星带。
///
/// 做法（都在运行时，不动场景资产）：
///   ① 数量压到 ~30%，剩下的零星散布 → 读作"轨道碎片"而不是"带"
///   ② 形状拉长压扁（2.6 : 0.5 : 1.1）+ 随机姿态 → 读作"被炸断的舰体结构"
///   ③ 给其中一部分贴上舰体涂装（复用资源里的舰船贴图），让它更像残骸而不是石块
///   ④ 恒星改成"远处的小太阳"：近地轨道上太阳是一个小亮盘，不该是 60 米外的橙色大球
/// </summary>
public class OrbitDebris : MonoBehaviour
{
    [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
    private static void Boot()
    {
        var belt = GameObject.Find("AsteroidBelt");
        if (belt == null)
        {
            return;
        }

        var hullTex = Resources.Load<Texture2D>("Textures/carrier_hull");
        var debrisMat = new Material(Shader.Find("Universal Render Pipeline/Lit"))
        {
            name = "OrbitDebris_mat",
            color = new Color(0.20f, 0.21f, 0.24f),
        };
        debrisMat.SetFloat("_Smoothness", 0.35f);
        debrisMat.SetFloat("_Cull", 0f);
        if (hullTex != null)
        {
            debrisMat.mainTexture = hullTex;
            debrisMat.SetTexture("_BaseMap", hullTex);
        }

        var rnd = new System.Random(20260914);
        var kept = 0;
        var children = belt.transform.childCount;
        for (var i = 0; i < children; i++)
        {
            var child = belt.transform.GetChild(i);
            // 确定性稀疏化：每 10 个留 3 个，且刻意留得不均匀（真碎片不会均匀分布）
            var keep = rnd.NextDouble() < 0.3;
            child.gameObject.SetActive(keep);
            if (!keep)
            {
                continue;
            }

            kept++;
            // 拉长压扁 → 舰体结构感；三大轴随机姿态 → 翻滚的残骸
            var stretch = 1.6f + (float)rnd.NextDouble() * 1.6f;
            var s = child.localScale;
            child.localScale = new Vector3(s.x * stretch, s.y * 0.45f, s.z * (0.9f + (float)rnd.NextDouble() * 0.5f));
            child.localRotation = Random.rotationUniform;

            var renderer = child.GetComponent<MeshRenderer>();
            if (renderer != null)
            {
                // 三分之一带舰体涂装、其余是裸金属断面
                renderer.sharedMaterial = rnd.NextDouble() < 0.34 ? debrisMat : renderer.sharedMaterial;
                renderer.shadowCastingMode = UnityEngine.Rendering.ShadowCastingMode.Off;
                renderer.receiveShadows = false;
            }
        }

        Debug.Log($"[OrbitDebris] 近地轨道碎石带：{children} → {kept} 块（改读作轨道残骸）");
    }

    /// <summary>
    /// 近地轨道视角下的太阳：小亮盘 + 远处，而不是 60 米外的橙色球。
    /// （星空/行星都在同一套坐标里，太阳一旦"近"，整个尺度感就崩了。）
    /// </summary>
    public static void FixSunScale()
    {
        var star = GameObject.Find("Star");
        if (star == null)
        {
            return;
        }

        // ⚠️ 这是恒星参数的**唯一权威**：CinematicDemo.Start 在升空演出之后调用它，
        // 会覆盖 SpaceVisuals.PlaceKeyStar 里设的值。两处都改才算真的改（踩过一次：
        // 只改 PlaceKeyStar，跑抓图发现太阳纹丝不动）。
        star.transform.position = new Vector3(-1400f, 620f, -2600f);
        star.transform.localScale = Vector3.one * 26f;

        var renderer = star.GetComponent<MeshRenderer>();
        if (renderer != null && renderer.sharedMaterial != null)
        {
            var m = renderer.sharedMaterial;
            m.EnableKeyword("_EMISSION");
            // 14 倍 HDR 在 Bloom 下会糊成一个视直径 ~14° 的"柔白大球"，读起来像月亮而不是太阳。
            // 5 倍时本体仍是过曝的点，眩光交给后处理 —— 参考视频里的太阳就是这个量级。
            m.SetColor("_EmissionColor", new Color(1f, 0.96f, 0.88f) * 5f);
            m.color = new Color(1f, 0.98f, 0.94f);
        }
    }
}
