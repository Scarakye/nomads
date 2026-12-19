using UnrealBuildTool;
using System.Collections.Generic;

public class nomads_v1Target : TargetRules
{
	public nomads_v1Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("nomads_v1");
	}
}
