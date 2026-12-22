using UnrealBuildTool;

public class nomads_v1Editor : ModuleRules
{
	public nomads_v1Editor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Slate",
			"SlateCore",
			"UMG",
			"Blutility",
			"UnrealEd",
			"nomads_v1"
		});
	}
}
