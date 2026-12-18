using System.Collections.Generic;
using UnityEngine;
using UnityEngine.UI;

/// <summary>
/// 头盔 HUD —— **全透明面罩 + 边缘发光细框 + 带光效的投影 UI**（用户 2026-09-13 定稿）。
///
/// 设定：未来科技的军用头盔是**完全透明**的（力场 / 单晶面罩），不遮挡视野；
/// 只有一圈**贴着视野边缘的圆角发光细框**标示面罩边界，UI 直接悬浮在视野里。
///
/// 为什么改走 uGUI（而不是 IMGUI）：
///   IMGUI 在相机**之后**绘制，吃不到 URP 后处理，只能靠"多层描边"假装发光 —— 真机截图里
///   表现为描边错位、边缘泛黄绿、锯齿明显（就是"怪怪的"那个）。uGUI 走相机管线，可以输出
///   HDR 颜色（>1），直接交给全局 Volume 的 Bloom → **真光晕**，框线和文字都自带辉光。
///
/// 结构（全部程序化生成，不依赖外部美术资源）：
///   · 面罩框：贴屏幕边缘的圆角矩形细线（贴图自带外侧柔光 + 内侧微溢光）
///   · 四角定位角标 / 顶部状态条 / 底部刻度尺 / 中央准星（含慢速自转虚线环）
///   · 左右读数面板：标签暗、数值亮（分开两个 Text，数字不会跳位）
///   · 通电演出：自上而下的扫描光幕 + 各元素错峰淡入 + 轻微呼吸
/// </summary>
public class CockpitOverlay : MonoBehaviour
{
    // ---- 外部接口（由 LaunchSequence 驱动）----
    public bool Visible;
    public float Altitude;
    public float Speed;
    public float Thrust;
    public float ShieldPct = 100f;
    public float OxygenPct = 100f;
    public string StatusLine = "供氧正常";

    private const float PowerOnDuration = 1.25f;
    private const float DesignWidth = 1920f;
    private const float DesignHeight = 1080f;

    // HDR 配色：超过 1 的部分交给 Bloom 变成光晕
    private static readonly Color FrameColor = new Color(0.30f, 0.92f, 1.18f, 1f);
    private static readonly Color ValueColor = new Color(0.80f, 1.50f, 1.80f, 1f);
    private static readonly Color LabelColor = new Color(0.26f, 0.66f, 0.86f, 1f);
    private static readonly Color AccentColor = new Color(1.65f, 1.30f, 0.60f, 1f);
    private static readonly Color ReticleColor = new Color(0.55f, 1.35f, 1.65f, 1f);

    private class FadeItem
    {
        public Graphic graphic;
        public Color baseColor;
        public float from;
        public float to;
    }

    private Camera cam;
    private Canvas canvas;
    private Font font;
    private Sprite frameSprite;
    private Sprite solidSprite;
    private Sprite dotSprite;
    private Sprite bandSprite;

    private readonly List<FadeItem> fades = new List<FadeItem>();
    private Text[] leftValues, rightValues;
    private Image sweepLine, sweepBand;
    private RectTransform reticleSpin;
    private RectTransform hudRoot;
    private float lastYaw;
    private Vector2 parallax;
    private int builtWidth, builtHeight;
    private float power = -1f;
    private float spin;

    private bool Built => canvas != null;

