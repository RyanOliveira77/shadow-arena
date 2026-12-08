using UnrealBuildTool;
public class ShadowRebornEditorTarget : TargetRules
{
    public ShadowRebornEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("ShadowReborn");
    }
}
