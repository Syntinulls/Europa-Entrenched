using UnrealBuildTool;
public class EuropaTarget : TargetRules
{
    public EuropaTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Europa");
    }
}