    private void Update()
    {
        if (!Visible)
        {
            if (Built && canvas.enabled)
            {
                canvas.enabled = false;
            }

            power = -1f;
            return;
        }

        if (!Built || builtWidth != Screen.width || builtHeight != Screen.height)
        {
            Rebuild();
        }

        if (!canvas.enabled)
        {
            canvas.enabled = true;
        }

        power = power < 0f ? 0f : Mathf.Min(PowerOnDuration, power + Time.unscaledDeltaTime);

        var t = Mathf.Clamp01(power / PowerOnDuration);
        var breathe = 0.94f + Mathf.Sin(Time.unscaledTime * 1.45f) * 0.06f;

        // 亮度抖动（8~14Hz、±4%）：全息投影的"不稳定感"，混元4 建议里的低成本可信度项
        var flicker = 1f + 0.04f * Mathf.Sin(Time.unscaledTime * 37f) * Mathf.Sin(Time.unscaledTime * 11.3f);

        // 元素错峰淡入（通电演出）
        for (var i = 0; i < fades.Count; i++)
        {
            var f = fades[i];
            var k = Mathf.InverseLerp(f.from, f.to, t);
            var a = Mathf.SmoothStep(0f, 1f, k) * breathe * flicker;
            f.graphic.color = new Color(f.baseColor.r, f.baseColor.g, f.baseColor.b, f.baseColor.a * a);
        }

        // 伪视差：整体按相机角速度反向偏移（最多 8px、lag ~0.1s）。
        // "投影跟不上头"是让 HUD 看起来属于空间而不是贴在屏幕上的最大功臣。
        if (cam != null && hudRoot != null)
        {
            var yaw = cam.transform.eulerAngles.y;
            var rate = Mathf.DeltaAngle(lastYaw, yaw) / Mathf.Max(0.0001f, Time.unscaledDeltaTime);
            lastYaw = yaw;
            var want = new Vector2(Mathf.Clamp(-rate * 0.5f, -8f, 8f), 0f);
            parallax = Vector2.Lerp(parallax, want, 1f - Mathf.Exp(-10f * Time.unscaledDeltaTime));
            hudRoot.anchoredPosition = parallax;
        }

        // 通电扫描：一道亮线自上而下扫过，扫完消失
        var sweepY = Mathf.Lerp(1.02f, -0.02f, Mathf.Clamp01(t / 0.92f));
        SetRect(sweepLine, sweepY - 0.0016f, sweepY + 0.0016f);
        SetRect(sweepBand, sweepY - 0.075f, sweepY);

        // 准星虚线环慢速自转
        spin += Time.unscaledDeltaTime * 6.5f;
        if (reticleSpin != null)
        {
            reticleSpin.localRotation = Quaternion.Euler(0f, 0f, spin);
        }

        UpdateReadouts();
    }

    private void SetRect(Image image, float yMin, float yMax)
    {
        if (image == null)
        {
            return;
        }

        var rt = image.rectTransform;
        rt.anchorMin = new Vector2(0.03f, yMin);
        rt.anchorMax = new Vector2(0.97f, yMax);
        rt.offsetMin = Vector2.zero;
        rt.offsetMax = Vector2.zero;
    }

    private void UpdateReadouts()
    {
        if (leftValues == null)
        {
            return;
        }

        // 高度可能在几十到上百公里之间：过 1000m 自动换成 km，否则数字太长读不出来
        leftValues[0].text = Altitude >= 1000f
            ? (Altitude / 1000f).ToString("F1") + " km"
            : Altitude.ToString("N0") + " m";
        leftValues[1].text = Speed.ToString("N0") + " m/s";
        leftValues[2].text = (Thrust * 100f).ToString("N0") + " %";
        rightValues[0].text = ShieldPct.ToString("N0") + " %";
        rightValues[1].text = OxygenPct.ToString("N0") + " %";
        rightValues[2].text = string.IsNullOrEmpty(StatusLine) ? "状态 · —" : "状态 · " + StatusLine;
    }

    // ---------------------------------------------------------------- 构建

