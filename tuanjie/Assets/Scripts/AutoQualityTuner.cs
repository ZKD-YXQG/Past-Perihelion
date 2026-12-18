using System.Collections.Generic;
using System.Text;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;

/// <summary>
/// 逐项画质自动校准（差异化核心）。
///
/// 不选「高中低预设」，而是逐项测量**每台设备的边际成本**，再在帧预算内做背包，
/// 最大化「观感价值」总和 —— 同一条预算在不同 GPU 上的最优分配是不一样的。
///
/// 测量方法：配对 A/B。对每个特性按档位依次开固定时长窗口（每帧采样），
/// 用窗口内帧时间的**中位数**作代表值，相对最高档的差 = 该档位省下的毫秒。
/// 测量期间必须**解除锁帧**（targetFrameRate = -1），否则帧时间被限帧钉死，差值全被吃掉。
/// </summary>
public class AutoQualityTuner : MonoBehaviour
{
    public enum Phase
    {
        Idle,
        Probing,      // 未放大的真实帧时间（判断设备是不是本来就在面板上限）
        Amplifying,
        Measuring,
        AwaitingSteady, // 逐项测完，等正式演出开始再做真实基线（重量级测量不放在演出期，免得烤热设备）
        Verifying,    // 选完档位后撤掉放大负载，实测一遍
        Done,
    }

    private class Feature
    {
        public string label;
        public string[] levelNames;
        public float[] levelValues;    // 观感价值（0-1，作者标注）
        public float[] levelCostMs;    // 相对最高档省下的毫秒（0 = 最高档）
        public int chosenLevel;
        public System.Action<int> apply;
    }

    // 单个档位的测量窗口。
    // 用户 2026-09-15 要求"起飞段也算进帧率采样"，而校准窗口里的帧是要被排除的，
    // 所以窗口不能太长 —— 缩短后整段校准从 ~35s 压到 ~22s，起飞段能留下十几秒的干净帧。
    private const float WindowSeconds = 0.85f;
    // 真实基线窗口要**长**：短窗口落在哪一幕全看运气。
    // 真机上 1.1 秒正好落在最轻的第一幕 → 测出 16.67ms 判成"贴上限"，结果后面几幕掉到 46 FPS。
    // 12 秒能跨过第一、第二幕，读到的是这台设备真实的平均水平。
    private const float BaselineWindowSeconds = 8f;
    // 帧预算不再写死 16.67ms：跟着**实测的面板台阶**走。
    // 手机 60Hz → 16.7ms、游戏手机 144Hz → 6.9ms、主机/PC 120Hz → 8.3ms。
    // 这一步是为"多端多平台"（PC/主机，画质上限高得多）留的口子：同一套逐项测量，
    // 换平台只换预算与特性档位，不用改算法。
    private const float FrameBudgetMs = 16.67f; // 兜底值（未测到台阶时用）
    private const float HeadroomRatio = 0.95f;  // 留 5% 余量
    private const float AmplifyTargetMs = 40f;  // 负载放大目标：把基线顶到这里以上
    private const int MaxAmplifyLevel = 6;

    private GameObject stressRoot;
    private readonly List<GameObject> stressLayers = new List<GameObject>();
    private Material stressMaterial;
    private int amplifyLevel;
    private Camera mainCamera;

    private readonly List<Feature> features = new List<Feature>();
    private readonly List<float> windowFrames = new List<float>();
    private readonly List<float> windowMedians = new List<float>();

    private UniversalRenderPipelineAsset urp;
    private VolumeProfile volumeProfile;
    private GameObject asteroidBelt;
    private GameObject[] starLayers;
    private Material fogMaterial;

    private Phase phase = Phase.Idle;
    private int featureIndex;
    private int levelIndex;
    private float windowTimer;
    private int previousTargetFrameRate = 60;
    private bool baselineCaptured;

