using UnrealBuildTool;
public class PastPerihelion : ModuleRules
{
    public PastPerihelion(ReadOnlyTargetRules Target) : base(Target) {
        if (Target.bBuildEditor) PrivateDependencyModuleNames.Add("AudioMixer");
        if (Target.bBuildEditor && Target.Platform == UnrealTargetPlatform.Win64)
            PrivateDependencyModuleNames.AddRange(new[]{"AudioMixerCore","NonRealtimeAudioRenderer","ImageWriteQueue","ImageWrapper"});
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","SlateCore","ProceduralMeshComponent","PhysicsCore","MediaAssets"});
    }
}