    private void Rebuild()
    {
        if (canvas != null)
        {
            Destroy(canvas.gameObject);
            canvas = null;
        }

        fades.Clear();
        cam = Camera.main;
        font = Resources.Load<Font>("Fonts/simhei");
        if (font == null)
        {
            font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
        }

        var aspect = (float)Screen.width / Mathf.Max(1, Screen.height);
        frameSprite = BuildFrameSprite(aspect);
        solidSprite = BuildSolidSprite();
        dotSprite = BuildDotSprite();
        bandSprite = BuildBandSprite();

        var root = new GameObject("HelmetHud", typeof(RectTransform), typeof(Canvas), typeof(CanvasScaler));
        canvas = root.GetComponent<Canvas>();
        canvas.renderMode = cam != null ? RenderMode.ScreenSpaceCamera : RenderMode.ScreenSpaceOverlay;
        if (cam != null)
        {
            // 画在相机前 0.35m：永远合成在场景之前，且吃得到 Bloom
            canvas.worldCamera = cam;
            canvas.planeDistance = 0.35f;
        }

        canvas.sortingOrder = 120;
        var scaler = root.GetComponent<CanvasScaler>();
        scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
        scaler.referenceResolution = new Vector2(DesignWidth, DesignHeight);
        scaler.screenMatchMode = CanvasScaler.ScreenMatchMode.MatchWidthOrHeight;
        scaler.matchWidthOrHeight = 0.5f;

        var rtRoot = (RectTransform)root.transform;

        // 所有 HUD 元素挂在同一个容器下：整体做"伪视差"偏移时只要动这一个节点
        hudRoot = NewRect("HudRoot", rtRoot, new Vector2(0.5f, 0.5f), new Vector2(100f, 100f));
        StretchFull(hudRoot);

        BuildFrame(hudRoot);
        BuildCorners(hudRoot);
        BuildHeader(hudRoot);
        BuildPanels(hudRoot);
        BuildBottomScale(hudRoot);
        BuildReticle(hudRoot);
        BuildSweep(hudRoot);

        builtWidth = Screen.width;
        builtHeight = Screen.height;
        power = 0f;
    }

    /// <summary>面罩边界：贴屏幕边缘的圆角矩形细线（真正的光晕交给 Bloom）。</summary>
    private void BuildFrame(RectTransform parent)
    {
        var frame = NewImage("VisorFrame", parent, frameSprite, FrameColor);
        StretchFull((RectTransform)frame.transform);
        AddFade(frame, 0f, 0.55f);
    }

    private void BuildCorners(RectTransform parent)
    {
        // 四角定位角标：两段细线拼成 L
        const float inset = 58f;
        const float len = 104f;
        const float thick = 4.5f;

        for (var corner = 0; corner < 4; corner++)
        {
            var right = corner % 2 == 1;
            var top = corner < 2;
            var anchor = new Vector2(right ? 1f : 0f, top ? 1f : 0f);
            var pos = new Vector2(right ? -inset : inset, top ? -inset : inset);

            var h = NewImage($"CornerH{corner}", parent, solidSprite, FrameColor);
            Place((RectTransform)h.transform, anchor, pos, new Vector2(len, thick));
            AddFade(h, 0.2f, 0.7f);

            var v = NewImage($"CornerV{corner}", parent, solidSprite, FrameColor);
            Place((RectTransform)v.transform, anchor, pos, new Vector2(thick, len * 0.62f));
            AddFade(v, 0.2f, 0.7f);
        }
    }

    private void BuildHeader(RectTransform parent)
    {
        var title = NewText("Title", parent, font, 26, TextAnchor.MiddleCenter, AccentColor, "面罩密封 · HUD 在线");
        var trt = (RectTransform)title.transform;
        trt.anchorMin = trt.anchorMax = new Vector2(0.5f, 1f);
        trt.pivot = new Vector2(0.5f, 1f);
        trt.anchoredPosition = new Vector2(0f, -34f);
        trt.sizeDelta = new Vector2(560f, 40f);
        AddFade(title, 0.3f, 0.8f);

        // 标题下方的分隔线：必须落在文字**下方**（之前和文字同一行，看着像删掉一半的删除线）
        var line = NewImage("HeaderLine", parent, solidSprite, FrameColor);
        var lrt = (RectTransform)line.transform;
        lrt.anchorMin = lrt.anchorMax = new Vector2(0.5f, 1f);
        lrt.pivot = new Vector2(0.5f, 1f);
        lrt.anchoredPosition = new Vector2(0f, -86f);
        lrt.sizeDelta = new Vector2(360f, 1.6f);
        AddFade(line, 0.35f, 0.85f);

        for (var i = 0; i < 3; i++)
        {
            var tick = NewImage($"HeaderTick{i}", parent, solidSprite, FrameColor);
            var krt = (RectTransform)tick.transform;
            krt.anchorMin = krt.anchorMax = new Vector2(0.5f, 1f);
            krt.pivot = new Vector2(0.5f, 1f);
            krt.anchoredPosition = new Vector2((i - 1) * 400f, -90f);
            krt.sizeDelta = new Vector2(16f, 5f);
            AddFade(tick, 0.4f, 0.9f);
        }
    }