    public bool IsDone => phase == Phase.Done;
    /// <summary>
    /// 校准期间的相位（其它系统据此暂停跑分采样、显示进度）。
    /// 注意 `AwaitingSteady` **不算**：那一段在等跑分器攒数据，必须让跑分器继续采样，
    /// 否则会互相等成死锁。
    /// </summary>
    public bool PhaseIsMeasuring => phase != Phase.Idle && phase != Phase.Done && phase != Phase.AwaitingSteady;
    public string ProgressText { get; private set; } = string.Empty;
    public string Report { get; private set; } = string.Empty;
    public string CostReport { get; private set; } = string.Empty;
    public float BaselineMs { get; private set; }
    public float PredictedMs { get; private set; }
    public int AmplifyLevel => amplifyLevel;

    /// <summary>撤掉放大负载后的实测帧时间（ms）—— 这才是"这台设备现在到底跑多少"。</summary>
    public float UncappedMs { get; private set; }

    /// <summary>最终复核：按选中档位、撤掉放大负载，实测一遍的帧时间（ms）。</summary>
    public float VerifiedMs { get; private set; }

    /// <summary>
    /// 帧预算（ms）：面板台阶 × 余量系数，但**不允许低于一个面板台阶**。
    ///
    /// 真机教训（MatePad Air，2026-09-14）：面板 60Hz、台阶 16.67ms 时预算被算成 15.9ms，
    /// 而任何档位都不可能比台阶更快 → 把"推荐档位"一路逼到最低档，面板上出现
    /// "推荐：低档"却又写着"按预算 15.9ms 取舍"的矛盾结论。
    /// 60Hz 面板上"进预算"的正确含义是"能跑满 60 帧"，也就是帧时间 ≤ 一个台阶。
    /// </summary>
    public float BudgetMs
    {
        get
        {
            var step = Mathf.Max(4f, PresentStepMs);
            return Mathf.Max(step, step * HeadroomRatio);
        }
    }

    /// <summary>是否已经量到可用的逐项成本（结果面板据此决定要不要显示档位表）。</summary>
    public bool HasCostData => UncappedMs > 0f && features.Count > 0;

    /// <summary>
    /// 档位预设：0=极致 1=高 2=中 3=低。
    /// 规则很朴素 —— 每个特性取 min(档位序号, 该特性的最低档)，也就是说"低档"= 所有特性都拉到最低。
    /// 真实生效的配置仍是 Solve() 逐项背包的结果（Report 里那串），预设只是给玩家一个直观的对照。
    /// </summary>
    public float PredictedMsForTier(int tierIndex)
    {
        var ms = UncappedMs > 0f ? UncappedMs : VerifiedMs;
        for (var i = 0; i < features.Count; i++)
        {
            var f = features[i];
            var level = Mathf.Clamp(tierIndex, 0, f.levelNames.Length - 1);
            ms -= f.levelCostMs[level];
        }

        // 不可能比面板台阶还快
        return Mathf.Max(ms, Mathf.Max(1f, PresentStepMs) * 0.98f);
    }

    /// <summary>某一档的预测帧数（同样受面板刷新率封顶 —— 60Hz 面板上永远不可能显示 120 FPS）。</summary>
    public int PredictedFpsForTier(int tierIndex)
    {
        var fps = 1000f / Mathf.Max(0.01f, PredictedMsForTier(tierIndex));
        var cap = 1000f / Mathf.Max(0.01f, PresentStepMs);
        return Mathf.RoundToInt(Mathf.Min(fps, cap));
    }

    /// <summary>推荐档位 = 预测帧时间进预算的**最高**那一档（0=极致）。</summary>
    public int RecommendedTier()
    {
        for (var tier = 0; tier <= 3; tier++)
        {
            if (PredictedMsForTier(tier) <= BudgetMs)
            {
                return tier;
            }
        }

        return 3;
    }

    /// <summary>面板 refresh 台阶（present 量化步长，ms）。</summary>
    public float PresentStepMs { get; private set; } = 16.67f;

