// 行星大气（球形大气壳 raymarch）。
//
// 设计修正：太空里不该有"全局体积雾"——星际空间是真空。
// 真实的体积感只存在于两处：
//   1) 行星周围的大气球壳（离地表越高越稀薄，射线不穿过就直接跳过）
//   2) 舰船尾焰 / 碰撞尘埃 —— 那些是粒子特效，不属于全屏 pass
//
// 本 shader 只负责第 1 种：对每条射线求与"大气球壳"的交集区间 [t0, t1]，
// 只在这个区间内 raymarch，超出大气（或射线根本没穿过）就原样返回。
// 精度档位 = 步数，供逐项自动画质校准使用。
Shader "SolarSystem/PlanetAtmosphere"
{
    Properties
    {
        _TintColor ("Tint Color", Color) = (0.35, 0.62, 1.0, 1)
        _PlanetCenter ("Planet Center", Vector) = (0, 0, 0, 0)
        _PlanetRadius ("Planet Radius", Float) = 4.5
        _AtmosphereHeight ("Atmosphere Height", Float) = 3.0
        _Density ("Density", Float) = 0.55
        _Falloff ("Height Falloff", Float) = 3.0
        _Steps ("Steps", Range(2, 32)) = 12
        _SunIntensity ("Sun Intensity", Float) = 1.2
        _MaxDistance ("Max Distance", Float) = 600
    }

    SubShader
    {
        Tags { "RenderType" = "Opaque" "RenderPipeline" = "UniversalPipeline" }

        ZWrite Off
        ZTest Always
        Cull Off

        Pass
        {
            Name "PlanetAtmosphere"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/DeclareDepthTexture.hlsl"
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Lighting.hlsl"

            TEXTURE2D_X(_BlitTexture);
            // sampler_LinearClamp 由 URP Core.hlsl 声明，不要重复声明

            CBUFFER_START(UnityPerMaterial)
            float4 _TintColor;
            float4 _PlanetCenter;
            float _PlanetRadius;
            float _AtmosphereHeight;
            float _Density;
            float _Falloff;
            float _Steps;
            float _SunIntensity;
            float _MaxDistance;
            CBUFFER_END

            struct Attributes
            {
                uint vertexID : SV_VertexID;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv : TEXCOORD0;
            };

            Varyings Vert(Attributes input)
            {
                Varyings output;
                output.positionCS = GetFullScreenTriangleVertexPosition(input.vertexID);
                output.uv = GetFullScreenTriangleTexCoord(input.vertexID);
                return output;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float2 uv = input.uv;
                float3 scene = SAMPLE_TEXTURE2D_X(_BlitTexture, sampler_LinearClamp, uv).rgb;

                if (_Density <= 0.0001)
                {
                    return half4(scene, 1.0);
                }

                float3 camPos = _WorldSpaceCameraPos;
                float rawDepth = SampleSceneDepth(uv);
                float3 worldPos = ComputeWorldSpacePosition(uv, rawDepth, UNITY_MATRIX_I_VP);

                float3 toPixel = worldPos - camPos;
                float sceneDist = min(length(toPixel), _MaxDistance);
                float3 rayDir = toPixel / max(length(toPixel), 0.0001);

                // ---- 与大气球壳求交 ----
                float atmoRadius = _PlanetRadius + _AtmosphereHeight;
                float3 oc = camPos - _PlanetCenter.xyz;
                float b = dot(oc, rayDir);
                float c = dot(oc, oc) - atmoRadius * atmoRadius;
                float disc = b * b - c;

                // 射线完全没碰到大气 → 直接跳过（太空里绝大多数像素都走这条路）
                if (disc <= 0.0)
                {
                    return half4(scene, 1.0);
                }

                float sqrtDisc = sqrt(disc);
                float tEnter = max(-b - sqrtDisc, 0.0);
                float tExit = min(-b + sqrtDisc, sceneDist);

                if (tExit <= tEnter)
                {
                    return half4(scene, 1.0);
                }

                int steps = (int)clamp(_Steps, 2.0, 32.0);
                float span = tExit - tEnter;
                float stepLen = span / steps;

                float3 sunDir = normalize(_MainLightPosition.xyz);
                float3 sunCol = _MainLightColor.rgb;

                float transmittance = 1.0;
                float3 accum = 0.0;

                for (int i = 0; i < steps; i++)
                {
                    float3 p = camPos + rayDir * (tEnter + stepLen * (i + 0.5));

                    // 到星球中心的距离 → 海拔归一化（0 = 地表，1 = 大气层顶）
                    float distFromCenter = length(p - _PlanetCenter.xyz);
                    float altitude = saturate((distFromCenter - _PlanetRadius) / max(_AtmosphereHeight, 0.001));
                    float density = _Density * exp(-altitude * _Falloff);

                    float d = density * stepLen;

                    // 太阳方向的散射：边缘（掠射）比正对更亮，形成行星边缘那一圈光晕
                    float cosTheta = saturate(dot(-rayDir, sunDir));
                    float phase = pow(cosTheta, 6.0) * 2.2 + 0.15;
                    float3 lit = _TintColor.rgb * 0.5 + sunCol * _SunIntensity * phase;

                    accum += transmittance * lit * d;
                    transmittance *= saturate(1.0 - d);
                }

                return half4(scene * transmittance + accum, 1.0);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
