using UnrealBuildTool;

public class SimpsonsEditor : ModuleRules
{
    public SimpsonsEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "EngineSettings", "UnrealEd", "AssetTools",
            "Slate", "SlateCore", "ToolMenus", "LevelEditor", "SimpsonsGame"
        });
    }
}