    /// <summary>true = 设备本来就在面板上限跑（无需降档，全部保持最高档）。</summary>
    public bool AtPanelCap { get; private set; }

    /// <summary>
    /// 由外部（PerformanceProbe）注入的面板台阶。探针在正式演出期间长时间采样，估得比
    /// 校准自己那 1.1 秒窗口稳得多 —— 校准窗口里只要掺进几个加载期的快帧，就会把台阶估成 9ms 那种鬼值。
    /// </summary>
    public void SetPresentStepMs(float ms)
    {
        if (ms >= 4f && ms <= 42f)
        {
            PresentStepMs = ms;
            externalStep = true;
        }
    }

    private bool externalStep;
    private bool steadyStarted;
    private float steadyWaitTimer;

    /// <summary>正式演出开始（起飞演出结束）时调用：此刻才做"真实基线"，并保证档位判定用的是它。</summary>
    public void OnSteadyPlaybackStart()
    {
        steadyStarted = true;
        if (phase == Phase.AwaitingSteady)
        {
            BeginProbing();
        }
    }

    private void BeginProbing()
    {
        foreach (var f in features)
        {
            f.chosenLevel = 0;
            f.apply?.Invoke(0);
        }

        amplifyLevel = 0;
        SetAmplifyLevel(0);
        phase = Phase.Probing;
        ProgressText = "画质校准：测真实帧时间…";
        steadyWaitTimer = 0f;
        ResetWindow();
    }

    // 结果面板画条形图用
    public int FeatureCount => features.Count;
    public string FeatureLabel(int i) => features[i].label;
    public string FeatureLevelName(int i) => features[i].levelNames[Mathf.Clamp(features[i].chosenLevel, 0, features[i].levelNames.Length - 1)];
    public float FeatureMaxCost(int i) => features[i].levelCostMs[features[i].levelCostMs.Length - 1];
    public float MaxCost
    {
        get
        {
            var max = 0.5f;
            foreach (var f in features)
            {
                max = Mathf.Max(max, f.levelCostMs[f.levelCostMs.Length - 1]);
            }

            return max;
        }
    }

    public void Initialize(VolumeProfile profile, Camera camera)
    {
        mainCamera = camera;
        volumeProfile = profile;
        urp = GraphicsSettings.defaultRenderPipeline as UniversalRenderPipelineAsset;
        asteroidBelt = GameObject.Find("AsteroidBelt");
        starLayers = new[] { GameObject.Find("Stars_Cool"), GameObject.Find("Stars_Warm"), GameObject.Find("Stars_Dim") };
        fogMaterial = Resources.Load<Material>("VolumetricFog");

        BuildFeatures();
        foreach (var f in features)
        {
            f.apply?.Invoke(0);
        }
    }

