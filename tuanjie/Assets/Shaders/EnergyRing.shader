// 能量涟漪环：起飞点扩散出去的重力波 / 冲击环。
//
// 设定（人类科技高于 COD13）：起飞**不起尘**，地面被推开的是一圈圈发光的能量环。
// 做法：整块方形面片水平铺在地面上，环半径由 _Pulse 从 0 → 1 推进，环宽 _RingWidth，
//       加性混合 + HDR 颜色 → 交给 Bloom 出光晕。
Shader "SolarSystem/EnergyRing"
{
    Properties
    {
        _Color ("Color", Color) = (0.55, 1.45, 1.75, 1)
        _Intensity ("Intensity", Float) = 1.0
        _RingWidth ("Ring Width", Range(0.005, 0.5)) = 0.05
        _Pulse ("Pulse", Range(0, 1.2)) = 0.2
        _Inner ("Inner Glow", Range(0, 1)) = 0.15
    }

    SubShader
    {
        Tags { "RenderType" = "Transparent" "Queue" = "Transparent" "RenderPipeline" = "UniversalPipeline" }

        Blend SrcAlpha One
        ZWrite Off
        Cull Off

        Pass
        {
            Name "EnergyRing"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _Color;
            float _Intensity;
            float _RingWidth;
            float _Pulse;
            float _Inner;
            CBUFFER_END

            struct Attributes
            {
                float4 positionOS : POSITION;
                float2 uv : TEXCOORD0;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv : TEXCOORD0;
            };

            Varyings Vert(Attributes input)
            {
                Varyings o;
                o.positionCS = TransformObjectToHClip(input.positionOS.xyz);
                o.uv = input.uv;
                return o;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float r = length(input.uv - 0.5) * 2.0;

                // 主环：半径随时间推进，环宽固定；越往外越淡（能量扩散）
                float band = exp(-pow((r - _Pulse) / max(0.001, _RingWidth), 2.0));
                band *= saturate(1.0 - _Pulse * 0.55);

                // 内侧余辉：起飞点附近的地面被照亮
                float inner = smoothstep(_Pulse, 0.0, r) * _Inner;

                float a = saturate((band + inner) * _Intensity);
                return half4(_Color.rgb * a, a);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
