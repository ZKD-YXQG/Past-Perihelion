using UnityEngine;

/// <summary>
/// GPU 时间戳采样（绕开 present/vsync 量化）。
///
/// 为什么需要它：用「帧时间」当尺子时，帧时间 = ceil(GPU时间 / 刷新间隔) × 刷新间隔，
/// 小于一个刷新间隔（比如 16.7ms）的成本会被完全吞掉 —— 在鸿蒙真机上实测确认过。
///
/// 这里走 Unity 的 FrameTimingManager：底层就是平台 GPU 时间戳查询
/// （HarmonyOS 基于 OpenHarmony 图形栈，支持 GPU 计时；不支持时 gpuFrameTime 返回 0，
///  此时自动回退到帧时间采样）。
/// </summary>
public static class GpuTimer
{
    private static readonly FrameTiming[] Timings = new FrameTiming[2];

    /// <summary>
    /// 可信下限（ms）。鸿蒙 runtime 上实测见过 `gpuFrameTime` 返回 **0.01ms** 这种明显无意义的值 ——
    /// 一旦把它当有效值，测量窗口的中位数会变成 0.01ms，报告直接废掉（真机抓到的 bug）。
    /// 一帧真实 GPU 工作不可能低于 1ms，低于它就一律判为"平台没给有效 GPU 时间"。
    /// </summary>
    private const double MinPlausibleGpuMs = 1.0;

    /// <summary>平台是否给出了有效的 GPU 时间。</summary>
    public static bool Available { get; private set; }

    /// <summary>最近一帧的 GPU 时间（ms）。不可用时为 0。</summary>
    public static double LastGpuMs { get; private set; }

    /// <summary>最近一帧的 CPU 主线程时间（ms）。</summary>
    public static double LastCpuMs { get; private set; }

    /// <summary>每帧调用一次（放在 Update 里即可）。</summary>
    public static void Capture()
    {
        FrameTimingManager.CaptureFrameTimings();
        var count = FrameTimingManager.GetLatestTimings(1, Timings);
        if (count <= 0)
        {
            return;
        }

        var timing = Timings[0];
        if (timing.gpuFrameTime >= MinPlausibleGpuMs)
        {
            Available = true;
            LastGpuMs = timing.gpuFrameTime;
            LastCpuMs = timing.cpuMainThreadFrameTime;
        }
        else
        {
            // 平台不支持 GPU 计时 → 保持 Available=false，调用方回退到帧时间
            Available = false;
            LastGpuMs = 0.0;
        }
    }

    /// <summary>当前用于测量的"成本样本"：优先 GPU 时间，否则回退帧时间（ms）。</summary>
    public static float SampleMs(float fallbackFrameMs)
    {
        return Available && LastGpuMs >= MinPlausibleGpuMs ? (float)LastGpuMs : fallbackFrameMs;
    }
}