    private void BuildPanels(RectTransform parent)
    {
        leftValues = new Text[3];
        rightValues = new Text[3];

        var leftNames = new[] { "高度", "速度", "推力" };
        var rightNames = new[] { "护盾", "氧压", "状态" };
        const float rowGap = 46f;
        const float baseY = 236f;
        const float panelX = 96f;
        const float valueWidth = 240f;
        const float labelWidth = 110f;

        for (var i = 0; i < 3; i++)
        {
            var y = baseY + (2 - i) * rowGap;
            var isStatus = i == 2;          // 状态行是长文本，单独给一整条宽栏
            var leftWidth = valueWidth;                  // 左侧第三行是"推力"，保持窄列
            var rightWidth = isStatus ? 560f : valueWidth;   // 右侧第三行是"状态 · 反重力环 满功率"，要宽栏

            var ll = NewText($"LL{i}", parent, font, 27, TextAnchor.MiddleLeft, LabelColor, leftNames[i]);
            Place((RectTransform)ll.transform, new Vector2(0f, 0f), new Vector2(panelX, y), new Vector2(labelWidth, 40f));
            AddFade(ll, 0.45f, 0.95f);

            leftValues[i] = NewText($"LV{i}", parent, font, 29, TextAnchor.MiddleRight, ValueColor, "—");
            Place((RectTransform)leftValues[i].transform, new Vector2(0f, 0f),
                new Vector2(panelX + labelWidth + leftWidth, y), new Vector2(leftWidth, 40f));
            AddFade(leftValues[i], 0.45f, 0.95f);

            // 右侧面板做成左侧的镜像：数值最靠外（右对齐），标签在数值左边，竖线在标签左边
            if (!isStatus)
            {
                var rl = NewText($"RL{i}", parent, font, 27, TextAnchor.MiddleRight, LabelColor, rightNames[i]);
                Place((RectTransform)rl.transform, new Vector2(1f, 0f),
                    new Vector2(-(panelX + valueWidth + 26f), y), new Vector2(labelWidth, 40f));
                AddFade(rl, 0.45f, 0.95f);
            }

            rightValues[i] = NewText($"RV{i}", parent, font, 29, TextAnchor.MiddleRight, ValueColor, "—");
            Place((RectTransform)rightValues[i].transform, new Vector2(1f, 0f),
                new Vector2(-panelX, y), new Vector2(rightWidth, 40f));
            AddFade(rightValues[i], 0.45f, 0.95f);
        }

        // 面板竖线（贴在数值外侧，读作"面板边界"）
        var leftBar = NewImage("LeftBar", parent, solidSprite, FrameColor);
        Place((RectTransform)leftBar.transform, new Vector2(0f, 0f),
            new Vector2(panelX + labelWidth + valueWidth + 14f, baseY + rowGap), new Vector2(2f, rowGap * 3.2f));
        AddFade(leftBar, 0.5f, 1f);

        var rightBar = NewImage("RightBar", parent, solidSprite, FrameColor);
        Place((RectTransform)rightBar.transform, new Vector2(1f, 0f),
            new Vector2(-(panelX + labelWidth + valueWidth + 14f), baseY + rowGap), new Vector2(2f, rowGap * 3.2f));
        AddFade(rightBar, 0.5f, 1f);
    }

