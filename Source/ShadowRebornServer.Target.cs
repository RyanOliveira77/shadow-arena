using UnrealBuildTool;

public class ShadowRebornServerTarget : TargetRules
{
    public ShadowRebornServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        ExtraModuleNames.Add("ShadowReborn");
    }
}
