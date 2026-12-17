using UnrealBuildTool;
public class EuropaEditorTarget : TargetRules
{
    public EuropaEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Europa");
    }
}
