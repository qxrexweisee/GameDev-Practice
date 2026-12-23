
using UnrealBuildTool;

public class PaperPractice : ModuleRules
{
    public PaperPractice(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
{
    "Core",
    "CoreUObject",
    "Engine",
    "InputCore",
    "EnhancedInput",
    "Paper2D",
    "Niagara"
});

        PrivateDependencyModuleNames.AddRange(new string[]
        {
        });
    }
}
