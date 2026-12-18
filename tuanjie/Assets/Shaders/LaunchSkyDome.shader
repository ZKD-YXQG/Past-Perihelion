// 升空段天空穹顶（LaunchSkyDome）。
//
// 为什么不用内置 Skybox/Procedural：它只有"大气厚度 + tint"两个把手，插值出来是
// **白灰 -> 黑** 的两段式天空（上一版抓图确认），给不出参考视频那条
// "暖橙地平线 -> 青灰云内 -> 白光眩光 -> 深蓝 -> 石板蓝 -> 提亮的黑" 的六段曲线。
// 这里改成跟着相机走的内翻球 + 竖向多段渐变 + 地平线辉光 + 太阳盘/晕，
// 所有颜色由 SkyDirector 按关键帧表插值（颜色值来自对参考视频的逐秒像素采样）。
//
// 移动端成本：1 个球 + 1 个 unlit pass，无贴图采样（仅 1 次哈希抖动），可忽略。
Shader "SolarSystem/LaunchSkyDome"
{
    Properties
    {
        _Zenith ("Zenith", Color) = (0.10, 0.20, 0.38, 1)
        _Mid ("Mid", Color) = (0.22, 0.36, 0.52, 1)
        _Horizon ("Horizon", Color) = (0.62, 0.72, 0.80, 1)
        _Glow ("Horizon Glow", Color) = (0.95, 0.62, 0.32, 1)
        _GlowPower ("Glow Power", Float) = 0.8
        _GlowWidth ("Glow Width", Float) = 0.12
        _SunDir ("Sun Dir", Vector) = (0.2, 0.15, 1.0, 0)
        _SunColor ("Sun Color", Color) = (1.0, 0.86, 0.62, 1)
        _SunIntensity ("Sun Intensity", Float) = 2.4
        _SunSize ("Sun Size", Range(0.002, 0.06)) = 0.012
        _Exposure ("Exposure", Float) = 1.0
    }

    SubShader
    {
        Tags { "RenderType" = "Background" "Queue" = "Background" "RenderPipeline" = "UniversalPipeline" }

        ZWrite Off
        Cull Front
        Blend One Zero

        Pass
        {
            Name "LaunchSkyDome"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _Zenith;
            float4 _Mid;
            float4 _Horizon;
            float4 _Glow;
            float _GlowPower;
            float _GlowWidth;
            float4 _SunDir;
            float4 _SunColor;
            float _SunIntensity;
            float _SunSize;
            float _Exposure;
            CBUFFER_END

            struct Attributes
            {
                float4 positionOS : POSITION;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float3 viewDirWS : TEXCOORD0;
            };

            Varyings Vert(Attributes input)
            {
                Varyings o;
                float3 ws = TransformObjectToWorld(input.positionOS.xyz);
                o.positionCS = TransformWorldToHClip(ws);
                o.viewDirWS = ws - GetCameraPositionWS();
                return o;
            }

            float hash12(float2 p)
            {
                float3 p3 = frac(float3(p.xyx) * 0.1031);
                p3 += dot(p3, p3.yzx + 33.33);
                return frac((p3.x + p3.y) * p3.z);
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float3 dir = normalize(input.viewDirWS);
                float h = dir.y;

                // 竖向三段：地平线 -> 中空 -> 天顶
                float3 col = lerp(_Horizon.rgb, _Mid.rgb, smoothstep(0.0, 0.22, h));
                col = lerp(col, _Zenith.rgb, smoothstep(0.16, 0.62, h));

                // 地平线以下压暗，避免穹顶底缘发亮穿帮
                col = lerp(col, _Horizon.rgb * 0.30, smoothstep(0.0, -0.28, h));

                // 地平线辉光：指数衰减暖带，朝太阳方位一侧更强（黄昏感的主要来源）
                float band = exp(-max(h, 0.0) / max(_GlowWidth, 0.001));
                float3 sunH = normalize(float3(_SunDir.x, 0.0, _SunDir.z) + 1e-4);
                float az = saturate(dot(normalize(float3(dir.x, 0.0, dir.z) + 1e-4), sunH));
                float glow = band * _GlowPower * (0.40 + 0.85 * az * az);
                col += _Glow.rgb * glow;

                // 太阳：硬盘 + 两层晕（交给 Bloom 推成眩光）。
                // 关键：盘面必须按**角度**算，不能用 cos 差值 —— 用 cos 差值时
                // _SunSize=0.012 会画出约 4° 直径的白球，而真实太阳只有 0.5°。
                float3 sd = normalize(_SunDir.xyz);
                float ca = saturate(dot(dir, sd));
                float ang = acos(ca);
                float sunRadius = max(_SunSize, 0.0005);
                float disc = 1.0 - smoothstep(sunRadius * 0.75, sunRadius, ang);
                float halo = pow(ca, 900.0) * 0.55 + pow(ca, 48.0) * 0.16;
                col += _SunColor.rgb * _SunIntensity * (disc + halo);

                col *= _Exposure;

                // 8bit 渐变必出带状纹，加 1/255 抖动
                col += (hash12(input.positionCS.xy) - 0.5) * (1.0 / 255.0);

                return half4(col, 1.0);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
