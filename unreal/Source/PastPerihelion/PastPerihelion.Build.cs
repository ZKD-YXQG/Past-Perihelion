using UnrealBuildTool;
public class PastPerihelion : ModuleRules
{
    public PastPerihelion(ReadOnlyTargetRules Target) : base(Target) {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","SlateCore","ProceduralMeshComponent"});
    }
}
