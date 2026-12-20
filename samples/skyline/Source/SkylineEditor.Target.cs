// Copyright Remne Technologies AB.

using UnrealBuildTool;

public class SkylineEditorTarget : TargetRules
{
	public SkylineEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Skyline");
	}
}
