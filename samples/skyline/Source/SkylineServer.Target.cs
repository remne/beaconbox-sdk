// Copyright BeaconBox.

using UnrealBuildTool;

// The dedicated server: no window, no sound, no rendering. Building it needs
// Unreal Engine built from source; the installed engine has no server target.
public class SkylineServerTarget : TargetRules
{
	public SkylineServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Skyline");
	}
}
