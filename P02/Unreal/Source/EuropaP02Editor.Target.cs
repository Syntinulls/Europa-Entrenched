using UnrealBuildTool;
public class EuropaP02EditorTarget : TargetRules
{
    public EuropaP02EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Europa");
    }
}
