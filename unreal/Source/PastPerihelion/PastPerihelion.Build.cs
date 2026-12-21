using UnrealBuildTool;
public class PastPerihelion : ModuleRules
{
    public PastPerihelion(ReadOnlyTargetRules Target) : base(Target) {
        if (Target.bBuildEditor) PrivateDependencyModuleNames.Add("AudioMixer");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","SlateCore","ProceduralMeshComponent","PhysicsCore","MediaAssets"});
    }
}
