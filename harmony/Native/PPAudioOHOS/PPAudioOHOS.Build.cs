using UnrealBuildTool;

public class PPAudioOHOS : ModuleRules
{
    public PPAudioOHOS(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "AudioMixer", "AudioMixerCore"
        });
        PublicSystemLibraries.Add("ohaudio");
    }
}
