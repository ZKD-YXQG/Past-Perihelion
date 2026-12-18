using System.Collections.Generic;
using UnityEngine;

/// <summary>画质档位（与 Cocos 版 PerformanceProbe.ts 一致）。</summary>
public enum QualityTier
{
    Ultra = 0,
    High = 1,
    Medium = 2,
    Low = 3,
}

public struct ProbeResult
{
    public int avgFps;
    public int minFps;
    public int stability;      // FPS>=30 的采样占比（%）
    public int low1Fps;
    public int low01Fps;
    public float avgFrameMs;
    public int frameCount;
    public QualityTier tier;
    public string tierName;
    public bool complete;
}

/// <summary>
/// 通用性能跑分器（C# 版，逻辑与 `PerformanceProbe.ts` 对齐）：
/// 每帧采样帧时间，每秒采样 FPS，统计平均/最低/1% Low/0.1% Low/稳定性，输出推荐画质档位。
/// </summary>
public class PerformanceProbe
{
    private const int MaxFrames = 20000;

    private readonly Queue<float> frameMs = new Queue<float>(MaxFrames);
    private double frameMsTotal;
    private float lastFrameMs;

    private void RecordFrame(float ms)
    {
        if (frameMs.Count == MaxFrames) frameMsTotal -= frameMs.Dequeue();
        frameMs.Enqueue(ms);
        frameMsTotal += ms;
        lastFrameMs = ms;
    }
    private readonly List<float> fpsSamples = new List<float>();
    private readonly float completeDuration;

    private int framesSinceSample;
    private float sinceSample;
    private float duration;
    private float emaFrameMs = -1f;

    // ---- 面板刷新台阶（present 量化）----
    // 帧时间会被"合成器什么时候把这一帧送出去"钉在固定台阶上：60Hz→16.7ms、90Hz→11.1ms、
    // 120Hz→8.3ms、144Hz→6.9ms。华为平板平时压到 60Hz，**手指一碰就升频到 90/120Hz**
    // （系统触摸升频策略），于是"帧数会跳"。
    // 台阶一变，跑分基线就跟着手指走 —— 所以必须把它测出来：报告里显示面板刷新率，
    // 真实渲染成本用"平均帧时间 - 台阶"来估，而不是直接用被量化过的帧时间。
    private const int StepWindow = 150;
    private readonly List<float> stepWindow = new List<float>();
    private int sinceStepEval;

    public float PresentStepMs { get; private set; } = 1000f / 60f;

    public int PanelHz => Mathf.RoundToInt(1000f / Mathf.Max(0.5f, PresentStepMs));

    /// <summary>扣掉量化台阶之后的"真实渲染/逻辑成本"（ms）。</summary>
    public float NetFrameMs => Mathf.Max(0f, AvgFrameMs - PresentStepMs);

    public PerformanceProbe(float completeDuration = 8f)
    {
        this.completeDuration = completeDuration;
    }

    /// <summary>每帧调用（dt = 未缩放帧时间，秒）。</summary>
    public void Update(float dt)
    {
        var ms = dt * 1000f;
        if (ms <= 0f || float.IsNaN(ms) || float.IsInfinity(ms)) return;
        RecordFrame(ms);

        emaFrameMs = emaFrameMs <= 0f ? ms : emaFrameMs * 0.9f + ms * 0.1f;

        duration += dt;
        sinceSample += dt;
        framesSinceSample++;

        // 统计台阶：取窗口内最快的那批帧（分位 12%）作为"一帧被送出去的最小间隔"
        stepWindow.Add(ms);
        if (stepWindow.Count > StepWindow)
        {
            stepWindow.RemoveAt(0);
        }

        sinceStepEval++;
        if (sinceStepEval >= 30 && stepWindow.Count >= 45)
        {
            sinceStepEval = 0;
            PresentStepMs = EstimateStep();
        }

        if (sinceSample >= 1f)
        {
            fpsSamples.Add(framesSinceSample / sinceSample);
            framesSinceSample = 0;
            sinceSample = 0f;
        }
    }

    /// <summary>
    /// 台阶估计：窗口内最快的 12% 帧的中位数。
    /// 取"最快的一批"而不是最小值，是为了避开偶发的瞬时快帧（那种帧不代表面板节奏）。
    /// </summary>
    private float EstimateStep()
    {
        var sorted = new List<float>(stepWindow);
        sorted.Sort();
        var count = Mathf.Max(3, Mathf.FloorToInt(sorted.Count * 0.12f));
        var sum = 0f;
        var n = 0;
        for (var i = 0; i < count; i++)
        {
            sum += sorted[i];
            n++;
        }

        var step = n > 0 ? sum / n : PresentStepMs;
        // 只接受"像刷新率"的区间（240Hz~24Hz），超出就保持上一次的值
        return step >= 4f && step <= 42f ? step : PresentStepMs;
    }

    public int InstantFps => emaFrameMs > 0f ? Mathf.RoundToInt(1000f / emaFrameMs) : 0;

    public float CurrentFrameMs => lastFrameMs;

    public float AvgFrameMs => frameMs.Count == 0 ? 0f : (float)(frameMsTotal / frameMs.Count);

    public int FrameCount => frameMs.Count;

    /// <summary>每秒一个 FPS 采样（结果面板的帧率曲线用它画）。</summary>
    public List<float> FpsSamples => fpsSamples;

