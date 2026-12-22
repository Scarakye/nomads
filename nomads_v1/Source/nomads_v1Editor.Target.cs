using UnrealBuildTool;
using System.Collections.Generic;

public class nomads_v1EditorTarget : TargetRules
{
	public nomads_v1EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "nomads_v1", "nomads_v1Editor" });
	}
}
