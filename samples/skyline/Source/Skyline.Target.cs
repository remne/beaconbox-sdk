// Copyright Remne Technologies AB.

using UnrealBuildTool;

public class SkylineTarget : TargetRules
{
	public SkylineTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Skyline");
	}
}