    private void BuildBottomScale(RectTransform parent)
    {
        const int count = 25;
        const float span = 620f;
        for (var i = 0; i < count; i++)
        {
            var major = i % 4 == 0;
            var tick = NewImage($"STick{i}", parent, solidSprite, FrameColor);
            var x = Mathf.Lerp(-span * 0.5f, span * 0.5f, i / (float)(count - 1));
            Place((RectTransform)tick.transform, new Vector2(0.5f, 0f), new Vector2(x, major ? 150f : 142f),
                new Vector2(major ? 3f : 2f, major ? 22f : 11f));
            AddFade(tick, 0.4f + i * 0.012f, 0.9f + i * 0.012f);
        }

        var rail = NewImage("ScaleRail", parent, solidSprite, FrameColor);
        Place((RectTransform)rail.transform, new Vector2(0.5f, 0f), new Vector2(0f, 132f), new Vector2(span + 40f, 1.5f));
        AddFade(rail, 0.35f, 0.85f);
    }

    private void BuildReticle(RectTransform parent)
    {
        var holder = NewRect("Reticle", parent, new Vector2(0.5f, 0.52f), new Vector2(320f, 320f));

        var spinHolder = NewRect("ReticleSpin", holder, new Vector2(0.5f, 0.5f), new Vector2(320f, 320f));
        reticleSpin = spinHolder;

        const int dashes = 18;
        for (var i = 0; i < dashes; i++)
        {
            var a = i / (float)dashes * 360f;
            var rad = a * Mathf.Deg2Rad;
            const float r = 96f;
            var dash = NewImage($"RDash{i}", spinHolder, solidSprite, ReticleColor);
            var drt = (RectTransform)dash.transform;
            drt.anchorMin = drt.anchorMax = new Vector2(0.5f, 0.5f);
            drt.pivot = new Vector2(0.5f, 0.5f);
            drt.anchoredPosition = new Vector2(Mathf.Cos(rad) * r, Mathf.Sin(rad) * r);
            drt.sizeDelta = new Vector2(2f, i % 3 == 0 ? 13f : 8f);
            drt.localRotation = Quaternion.Euler(0f, 0f, -a);
            fades.Add(new FadeItem { graphic = dash, baseColor = ReticleColor, from = 0.62f, to = 1.1f });
        }

        // 固定准星：四段短线 + 中心光点
        const float armLen = 26f;
        const float gap = 14f;
        const float armThick = 2.6f;
        var arms = new[]
        {
            new Vector2(0f, gap + armLen * 0.5f), new Vector2(0f, -gap - armLen * 0.5f),
            new Vector2(-gap - armLen * 0.5f, 0f), new Vector2(gap + armLen * 0.5f, 0f),
        };
        for (var i = 0; i < arms.Length; i++)
        {
            var arm = NewImage($"RArm{i}", holder, solidSprite, ReticleColor);
            var art = (RectTransform)arm.transform;
            art.anchorMin = art.anchorMax = new Vector2(0.5f, 0.5f);
            art.pivot = new Vector2(0.5f, 0.5f);
            art.anchoredPosition = arms[i];
            art.sizeDelta = i < 2 ? new Vector2(armThick, armLen) : new Vector2(armLen, armThick);
            AddFade(arm, 0.55f, 1.05f);
        }

        var dot = NewImage("RCenter", holder, dotSprite, ValueColor);
        Place((RectTransform)dot.transform, new Vector2(0.5f, 0.5f), Vector2.zero, new Vector2(10f, 10f));
        AddFade(dot, 0.55f, 1.05f);
    }

