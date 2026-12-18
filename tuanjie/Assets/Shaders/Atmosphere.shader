// 行星大气壳：菲涅尔边缘光 + 向阳侧加亮 + 前向散射。
//
// 这是"地球看起来像地球"的最后一块：没有这圈光，行星就是一颗贴了图的球。
// 两层壳（内层紧、亮；外层松、淡）叠出厚度感。
Shader "SolarSystem/Atmosphere"
{
    Properties
    {
        _Color ("Atmosphere Color", Color) = (0.36, 0.62, 1.0, 1)
        _SunDirWS ("Sun Direction (world)", Vector) = (1, 0, 0, 0)
        _Power ("Rim Power", Range(0.5, 8)) = 3.0
        _Intensity ("Intensity", Range(0, 4)) = 1.0
        _SunBoost ("Sun Side Boost", Range(0, 3)) = 1.1
        _Forward ("Forward Scatter", Range(0, 2)) = 0.5
        _AlphaMax ("Max Opacity", Range(0, 1)) = 0.6
    }

    SubShader
    {
        Tags { "RenderType" = "Transparent" "Queue" = "Transparent" "RenderPipeline" = "UniversalPipeline" }

        // 用 Alpha 混合而不是加性：加性叠两层会直接烧成白环（抓图里那圈"甜甜圈"）。
        // Alpha 混合保得住蓝色色相，观感更接近真实的行星大气照片。
        Blend SrcAlpha OneMinusSrcAlpha
        ZWrite Off
        Cull Back

        Pass
        {
            Name "Atmosphere"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _Color;
            float4 _SunDirWS;
            float _Power;
            float _Intensity;
            float _SunBoost;
            float _Forward;
            float _AlphaMax;
            CBUFFER_END

            struct Attributes
            {
                float4 positionOS : POSITION;
                float3 normalOS : NORMAL;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float3 normalWS : TEXCOORD0;
                float3 viewDirWS : TEXCOORD1;
            };

            Varyings Vert(Attributes input)
            {
                Varyings o;
                o.positionCS = TransformObjectToHClip(input.positionOS.xyz);
                o.normalWS = normalize(TransformObjectToWorldNormal(input.normalOS));
                o.viewDirWS = normalize(GetWorldSpaceViewDir(TransformObjectToWorld(input.positionOS.xyz)));
                return o;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float3 n = normalize(input.normalWS);
                float3 v = normalize(input.viewDirWS);
                float3 sun = normalize(_SunDirWS.xyz);

                // 边缘越掠射越亮
                float rim = pow(1.0 - saturate(dot(n, v)), _Power);

                // 向阳的半个球更亮（大气被太阳照亮）
                float sunSide = saturate(dot(n, sun) * 0.5 + 0.5);
                float boost = 1.0 + _SunBoost * pow(sunSide, 2.0);

                // 前向散射：镜头朝着太阳看过去时，大气发白、变亮
                float forward = pow(saturate(dot(v, -sun)), 4.0) * _Forward;

                float a = saturate(rim * _Intensity * boost + forward * 0.18);
                a = min(a, _AlphaMax);          // 不封顶的话边缘会直接烧成白环
                float3 c = _Color.rgb * (0.75 + 0.55 * rim);
                return half4(c, a);
            }
            ENDHLSL
        }
    }

    Fallback Off
}
