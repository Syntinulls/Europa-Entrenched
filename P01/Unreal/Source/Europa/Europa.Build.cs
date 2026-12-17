using UnrealBuildTool;
public class Europa : ModuleRules
{
    public Europa(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "ProceduralMeshComponent", "AudioMixer", "RenderCore", "RHI", "Slate", "SlateCore"
        });
    }
}
