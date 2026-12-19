using UnrealBuildTool;

public class nomads_v1 : ModuleRules
{
	public nomads_v1(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",     // Input Actions + Mapping Context (rebindable controls)
			"AIModule",          // AIController, crowd following (Detour Crowd)
			"NavigationSystem"   // NavMesh queries (snap clicks and formation slots)
		});

		PublicIncludePaths.AddRange(new string[] {
			"nomads_v1",
			"nomads_v1/RTS"
		});
	}
}
