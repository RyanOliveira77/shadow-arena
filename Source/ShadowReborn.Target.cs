using UnrealBuildTool;
public class ShadowRebornTarget : TargetRules
{
    public ShadowRebornTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        ExtraModuleNames.Add("ShadowReborn");
    }
}
