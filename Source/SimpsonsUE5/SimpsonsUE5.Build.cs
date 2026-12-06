using UnrealBuildTool;
public class SimpsonsUE5 : ModuleRules
{
    public SimpsonsUE5(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core", "CoreUObject", "Engine", "SimpsonsGame"});
    }
}
