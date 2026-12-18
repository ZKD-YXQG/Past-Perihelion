// 尾流柱（引擎喷流的核心层）。
//
// 这是"广告牌粒子"做不到的那一层：连续的、有方向性的喷流。
// 做法：锥体网格 + 程序化噪声（沿轴向滚动）+ 径向淡出 + 轴向渐变 + 加性混合，
// 颜色用 HDR（>1）交给 Bloom 出光晕 —— 参考 COD/战地的引擎尾焰分层结构。
Shader "SolarSystem/PlumeColumn"
{
    Properties
    {
        _CoreColor ("Core Color", Color) = (2.4, 2.0, 1.4, 1)
        _EdgeColor ("Edge Color", Color) = (1.0, 0.42, 0.15, 1)
        _ScrollSpeed ("Scroll Speed", Float) = 1.6
        _NoiseScale ("Noise Scale", Float) = 6.0
        _NoiseStrength ("Noise Strength", Float) = 0.35
        _Intensity ("Intensity", Float) = 1.0
        _FadePower ("Length Fade", Float) = 1.6
    }

    SubShader
    {
        Tags { "RenderType" = "Transparent" "Queue" = "Transparent" "RenderPipeline" = "UniversalPipeline" }

        Blend SrcAlpha One       // 加性
        ZWrite Off
        Cull Off

        Pass
        {
            Name "PlumeColumn"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _CoreColor;
            float4 _EdgeColor;
            float _ScrollSpeed;
            float _NoiseScale;
            float _NoiseStrength;
            float _Intensity;
            float _FadePower;
            CBUFFER_END

            struct Attributes
            {
                float4 positionOS : POSITION;
                float2 uv : TEXCOORD0;
                float3 normalOS : NORMAL;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv : TEXCOORD0;
                float3 normalWS : TEXCOORD1;
                float3 viewDirWS : TEXCOORD2;
            };

            // 便宜的 3D 值噪声（够用，不用贴图）
            float hash31(float3 p)
            {
                p = frac(p * 0.3183099 + float3(0.1, 0.2, 0.3));
                p *= 17.0;
                return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
            }

            float noise3(float3 p)
            {
                float3 i = floor(p);
                float3 f = frac(p);
                f = f * f * (3.0 - 2.0 * f);
                float n000 = hash31(i + float3(0, 0, 0));
                float n100 = hash31(i + float3(1, 0, 0));
                float n010 = hash31(i + float3(0, 1, 0));
                float n110 = hash31(i + float3(1, 1, 0));
                float n001 = hash31(i + float3(0, 0, 1));
                float n101 = hash31(i + float3(1, 0, 1));
                float n011 = hash31(i + float3(0, 1, 1));
                float n111 = hash31(i + float3(1, 1, 1));
                return lerp(
                    lerp(lerp(n000, n100, f.x), lerp(n010, n110, f.x), f.y),
                    lerp(lerp(n001, n101, f.x), lerp(n011, n111, f.x), f.y),
                    f.z);
            }

            Varyings Vert(Attributes input)
            {
                Varyings o;
                o.positionCS = TransformObjectToHClip(input.positionOS.xyz);
                o.uv = input.uv;
                o.normalWS = TransformObjectToWorldNormal(input.normalOS);
                o.viewDirWS = normalize(GetWorldSpaceViewDir(TransformObjectToWorld(input.positionOS.xyz)));
                return o;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                // uv.x = 环向，uv.y = 轴向（0 靠近喷口，1 尾端）
                float along = input.uv.y;

                // 沿轴向滚动的噪声（喷流在流动）
                float3 npos = float3(input.uv.x * _NoiseScale, along * _NoiseScale - _Time.y * _ScrollSpeed, 0.3);
                float n = noise3(npos);

                // 轴向渐变：喷口最亮，尾端衰减
                float lengthFade = pow(saturate(1.0 - along), _FadePower);

                // 径向淡出：锥体侧面越靠外越亮（像被照亮的喷流边缘），正面几乎透明
                float facing = saturate(dot(normalize(input.normalWS), normalize(input.viewDirWS)));
                float edge = pow(1.0 - facing, 1.5);

                float mask = lengthFade * (0.35 + 0.65 * edge);
                mask *= lerp(1.0 - _NoiseStrength, 1.0, n);   // 噪声扰动
                mask *= _Intensity;

                float3 color = lerp(_EdgeColor.rgb, _CoreColor.rgb, pow(saturate(1.0 - along), 2.0));
                return half4(color * mask, mask);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