    /// <summary>
    /// 把每秒 FPS 采样降采样成 <paramref name="buckets"/> 个点（每桶取均值）。
    /// 目的：不管演出多长，面板上的曲线永远是固定点数，画起来便宜、也不会因为采样太密糊成一片。
    /// </summary>
    public float[] FpsCurve(int buckets)
    {
        var n = Mathf.Max(1, buckets);
        var result = new float[n];
        if (fpsSamples.Count == 0)
        {
            return result;
        }

        for (var i = 0; i < n; i++)
        {
            var a = Mathf.FloorToInt(i * fpsSamples.Count / (float)n);
            var b = Mathf.Max(a + 1, Mathf.FloorToInt((i + 1) * fpsSamples.Count / (float)n));
            var sum = 0f;
            var count = 0;
            for (var j = a; j < b && j < fpsSamples.Count; j++)
            {
                sum += fpsSamples[j];
                count++;
            }

            result[i] = count > 0 ? sum / count : 0f;
        }

        return result;
    }

    public int Low1Fps => LowFps(0.01f);

    public int Low01Fps => LowFps(0.001f);

    /// <summary>
    /// 调试用：灌一段合成数据（不跑整场演出就能检查结果面板的排版与曲线）。
    /// 由 CinematicDemo 的 SOLAR_SKIPTO=result 快速通道调用；正常游玩永远不会走到这里。
    /// </summary>
    public void SeedDebugData(int seconds = 90)
    {
        frameMs.Clear();
        frameMsTotal = 0d;
        lastFrameMs = 0f;
        stepWindow.Clear();
        sinceStepEval = 0;
        framesSinceSample = 0;
        sinceSample = duration = 0f;
        emaFrameMs = -1f;
        PresentStepMs = 1000f / 60f;
        fpsSamples.Clear();

        var rnd = new System.Random(20260914);
        for (var s = 0; s < seconds; s++)
        {
            // 起伏 + 周期性掉帧：曲线要有"坑"才看得出面板会不会正确标注最低帧
            var fps = 58f + Mathf.Sin(s * 0.21f) * 7f;
            if (s % 17 == 0)
            {
                fps -= 26f;      // 演出里的幕切换卡顿
            }

            if (s > 34 && s < 52)
            {
                fps -= 9f;       // 模拟"穿云段更重"
            }

            fps = Mathf.Max(12f, fps + (float)(rnd.NextDouble() * 3.0 - 1.5));
            fpsSamples.Add(fps);

            // 每一秒补 60 个帧样本，让平均/1% Low/0.1% Low 都有数据
            var ms = 1000f / fps;
            for (var f = 0; f < 60; f++)
            {
                var jitter = 1f + (float)(rnd.NextDouble() * 0.06 - 0.03);
                RecordFrame(ms * jitter);
            }
        }
    }

    private int LowFps(float fraction)
    {
        var n = frameMs.Count;
        if (n < 10)
        {
            return 0;
        }

        var sorted = new List<float>(frameMs);
        sorted.Sort((a, b) => b.CompareTo(a));

        var k = Mathf.Max(1, Mathf.FloorToInt(n * fraction));
        var sum = 0f;
        for (var i = 0; i < k; i++)
        {
            sum += sorted[i];
        }

        return Mathf.RoundToInt(1000f / (sum / k));
    }

    public bool IsComplete => duration >= completeDuration;

    public float Duration => duration;

    public float AvgFps
    {
        get
        {
            if (fpsSamples.Count == 0)
            {
                return 0f;
            }

            var sum = 0f;
            foreach (var f in fpsSamples)
            {
                sum += f;
            }

            return sum / fpsSamples.Count;
        }
    }

    public float MinFps
    {
        get
        {
            if (fpsSamples.Count == 0)
            {
                return 0f;
            }

            var min = float.MaxValue;
            foreach (var f in fpsSamples)
            {
                min = Mathf.Min(min, f);
            }

            return min;
        }
    }

    public ProbeResult Evaluate()
    {
        var avg = AvgFps;
        var stable = 0;
        foreach (var f in fpsSamples)
        {
            if (f >= 30f)
            {
                stable++;
            }
        }

        QualityTier tier;
        if (avg >= 55f)
        {
            tier = QualityTier.Ultra;
        }
        else if (avg >= 40f)
        {
            tier = QualityTier.High;
        }
        else if (avg >= 25f)
        {
            tier = QualityTier.Medium;
        }
        else
        {
            tier = QualityTier.Low;
        }

        return new ProbeResult
        {
            avgFps = Mathf.RoundToInt(avg),
            minFps = Mathf.RoundToInt(MinFps),
            stability = Mathf.RoundToInt(stable / Mathf.Max(1f, fpsSamples.Count) * 100f),
            low1Fps = Low1Fps,
            low01Fps = Low01Fps,
            avgFrameMs = AvgFrameMs,
            frameCount = FrameCount,
            tier = tier,
            tierName = TierName(tier),
            complete = IsComplete,
        };
    }

    public static string TierName(QualityTier tier)
    {
        switch (tier)
        {
            case QualityTier.Ultra: return "极致";
            case QualityTier.High: return "高";
            case QualityTier.Medium: return "中";
            default: return "低";
        }
    }

    public static string TierAdvice(QualityTier tier)
    {
        switch (tier)
        {
            case QualityTier.Ultra:
                return "设备性能强劲，可开启全部特效与高分辨率。";
            case QualityTier.High:
                return "推荐高画质：阴影/粒子保持开启，分辨率 100%。";
            case QualityTier.Medium:
                return "推荐中画质：关闭部分粒子与阴影以稳定帧率。";
            default:
                return "推荐低画质：关闭特效、降低分辨率以获得流畅体验。";
        }
    }
}