    private void BuildFeatures()
    {
        features.Clear();

        features.Add(new Feature
        {
            label = "渲染分辨率",
            levelNames = new[] { "100%", "85%", "70%" },
            levelValues = new[] { 1.00f, 0.72f, 0.45f },
            levelCostMs = new float[3],
            apply = level =>
            {
                if (urp != null)
                {
                    urp.renderScale = level switch { 0 => 1.00f, 1 => 0.85f, _ => 0.70f };
                }
            },
        });

        features.Add(new Feature
        {
            label = "抗锯齿",
            levelNames = new[] { "4x", "2x", "关" },
            levelValues = new[] { 0.60f, 0.40f, 0f },
            levelCostMs = new float[3],
            apply = level =>
            {
                if (urp != null)
                {
                    urp.msaaSampleCount = level switch { 0 => 4, 1 => 2, _ => 1 };
                }
            },
        });

        features.Add(new Feature
        {
            label = "阴影",
            levelNames = new[] { "高", "低", "关" },
            levelValues = new[] { 0.70f, 0.40f, 0f },
            levelCostMs = new float[3],
            apply = level =>
            {
                // 主光阴影：直接控制光源开关；阴影距离走 URP 资产（可运行时改）
                var sun = GameObject.Find("Sun Light")?.GetComponent<Light>();
                if (sun != null)
                {
                    sun.shadows = level < 2 ? LightShadows.Soft : LightShadows.None;
                }

                if (urp != null)
                {
                    urp.shadowDistance = level switch { 0 => 120f, 1 => 45f, _ => 0f };
                }
            },
        });

        features.Add(new Feature
        {
            label = "Bloom",
            levelNames = new[] { "开", "关" },
            levelValues = new[] { 0.50f, 0f },
            levelCostMs = new float[2],
            apply = level =>
            {
                if (volumeProfile != null && volumeProfile.TryGet<Bloom>(out var bloom))
                {
                    bloom.active = level == 0;
                }
            },
        });

        features.Add(new Feature
        {
            label = "小行星",
            levelNames = new[] { "100%", "50%", "0%" },
            levelValues = new[] { 0.45f, 0.30f, 0f },
            levelCostMs = new float[3],
            apply = level => SetAsteroidRatio(level switch { 0 => 1f, 1 => 0.5f, _ => 0f }),
        });

        features.Add(new Feature
        {
            label = "星空",
            levelNames = new[] { "3 层", "1 层", "关" },
            levelValues = new[] { 0.55f, 0.30f, 0f },
            levelCostMs = new float[3],
            apply = level =>
            {
                if (starLayers == null)
                {
                    return;
                }

                for (var i = 0; i < starLayers.Length; i++)
                {
                    if (starLayers[i] != null)
                    {
                        starLayers[i].SetActive(level == 0 || (level == 1 && i == 0));
                    }
                }
            },
        });

        // 体积雾：URP 没内置，是本项目自研的 raymarch 全屏 pass。
        // 行星大气（球形大气壳 raymarch）。太空里没有全局雾，只有行星周围那一层；
        // 移动 GPU 对逐像素循环特别敏感，所以它值得作为独立特性被逐项测量。
        features.Add(new Feature
        {
            label = "行星大气",
            levelNames = new[] { "高 16 步", "中 8 步", "低 4 步", "关" },
            levelValues = new[] { 0.85f, 0.70f, 0.45f, 0f },
            levelCostMs = new float[4],
            apply = level =>
            {
                if (fogMaterial == null)
                {
                    return;
                }

                fogMaterial.SetFloat("_Steps", level switch { 0 => 16f, 1 => 8f, 2 => 4f, _ => 4f });
                fogMaterial.SetFloat("_Density", level == 3 ? 0f : 0.55f);

                // 大气壳跟着行星走（行星是半径 0.5 的球，缩放 9 → 半径 4.5）
                var planet = GameObject.Find("Planet");
                if (planet != null)
                {
                    var radius = planet.transform.localScale.x * 0.5f;
                    fogMaterial.SetVector("_PlanetCenter", planet.transform.position);
                    fogMaterial.SetFloat("_PlanetRadius", radius);
                    fogMaterial.SetFloat("_AtmosphereHeight", radius * 0.55f);
                }

                fogMaterial.SetFloat("_MaxDistance", 600f);
            },
        });
    }

    public void Begin()
    {
        if (phase == Phase.Measuring)
        {
            return;
        }

        previousTargetFrameRate = Application.targetFrameRate;
        QualitySettings.vSyncCount = 0;
        // 关键：解除锁帧才能测出真实成本。
        // 注意 targetFrameRate = -1 在鸿蒙上等于"平台默认"，实测被锁到 30 帧（33.3ms），
        // 所以这里用一个足够高的显式值当"不限帧"。
        Application.targetFrameRate = 240;

        featureIndex = 0;
        levelIndex = 0;
        windowTimer = 0f;
        baselineCaptured = false;
        BaselineMs = 0f;
        UncappedMs = 0f;
        VerifiedMs = 0f;
        AtPanelCap = false;
        PresentStepMs = 16.67f;
        windowFrames.Clear();
        windowMedians.Clear();
        amplifyLevel = 0;
        SetAmplifyLevel(0);
        foreach (var f in features)
        {
            f.chosenLevel = 0;
            f.apply?.Invoke(0);
        }

        // 分两段跑，各自放在"代价最小"的位置：
        //   ① 起飞段（不采样）→ 负载放大 + 逐项成本测量（这一段最重，会烤热设备）
        //   ② 正式演出刚开始 → 真实基线（未放大）+ 复核（各 1 秒，期间暂停跑分采样）
        // 之前把整段校准都塞进正式演出，设备被放大负载烤热之后帧率从 63 掉到 46 FPS，
        // 结果把档位从"极致"误判成"高"。
        steadyStarted = false;
        phase = Phase.Amplifying;
        ProgressText = "画质校准：探测设备余量…";
    }

