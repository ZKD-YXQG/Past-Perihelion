using UnrealBuildTool;
public class PastPerihelionEditorTarget : TargetRules
{
    public PastPerihelionEditorTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("PastPerihelion");
    }
}