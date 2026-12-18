using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;

/// <summary>
/// 自研体积雾 RendererFeature（URP 14 没内置体积雾；Tuanjie 分支里也没有 FullScreenPassRendererFeature）。
/// 做法：在后期之前插入一个全屏 pass，用材质（SolarSystem/VolumetricFog）沿射线 raymarch 累积雾量。
/// 精度由材质的 _Steps 控制 —— 自动画质校准会把它当成一个"档位"来测。
/// </summary>
public class VolumetricFogFeature : ScriptableRendererFeature
{
    [System.Serializable]
    public class FogSettings
    {
        public Material material;
        public RenderPassEvent injectionPoint = RenderPassEvent.BeforeRenderingPostProcessing;
    }

    public FogSettings settings = new FogSettings();

    private FogPass pass;

    public override void Create()
    {
        pass = new FogPass(settings)
        {
            renderPassEvent = settings.injectionPoint,
        };
    }

    public override void AddRenderPasses(ScriptableRenderer renderer, ref RenderingData renderingData)
    {
        if (settings.material == null)
        {
            return;
        }

        renderer.EnqueuePass(pass);
    }

    protected override void Dispose(bool disposing)
    {
        pass?.Dispose();
    }

    private class FogPass : ScriptableRenderPass
    {
        private readonly FogSettings settings;
        private RTHandle temp;

        public FogPass(FogSettings settings)
        {
            this.settings = settings;
            ConfigureInput(ScriptableRenderPassInput.Depth);
        }

        public override void Execute(ScriptableRenderContext context, ref RenderingData renderingData)
        {
            var cameraType = renderingData.cameraData.cameraType;
            if (cameraType != CameraType.Game && cameraType != CameraType.SceneView)
            {
                return;
            }

            var cmd = CommandBufferPool.Get("VolumetricFog");
            var source = renderingData.cameraData.renderer.cameraColorTargetHandle;

            var descriptor = renderingData.cameraData.cameraTargetDescriptor;
            descriptor.depthBufferBits = 0;
            // 必须用 Bilinear：Point 采样会让整层大气变成"马赛克"（曾经踩过）
            RenderingUtils.ReAllocateIfNeeded(ref temp, descriptor, FilterMode.Bilinear, TextureWrapMode.Clamp,
                name: "_VolumetricFogTemp");

            Blitter.BlitCameraTexture(cmd, source, temp, settings.material, 0);
            Blitter.BlitCameraTexture(cmd, temp, source);

            context.ExecuteCommandBuffer(cmd);
            CommandBufferPool.Release(cmd);
        }

        public void Dispose()
        {
            temp?.Release();
        }
    }
}