    public void Tick(float dt)
    {
        if (phase == Phase.Idle || phase == Phase.Done)
        {
            return;
        }

        // 等待正式演出开始：这一段什么都不测（也就不用采样）
        if (phase == Phase.AwaitingSteady)
        {
            return;
        }

        // 优先采 GPU 时间戳（不受 present 量化影响），平台不支持时回退帧时间
        GpuTimer.Capture();
        windowFrames.Add(GpuTimer.SampleMs(dt * 1000f));
        windowTimer += dt;
        // 真实基线用长窗口（跨幕取平均），逐项测量用短窗口（要快）
        var need = phase == Phase.Probing ? BaselineWindowSeconds : WindowSeconds;
        if (windowTimer < need)
        {
            return;
        }

        var windowMedian = Median(windowFrames);
        var windowMean = Mean(windowFrames);

        // ---- 阶段零：未放大的真实帧时间 ----
        if (phase == Phase.Probing)
        {
            // 用**均值**而不是中位数：中位数会把"一半 16.7 一半 33.3"的混合读成 16.7，
            // 而玩家体感（以及平均帧率）对应的是均值。
            UncappedMs = windowMean;
            // 台阶优先用探针注入的值（它在正式演出里长期采样，最可靠）；没有再自己估
            if (!externalStep)
            {
                PresentStepMs = Mathf.Clamp(EstimateStep(windowFrames), 4f, 42f);
            }

            ResetWindow();

            // "贴上限" = 实测已经逼近一个刷新台阶（留 20% 容差给调度抖动）
            AtPanelCap = UncappedMs <= PresentStepMs * 1.2f;
            Debug.Log($"[AutoQuality] 未放大实测 {UncappedMs:F2} ms · 面板台阶 {PresentStepMs:F2} ms · 贴上限={AtPanelCap}");

            // ⚠️ 这里**不能**回到 Amplifying：逐项测量在起飞段已经做完了，
            // 再回去会把 featureIndex 顶到越界（真机上就抛了 ArgumentOutOfRangeException）。
            // 贴上限的设备照样有逐项成本数据，只是 Solve 里不做降级。
            windowMedians.Clear();
            Solve();
            return;
        }

        // ---- 阶段四：复核（撤掉放大负载 + 选中档位，实测一遍）----
        if (phase == Phase.Verifying)
        {
            VerifiedMs = windowMean;
            ResetWindow();
            PredictedMs = VerifiedMs;
            Debug.Log($"[AutoQuality] 复核实测 {VerifiedMs:F2} ms（选中档位、已撤销放大负载）");
            FinishRun();
            return;
        }

        // ---- 阶段一：自适应负载放大 ----
        if (phase == Phase.Amplifying)
        {
            windowFrames.Clear();
            windowTimer = 0f;

            if (windowMedian < AmplifyTargetMs && amplifyLevel < MaxAmplifyLevel)
            {
                amplifyLevel++;
                SetAmplifyLevel(amplifyLevel);
                ProgressText = $"画质校准：加大测量负载 {amplifyLevel}/{MaxAmplifyLevel}…";
                return;
            }

            BaselineMs = windowMedian;
            baselineCaptured = true;
            phase = Phase.Measuring;
            ProgressText = $"画质校准 1/{features.Count}：{features[0].label}";
            features[0].apply?.Invoke(0);
            Debug.Log($"[AutoQuality] 放大后基线 {BaselineMs:F2} ms（负载放大 {amplifyLevel}/{MaxAmplifyLevel}）"
                      + $" · 未放大实测 {UncappedMs:F2} ms");
            Debug.Log($"[AutoQuality] 计时来源：{(GpuTimer.Available ? "GPU 时间戳（FrameTimingManager）" : "帧时间（平台未提供 GPU 计时，受 present 量化限制）")}");
            return;
        }

        // 兜底：索引越界时不要让异常每帧刷屏（真机上出现过，整个演出都卡在校准阶段）
        if (featureIndex >= features.Count)
        {
            Debug.LogWarning($"[AutoQuality] 测量索引越界（{featureIndex}/{features.Count}），直接收尾");
            Solve();
            return;
        }

        var feature = features[featureIndex];
        windowMedians.Add(windowMedian);
        windowFrames.Clear();
        windowTimer = 0f;

        if (!baselineCaptured)
        {
            BaselineMs = windowMedians[0];
            baselineCaptured = true;
        }

        levelIndex++;
        if (levelIndex < feature.levelNames.Length)
        {
            feature.apply?.Invoke(levelIndex);
            ProgressText = $"画质校准 {featureIndex + 1}/{features.Count}：{feature.label} · {feature.levelNames[levelIndex]}";
            return;
        }

        // 该特性测完 → 每档相对最高档省下的毫秒
        var top = windowMedians[0];
        for (var i = 0; i < feature.levelCostMs.Length; i++)
        {
            feature.levelCostMs[i] = Mathf.Max(0f, top - windowMedians[Mathf.Min(i, windowMedians.Count - 1)]);
        }

        windowMedians.Clear();
        featureIndex++;
        levelIndex = 0;

        if (featureIndex >= features.Count)
        {
            // 逐项测完 → 等正式演出开始再做真实基线；已经开始了就直接做
            if (steadyStarted)
            {
                BeginProbing();
            }
            else
            {
                phase = Phase.AwaitingSteady;
                steadyWaitTimer = 0f;
                ProgressText = "画质校准：等待正式演出…";
            }

            return;
        }

        features[featureIndex].apply?.Invoke(0);
        ProgressText = $"画质校准 {featureIndex + 1}/{features.Count}：{features[featureIndex].label}";
    }

