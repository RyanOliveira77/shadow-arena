using UnrealBuildTool;
public class ShadowRebornTarget : TargetRules
{
    public ShadowRebornTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("ShadowReborn");
    }
}
