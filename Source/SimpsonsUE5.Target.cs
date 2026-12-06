using UnrealBuildTool;
public class SimpsonsUE5Target : TargetRules
{
    public SimpsonsUE5Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SimpsonsUE5");
    }
}
