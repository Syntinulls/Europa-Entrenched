using UnrealBuildTool;
public class EuropaP02Target : TargetRules
{
    public EuropaP02Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Europa");
    }
}
