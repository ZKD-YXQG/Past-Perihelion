// 云层（起飞穿云段）。真体积云在移动端太贵，这里用"多层滚动面片 + 噪声 alpha"的经典做法：
//
//   1) 大平面（几千平米）水平铺在 300~2000m 之间，相机上升时一层层穿过去 → 速度感主要靠它
//   2) alpha 来自程序化噪声图（运行时生成），四周做径向柔化，避免看到方片边缘
//   3) Cull Off：从下往上看和从上往下看都要可见
//
// 材质必须落成资产（Assets/Resources/CloudLayer.mat），否则只靠 Shader.Find 会被构建剥离。
Shader "SolarSystem/CloudLayer"
{
    Properties
    {
        _MainTex ("Noise (alpha)", 2D) = "white" {}
        _Tint ("Tint", Color) = (0.78, 0.84, 0.95, 1)
        _Opacity ("Opacity", Range(0, 1)) = 0.55
        _EdgeSoft ("Edge Soft", Range(0.05, 0.9)) = 0.45
        _Contrast ("Contrast", Range(0.2, 4)) = 1.6
        _TopTint ("Top Tint (sunlit)", Color) = (0.95, 0.97, 1.0, 1)
        _BottomTint ("Bottom Tint (sunset)", Color) = (0.85, 0.55, 0.36, 1)
        _Glare ("In-cloud Glare", Range(0, 2)) = 0
    }

    SubShader
    {
        Tags { "RenderType" = "Transparent" "Queue" = "Transparent" "RenderPipeline" = "UniversalPipeline" }

        Blend SrcAlpha OneMinusSrcAlpha
        ZWrite Off
        Cull Off

        Pass
        {
            Name "CloudLayer"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _MainTex_ST;
            float4 _Tint;
            float _Opacity;
            float _EdgeSoft;
            float _Contrast;
            float4 _TopTint;
            float4 _BottomTint;
            float _Glare;
            CBUFFER_END

            TEXTURE2D(_MainTex);
            SAMPLER(sampler_MainTex);

            struct Attributes
            {
                float4 positionOS : POSITION;
                float2 uv : TEXCOORD0;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv : TEXCOORD0;
                float3 positionWS : TEXCOORD1;
                float3 viewDirWS : TEXCOORD2;   // 片段 -> 相机
            };

            Varyings Vert(Attributes input)
            {
                Varyings o;
                o.positionCS = TransformObjectToHClip(input.positionOS.xyz);
                o.uv = TRANSFORM_TEX(input.uv, _MainTex);
                o.positionWS = TransformObjectToWorld(input.positionOS.xyz);
                o.viewDirWS = GetCameraPositionWS() - o.positionWS;
                return o;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float n = SAMPLE_TEXTURE2D(_MainTex, sampler_MainTex, input.uv).a;

                // 对比度：把噪声推成"有厚有薄"的云，而不是一层均匀的雾
                n = saturate((n - 0.5) * _Contrast + 0.5);

                // 四周柔化：让面片的方边消失（云层之间才能自然叠起来）
                float2 d = input.uv - 0.5;
                float r = length(d) * 2.0;
                float soft = 1.0 - smoothstep(1.0 - _EdgeSoft, 1.0, r);

                // 双面受光：往下看（v.y>0）是太阳打亮的白顶，往上看是夕阳染的暖底
                float3 v = normalize(input.viewDirWS);
                float3 lit = lerp(_BottomTint.rgb, _TopTint.rgb, smoothstep(-0.15, 0.25, v.y));

                // 高度差带来一点明暗：上层云更亮
                float3 tint = _Tint.rgb * lit * (0.82 + 0.35 * saturate(input.positionWS.y / 2400.0));

                float a = saturate(n * soft * _Opacity);
                // 云内眩光：相机夹在云里时整层提亮成奶白（出云那一下的闪）
                return half4(tint * (0.55 + 0.75 * n) + _Glare * lit, a);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
