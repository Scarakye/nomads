using UnrealBuildTool;

public class nomads_v1 : ModuleRules
{
	public nomads_v1(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

			// Editor-only: the Nomad Generation Tool window (Editor Utility Widget + 3D preview). Never added to a game build.
			if (Target.bBuildEditor)
			{
				PrivateDependencyModuleNames.AddRange(new string[] {
					"Blutility",   // UEditorUtilityWidget
					"UMGEditor",
					"UnrealEd"     // SEditorViewport, FPreviewScene
				});
			}

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",     // Input Actions + Mapping Context (rebindable controls)
			"AIModule",          // AIController, crowd following (Detour Crowd)
			"NavigationSystem",  // NavMesh queries (snap clicks and formation slots)
			"GameplayTags",      // Tags for unit states and StateTree events (Unit.State.*, Unit.Order.*)
			"StateTreeModule",   // StateTree: tasks/conditions for the unit state system
			"GameplayStateTreeModule", // StateTree AI component that runs a tree on the AI controller
			"UMG",               // UI widgets (HUD: Nomads list, info panel, status widget)
			"Slate",
			"SlateCore"
		});

		PublicIncludePaths.AddRange(new string[] {
			"nomads_v1",
			"nomads_v1/RTS",
			"nomads_v1/AI",
			"nomads_v1/Resources",
			"nomads_v1/Genetics",
			"nomads_v1/SidePanel",
			"nomads_v1/UI",
				"nomads_v1/Tools"
		});
	}
}