    private void BuildSweep(RectTransform parent)
    {
        sweepBand = NewImage("SweepBand", parent, bandSprite, new Color(FrameColor.r, FrameColor.g, FrameColor.b, 0.32f));
        AddFade(sweepBand, 0f, 0.95f);

        sweepLine = NewImage("SweepLine", parent, solidSprite, FrameColor);
        AddFade(sweepLine, 0f, 0.95f);
        SetRect(sweepBand, 0.9f, 0.98f);
        SetRect(sweepLine, 0.975f, 0.98f);
    }

    // ---------------------------------------------------------------- 工具

    private void AddFade(Graphic graphic, float from, float to)
    {
        var baseColor = graphic.color;              // 保留原始 alpha
        // to 必须钳到 1：否则通电结束（t=1）时元素只走到部分透明度 —— 刻度尺会出现"右边比左边暗"的怪现象
        var f = Mathf.Clamp01(from);
        var tt = Mathf.Clamp(Mathf.Max(to, f + 0.05f), 0f, 1f);
        fades.Add(new FadeItem { graphic = graphic, baseColor = baseColor, from = f, to = tt });
        graphic.color = new Color(baseColor.r, baseColor.g, baseColor.b, 0f);
    }

    private static RectTransform NewRect(string name, Transform parent, Vector2 anchor, Vector2 size)
    {
        var go = new GameObject(name, typeof(RectTransform));
        var rt = (RectTransform)go.transform;
        rt.SetParent(parent, false);
        rt.anchorMin = rt.anchorMax = anchor;
        rt.pivot = new Vector2(0.5f, 0.5f);
        rt.anchoredPosition = Vector2.zero;
        rt.sizeDelta = size;
        return rt;
    }

    private static void StretchFull(RectTransform rt)
    {
        rt.anchorMin = Vector2.zero;
        rt.anchorMax = Vector2.one;
        rt.pivot = new Vector2(0.5f, 0.5f);
        rt.offsetMin = Vector2.zero;
        rt.offsetMax = Vector2.zero;
    }

    private static void Place(RectTransform rt, Vector2 anchor, Vector2 pos, Vector2 size)
    {
        rt.anchorMin = rt.anchorMax = anchor;
        rt.pivot = anchor;
        rt.anchoredPosition = pos;
        rt.sizeDelta = size;
    }

    private static Image NewImage(string name, Transform parent, Sprite sprite, Color color)
    {
        var go = new GameObject(name, typeof(RectTransform), typeof(CanvasRenderer), typeof(Image));
        go.transform.SetParent(parent, false);
        var image = go.GetComponent<Image>();
        image.sprite = sprite;
        image.color = color;
        image.raycastTarget = false;
        return image;
    }

    private static Text NewText(string name, Transform parent, Font font, int size, TextAnchor anchor, Color color, string content)
    {
        var go = new GameObject(name, typeof(RectTransform), typeof(CanvasRenderer), typeof(Text));
        go.transform.SetParent(parent, false);
        var text = go.GetComponent<Text>();
        text.font = font;
        text.fontSize = size;
        text.alignment = anchor;
        text.color = color;
        text.text = content;
        text.raycastTarget = false;
        text.horizontalOverflow = HorizontalWrapMode.Overflow;
        text.verticalOverflow = VerticalWrapMode.Overflow;

        // 一层极淡的暗色投影：HUD 要同时压在"亮的地面/行星"和"黑的深空"上，
        // 只靠发光文字在亮背景上会糊掉（真机截图确认），加一点点暗边就稳了。
        var shadow = go.AddComponent<Shadow>();
        shadow.effectColor = new Color(0f, 0f, 0.04f, 0.62f);
        shadow.effectDistance = new Vector2(1.6f, -1.6f);
        return text;
    }

    // ---------------------------------------------------------------- 程序化贴图