    private static float Median(List<float> values)
    {
        if (values.Count == 0)
        {
            return 0f;
        }

        var copy = new List<float>(values);
        copy.Sort();
        return copy[copy.Count / 2];
    }

    private static float Mean(List<float> values)
    {
        if (values.Count == 0)
        {
            return 0f;
        }

        var sum = 0f;
        foreach (var v in values)
        {
            sum += v;
        }

        return sum / values.Count;
    }

    private void ResetWindow()
    {
        windowFrames.Clear();
        windowTimer = 0f;
    }

    /// <summary>
    /// 从采样窗口里估"面板台阶"（present 量化步长）：取最快 12% 帧的中位数。
    /// 60Hz→16.7ms、90Hz→11.1ms、120Hz→8.3ms。触摸升频会让它变小。
    /// </summary>
    private static float EstimateStep(List<float> values)
    {
        if (values.Count < 8)
        {
            return 16.67f;
        }

        // 用**直方图众数**而不是"最快的一批帧"：
        // 帧时间被 present 量化后会在台阶上堆成一堆，取出现次数最多的桶就是台阶本身；
        // 而"最快的一批帧"会被加载期的偶发快帧带偏（真机上估成 9.26ms，实际是 16.6ms）。
        const float bucket = 0.25f;
        var counts = new Dictionary<int, int>();
        foreach (var v in values)
        {
            if (v < 1f || v > 60f)
            {
                continue;
            }

            var key = Mathf.RoundToInt(v / bucket);
            counts.TryGetValue(key, out var c);
            counts[key] = c + 1;
        }

        var bestKey = -1;
        var bestCount = 0;
        foreach (var pair in counts)
        {
            var ms = pair.Key * bucket;
            if (ms > 25f)
            {
                continue;   // 只认"一帧"级别的台阶，两帧以上的是卡顿不是台阶
            }

            if (pair.Value > bestCount)
            {
                bestCount = pair.Value;
                bestKey = pair.Key;
            }
        }

        return bestKey > 0 ? bestKey * bucket : 16.67f;
    }

