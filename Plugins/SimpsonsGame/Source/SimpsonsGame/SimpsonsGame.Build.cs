using UnrealBuildTool;
public class SimpsonsGame : ModuleRules
{
    public SimpsonsGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","DeveloperSettings"});
        PrivateDependencyModuleNames.AddRange(new[] {"Slate","SlateCore","Json","Networking","Sockets","EngineSettings","ProceduralMeshComponent"});
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.Add("bcrypt.lib");
    }
}