    /// <summary>
    /// 面罩框贴图：圆角矩形细环。alpha = 抗锯齿细线 + 外侧柔和辉光 + 内侧微溢光。
    /// **内部完全透明** —— 面罩本身看不见，只有一圈光。
    /// </summary>
    private static Sprite BuildFrameSprite(float aspect)
    {
        const int h = 720;
        var w = Mathf.Clamp(Mathf.RoundToInt(h * aspect), 320, 2048);
        var tex = NewTexture(w, h);
        var pixels = new Color32[w * h];

        const float margin = 12f;
        const float radius = 56f;
        var halfW = w * 0.5f - margin;
        var halfH = h * 0.5f - margin;
        const float sigma = 0.9f;
        const float glowPx = 15f;

        for (var y = 0; y < h; y++)
        {
            for (var x = 0; x < w; x++)
            {
                var px = x + 0.5f - w * 0.5f;
                var py = y + 0.5f - h * 0.5f;
                var qx = Mathf.Abs(px) - (halfW - radius);
                var qy = Mathf.Abs(py) - (halfH - radius);
                var outside = new Vector2(Mathf.Max(qx, 0f), Mathf.Max(qy, 0f)).magnitude;
                var d = outside + Mathf.Min(Mathf.Max(qx, qy), 0f) - radius;   // 圆角矩形 SDF

                var line = Mathf.Exp(-(d * d) / (2f * sigma * sigma));
                var glow = Mathf.Exp(-Mathf.Abs(d) / glowPx) * 0.20f;
                // 内侧溢光压到 0.03：地面/暗背景下那圈厚光带主要就是它（用户指定"只压内圈"）
                var inner = d < 0f ? Mathf.Exp(d / (glowPx * 1.5f)) * 0.03f : 0f;
                var a = Mathf.Clamp01(line + glow + inner);

                pixels[y * w + x] = new Color32(255, 255, 255, (byte)(a * 255f));
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);
        return Sprite.Create(tex, new Rect(0f, 0f, w, h), new Vector2(0.5f, 0.5f), 100f);
    }

    private static Sprite BuildSolidSprite()
    {
        var tex = NewTexture(4, 4);
        var pixels = new Color32[16];
        for (var i = 0; i < pixels.Length; i++)
        {
            pixels[i] = new Color32(255, 255, 255, 255);
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);
        return Sprite.Create(tex, new Rect(0f, 0f, 4f, 4f), new Vector2(0.5f, 0.5f), 100f);
    }

    private static Sprite BuildDotSprite()
    {
        const int size = 48;
        var tex = NewTexture(size, size);
        var pixels = new Color32[size * size];
        for (var y = 0; y < size; y++)
        {
            for (var x = 0; x < size; x++)
            {
                var d = new Vector2(x + 0.5f - size * 0.5f, y + 0.5f - size * 0.5f).magnitude / (size * 0.5f);
                var a = Mathf.Clamp01(Mathf.Exp(-d * d * 6f));
                pixels[y * size + x] = new Color32(255, 255, 255, (byte)(a * 255f));
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);
        return Sprite.Create(tex, new Rect(0f, 0f, size, size), new Vector2(0.5f, 0.5f), 100f);
    }

    /// <summary>扫描光幕：垂直渐变（下亮上淡）。</summary>
    private static Sprite BuildBandSprite()
    {
        const int w = 8;
        const int h = 64;
        var tex = NewTexture(w, h);
        var pixels = new Color32[w * h];
        for (var y = 0; y < h; y++)
        {
            var a = Mathf.Pow(y / (float)(h - 1), 1.8f);
            for (var x = 0; x < w; x++)
            {
                pixels[y * w + x] = new Color32(255, 255, 255, (byte)(a * 255f));
            }
        }

        tex.SetPixels32(pixels);
        tex.Apply(false, false);
        return Sprite.Create(tex, new Rect(0f, 0f, w, h), new Vector2(0.5f, 0.5f), 100f);
    }

    private static Texture2D NewTexture(int w, int h)
    {
        return new Texture2D(w, h, TextureFormat.RGBA32, false)
        {
            wrapMode = TextureWrapMode.Clamp,
            filterMode = FilterMode.Bilinear,
            name = "HelmetHudTex",
        };
    }
}