    private void ApplyChosen()
    {
        foreach (var f in features)
        {
            f.apply?.Invoke(f.chosenLevel);
        }
    }

    /// <summary>收尾：撤掉放大负载、恢复帧率上限、写报告与日志。</summary>
    private void FinishRun()
    {
        amplifyLevel = 0;
        SetAmplifyLevel(0);
        Application.targetFrameRate = previousTargetFrameRate;
        phase = Phase.Done;
        ProgressText = "画质校准完成";

        Debug.Log($"[AutoQuality] 结论：{(AtPanelCap ? "贴面板上限" : "需要取舍")} · 未放大实测 {UncappedMs:F2} ms"
                  + $" · 复核实测 {VerifiedMs:F2} ms / 预算 {FrameBudgetMs * HeadroomRatio:F2} ms\n"
                  + $"选中档位：{Report}\n各项成本：\n{CostReport}");
    }

    private void BuildReport(string note)
    {
        var sb = new StringBuilder();
        var cost = new StringBuilder();
        foreach (var f in features)
        {
            var level = Mathf.Clamp(f.chosenLevel, 0, f.levelNames.Length - 1);
            sb.Append($"{f.label} {f.levelNames[level]}");
            if (level > 0)
            {
                sb.Append($"（省 {f.levelCostMs[level]:F1}ms）");
            }

            sb.Append("   ");

            cost.Append($"{f.label}：");
            for (var i = 0; i < f.levelNames.Length; i++)
            {
                cost.Append($"{f.levelNames[i]} {f.levelCostMs[i]:F1}ms  ");
            }

            cost.Append('\n');
        }

        Report = note + "   " + sb;
        CostReport = cost.ToString();
    }

    private void Solve()
    {
        // 预算 = 当前面板台阶 × 余量系数（台阶由 Probing 阶段实测得到）
        var budget = Mathf.Max(4f, PresentStepMs) * HeadroomRatio;
        // ⚠️ 预算基线必须用**撤掉放大负载**的实测值（UncappedMs）。
        // 用放大后的 BaselineMs 会让"本来贴上限的设备"被判成严重超预算，从而被无谓降档。
        PredictedMs = UncappedMs;

        if (AtPanelCap)
        {
            // 设备贴着面板上限跑：不降任何档，逐项成本照样留在报告里（用于分析敏感度）
            foreach (var f in features)
            {
                f.chosenLevel = 0;
            }

            ApplyChosen();
            BuildReport($"贴面板上限（{PresentStepMs:F1} ms），全部保持最高档，无需降级");
            amplifyLevel = 0;
            SetAmplifyLevel(0);
            phase = Phase.Verifying;
            ProgressText = "画质校准：复核实测…";
            ResetWindow();
            return;
        }

        // 贪心背包：每次降级「每省 1ms 损失观感最少」的项，直到进预算
        while (PredictedMs > budget)
        {
            Feature best = null;
            var bestRatio = float.MaxValue;
            var bestLevel = 0;

            foreach (var f in features)
            {
                if (f.chosenLevel >= f.levelNames.Length - 1)
                {
                    continue;
                }

                var next = f.chosenLevel + 1;
                var saved = f.levelCostMs[next] - f.levelCostMs[f.chosenLevel];
                if (saved <= 0.05f)
                {
                    continue;
                }

                var lost = f.levelValues[f.chosenLevel] - f.levelValues[next];
                var ratio = lost / saved;
                if (ratio < bestRatio)
                {
                    bestRatio = ratio;
                    best = f;
                    bestLevel = next;
                }
            }

            if (best == null)
            {
                break;
            }

            PredictedMs -= best.levelCostMs[bestLevel] - best.levelCostMs[bestLevel - 1];
            best.chosenLevel = bestLevel;
        }

        ApplyChosen();
        BuildReport($"按预算 {budget:F1} ms 取舍");

        // 复核：撤掉放大负载，用选中的档位实测一遍 —— 报告里给的是**实测值**而不是推演值
        amplifyLevel = 0;
        SetAmplifyLevel(0);
        phase = Phase.Verifying;
        ProgressText = "画质校准：复核实测…";
        ResetWindow();
    }

