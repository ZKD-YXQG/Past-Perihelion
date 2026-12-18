using UnityEngine;

/// <summary>
/// HUD 读数与世界单位之间的换算。
///
/// 为什么需要它：本 demo 的世界尺度是**压缩过**的 —— 为了演出好看，云层顶部只放在 950 单位、
/// 行星半径只有 520 单位。如果 HUD 直接把世界单位当米来显示，就会出现两个荒唐读数：
///   · 起飞演出结束时"已出大气"，高度计却只有 900 米；
///   · 到了可玩模式（船在行星上方 1300+ 单位）反而显示出负高度（那是**世界 Y 坐标**，不是离地高度）。
///
/// 所以统一按"云层顶 = 出大气 = 100km"这条锚点做线性映射，
/// 凡是给玩家看的高度读数都走这里，不再各写各的。
/// </summary>
public static class HudScale
{
    /// <summary>云层顶（world units）：越过它就算出大气。</summary>
    public const float AtmosphereTopUnits = 950f;

    /// <summary>出大气对应的高度（米）。</summary>
    public const float AtmosphereTopMeters = 100000f;

    /// <summary>世界单位 → 显示高度（米）。</summary>
    public const float UnitsToMeters = AtmosphereTopMeters / AtmosphereTopUnits;

    public static float AltitudeMeters(float worldUnitsAboveSurface)
    {
        return Mathf.Max(0f, worldUnitsAboveSurface) * UnitsToMeters;
    }

    /// <summary>给 HUD 用的格式化：1000m 以下按米、以上按公里。</summary>
    public static string FormatAltitude(float meters)
    {
        return meters >= 1000f ? $"{meters / 1000f:F1} km" : $"{meters:F0} m";
    }
}
