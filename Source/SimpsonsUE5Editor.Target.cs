using UnrealBuildTool;
public class SimpsonsUE5EditorTarget : TargetRules
{
    public SimpsonsUE5EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SimpsonsUE5");
    }
}
