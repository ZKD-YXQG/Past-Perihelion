// 地球云层：单独一层球壳（比地表大 0.4%），用 NASA 全球云图做密度。
// 云比地表稍微快一点转 —— 这一条细节比什么都像"活着的地球"。
Shader "SolarSystem/EarthClouds"
{
    Properties
    {
        _CloudTex ("Cloud Map", 2D) = "black" {}
        _SunDirWS ("Sun Direction (world)", Vector) = (1, 0, 0, 0)
        _Opacity ("Opacity", Range(0, 1)) = 0.92
        _Tint ("Tint", Color) = (1, 1, 1, 1)
        _Cutoff ("Density Cutoff", Range(0, 0.6)) = 0.18
    }

    SubShader
    {
        Tags { "RenderType" = "Transparent" "Queue" = "Transparent" "RenderPipeline" = "UniversalPipeline" }

        Blend SrcAlpha OneMinusSrcAlpha
        ZWrite Off
        Cull Back

        Pass
        {
            Name "EarthClouds"

            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma target 3.0

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
            float4 _CloudTex_ST;
            float4 _SunDirWS;
            float _Opacity;
            float4 _Tint;
            float _Cutoff;
            CBUFFER_END

            TEXTURE2D(_CloudTex);
            SAMPLER(sampler_CloudTex);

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
                o.uv = TRANSFORM_TEX(input.uv, _CloudTex);
                o.normalWS = normalize(TransformObjectToWorldNormal(input.normalOS));
                o.viewDirWS = normalize(GetWorldSpaceViewDir(TransformObjectToWorld(input.positionOS.xyz)));
                return o;
            }

            half4 Frag(Varyings input) : SV_Target
            {
                float density = SAMPLE_TEXTURE2D(_CloudTex, sampler_CloudTex, input.uv).r;
                density = smoothstep(_Cutoff, _Cutoff + 0.35, density);

                float3 n = normalize(input.normalWS);
                float ndl = dot(n, normalize(_SunDirWS.xyz));
                float lit = smoothstep(-0.12, 0.32, ndl);

                // 云在昼面被照亮，夜面只剩很淡的一层；晨昏线上带一点暖色
                float3 c = _Tint.rgb * (0.06 + 1.10 * lit);
                c += float3(1.0, 0.52, 0.22) * exp(-abs(ndl) / 0.2) * 0.22;

                // 边缘（掠射角）稍微加厚一点：加太多会让整个球缘变成一圈白环（抓图确认过）
                float edge = pow(1.0 - saturate(abs(dot(n, input.viewDirWS))), 2.0);
                float alpha = density * _Opacity * (0.80 + 0.20 * edge) * (0.30 + 0.70 * lit);
                return half4(c, saturate(alpha));
            }
            ENDHLSL
        }
    }

    Fallback Off
}
