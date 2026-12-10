using UnrealBuildTool;
public class ShadowReborn : ModuleRules
{
    public ShadowReborn(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "HTTP" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Sockets", "Networking", "Json", "MoviePlayer", "Slate", "SlateCore" });
    }
}
