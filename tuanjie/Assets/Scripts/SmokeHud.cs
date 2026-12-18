using UnityEngine;

/// <summary>
/// 冒烟测试用的极简性能 HUD（IMGUI 实现，不依赖任何 UI 包，也不可能因为字体/图集问题挂掉）。
/// 故意只用 ASCII 文案，避免设备端缺中文字体的坑。
/// </summary>
public class SmokeHud : MonoBehaviour
{
    private const int SampleWindow = 240;

    private readonly float[] frameMs = new float[SampleWindow];
    private int cursor;
    private int filled;
    private GUIStyle style;
    private float sessionStart;
    private float fps;
    private float avgMs;
    private float worstMs;

    private void Start()
    {
        sessionStart = Time.realtimeSinceStartup;
        // 太空场景按横屏呈现（手机竖屏时会被转过来）
        Screen.orientation = ScreenOrientation.LandscapeLeft;
        // 统一按 60 帧目标跑，方便和 Cocos 版（模拟器 avg 53 FPS）对比
        QualitySettings.vSyncCount = 0;
        Application.targetFrameRate = 60;
    }

    private void Update()
    {
        var ms = Time.unscaledDeltaTime * 1000f;
        frameMs[cursor] = ms;
        cursor = (cursor + 1) % SampleWindow;
        if (filled < SampleWindow)
        {
            filled++;
        }

        // 用整段窗口算平均帧时间 → FPS，比瞬时 1/deltaTime 稳（瞬时值容易被启动阶段的抖动带飞）
        if (filled > 0)
        {
            var sum = 0f;
            var worst = 0f;
            for (var i = 0; i < filled; i++)
            {
                sum += frameMs[i];
                if (frameMs[i] > worst)
                {
                    worst = frameMs[i];
                }
            }

            avgMs = sum / filled;
            worstMs = worst;
            fps = avgMs > 0f ? 1000f / avgMs : 0f;
        }
    }

    private void OnGUI()
    {
        if (style == null)
        {
            style = new GUIStyle(GUI.skin.label)
            {
                fontSize = Mathf.Max(18, Screen.height / 40),
                normal = { textColor = new Color(1f, 0.86f, 0.55f) },
            };
        }

        var memMb = SystemInfo.systemMemorySize;
        var lines =
            $"FPS {fps,5:F1}   ({avgMs,5:F1} ms avg / {worstMs,5:F1} ms worst, {filled}f window)\n" +
            $"Device {SystemInfo.graphicsDeviceName}\n" +
            $"Screen {Screen.width}x{Screen.height} @ {Screen.dpi:F0}dpi\n" +
            $"SysMem {memMb} MB   GC {System.GC.GetTotalMemory(false) / 1048576f:F0} MB\n" +
            $"Up {Time.realtimeSinceStartup - sessionStart,5:F0}s   Target {Application.targetFrameRate}   vSync {QualitySettings.vSyncCount}";

        var rect = new Rect(Screen.width * 0.02f, Screen.height * 0.03f, Screen.width * 0.96f, Screen.height * 0.3f);
        GUI.Label(rect, lines, style);
    }
}
