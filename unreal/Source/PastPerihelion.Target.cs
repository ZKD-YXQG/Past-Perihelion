using UnrealBuildTool;
public class PastPerihelionTarget : TargetRules
{
    public PastPerihelionTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("PastPerihelion");
    }
}