    // ------------------------------------------------------------------ 负载放大器

    /// <summary>
    /// 测量期负载放大器：几层几乎全透明的大面片，只增加填充率消耗、几乎不影响观感。
    /// 目的：把帧时间顶到刷新间隔之上，让每项特性的成本能被"分辨"出来
    /// （很多平台会把帧时间量化到 11.1/16.7/33.3ms，不放大时小于一个间隔的成本全被吞掉）。
    /// </summary>
    private void SetAmplifyLevel(int level)
    {
        if (mainCamera == null)
        {
            return;
        }

        EnsureStressObject();
        var needed = level * 3;
        while (stressLayers.Count < needed)
        {
            var slab = GameObject.CreatePrimitive(PrimitiveType.Cube);
            slab.name = "StressLayer_" + stressLayers.Count;
            Destroy(slab.GetComponent<Collider>());
            slab.transform.SetParent(mainCamera.transform, false);
            slab.transform.localPosition = new Vector3(0f, 0f, 1.2f + stressLayers.Count * 0.25f);
            slab.transform.localRotation = Quaternion.identity;
            slab.transform.localScale = new Vector3(300f, 300f, 0.01f);
            var renderer = slab.GetComponent<MeshRenderer>();
            renderer.sharedMaterial = stressMaterial;
            renderer.shadowCastingMode = ShadowCastingMode.Off;
            renderer.receiveShadows = false;
            stressLayers.Add(slab);
        }

        for (var i = 0; i < stressLayers.Count; i++)
        {
            stressLayers[i].SetActive(i < needed);
        }

        if (stressRoot != null)
        {
            stressRoot.SetActive(needed > 0);
        }
    }

    private void EnsureStressObject()
    {
        if (stressRoot != null)
        {
            return;
        }

        stressRoot = new GameObject("CalibrationStress");
        var shader = Shader.Find("Universal Render Pipeline/Unlit");
        stressMaterial = new Material(shader) { name = "CalibrationStress_mat" };
        // 近乎不可见（alpha 0.01），但照样要走一遍光栅化 + 混合 → 纯粹的填充率负载
        stressMaterial.SetColor("_BaseColor", new Color(0f, 0f, 0f, 0.01f));
        stressMaterial.SetFloat("_Surface", 1f);
        stressMaterial.SetFloat("_Blend", 0f);
        stressMaterial.SetFloat("_AlphaClip", 0f);
        stressMaterial.SetFloat("_SrcBlend", (float)BlendMode.SrcAlpha);
        stressMaterial.SetFloat("_DstBlend", (float)BlendMode.OneMinusSrcAlpha);
        stressMaterial.SetFloat("_ZWrite", 0f);
        stressMaterial.EnableKeyword("_SURFACE_TYPE_TRANSPARENT");
        stressMaterial.renderQueue = (int)RenderQueue.Transparent;
    }

    private void SetAsteroidRatio(float ratio)
    {
        if (asteroidBelt == null)
        {
            return;
        }

        var children = asteroidBelt.transform.childCount;
        var count = Mathf.RoundToInt(children * ratio);
        for (var i = 0; i < children; i++)
        {
            asteroidBelt.transform.GetChild(i).gameObject.SetActive(i < count);
        }
    }
}
