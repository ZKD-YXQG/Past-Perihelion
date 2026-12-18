// 地球表面：NASA 日面贴图 + 夜面城市灯 + 晨昏线暖色 + 海面镜面高光。
//
// 为什么不用 URP/Lit：Lit 只会给一颗"蓝球"。真实地球在轨道上最好认的三件事是
//   ① 昼夜分界（terminator）和夜面的城市灯火  ② 海面把太阳反成一小块高光  ③ 晨昏线那圈橙红
// 这三样都是光照模型层面的事，必须自己写。
//
// 贴图来源：NASA Visible Earth（公有领域，见 docs/地球与舰船资产.md）
Shader "SolarSystem/Earth"
{
    Properties
    {
        _DayTex ("Day Map", 2D) = "white" {}
        _NightTex ("Night Lights", 2D) = "black" {}
        _SunDirWS ("Sun Direction (world)", Vector) = (1, 0, 0, 0)
        _Terminator ("Terminator Softness", Range(0.01, 0.5)) = 0.12
        _NightIntensity ("Night Lights Intensity", Range(0, 4)) = 1.7
        _Ambient ("Ambient", Range(0, 0.5)) = 0.05
        _SpecPower ("Ocean Specular Power", Range(4, 200)) = 64
        _SpecStrength ("Ocean Specular Strength", Range(0, 2)) = 0.85
        _AtmoTint ("Terminator Tint", Color) = (1.0, 0.45, 0.18, 1)
    }

    SubShader
    {
        Tags { "RenderType" = "Opaque" "RenderPipeline" = "UniversalPipeline" }

        Pass
        {
            Name "EarthSurface"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _DayTex_ST;
            float4 _NightTex_ST;
            float4 _SunDirWS;
            float _Terminator;
            float _NightIntensity;
            float _Ambient;
            float _SpecPower;
            float _SpecStrength;
            float4 _AtmoTint;
            CBUFFER_END

            TEXTURE2D(_DayTex);
            SAMPLER(sampler_DayTex);
            TEXTURE2D(_NightTex);
            SAMPLER(sampler_NightTex);

            struct Attributes
            {
                float4 positionOS : POSITION;
                float3 normalOS : NORMAL;
                float2 uv : TEXCOORD0;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv : TEXCOORD0;
                float3 normalWS : TEXCOORD1;
                float3 viewDirWS : TEXCOORD2;
            };

            Varyings Vert(Attributes input)
            {
                Varyings o;
                o.positionCS = TransformObjectToHClip(input.positionOS.xyz);
                o.uv = TRANSFORM_TEX(input.uv, _DayTex);
                o.normalWS = normalize(TransformObjectToWorldNormal(input.normalOS));
                o.viewDirWS = normalize(GetWorldSpaceViewDir(TransformObjectToWorld(input.positionOS.xyz)));
                return o;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float3 n = normalize(input.normalWS);
                float3 sun = normalize(_SunDirWS.xyz);
                float ndl = dot(n, sun);

                float3 day = SAMPLE_TEXTURE2D(_DayTex, sampler_DayTex, input.uv).rgb;
                float3 night = SAMPLE_TEXTURE2D(_NightTex, sampler_NightTex, input.uv).rgb;

                float lit = smoothstep(-_Terminator, _Terminator, ndl);
                float3 dayCol = day * (saturate(ndl) * 1.15 + _Ambient);

                // 晨昏线暖色：大气把阳光折成一条橙红带
                float band = exp(-abs(ndl) / 0.18) * lit;
                dayCol += _AtmoTint.rgb * band * 0.35 * day;

                // 夜面城市灯（贴图本身就是灯网）；再补一点极弱的反照，免得夜面死黑
                float3 nightCol = night * _NightIntensity * (1.0 - lit);
                nightCol += day * 0.025;

                // 海面镜面：用"蓝通道明显高于红绿"近似海陆掩膜（够用，不额外占一张贴图）
                float ocean = saturate((day.b - max(day.r, day.g)) * 3.0);
                float3 h = normalize(sun + normalize(input.viewDirWS));
                float spec = pow(saturate(dot(n, h)), _SpecPower) * ocean * _SpecStrength * lit;

                return half4(dayCol + nightCol + spec, 1.0);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
