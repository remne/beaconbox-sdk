// Copyright Remne Technologies AB.

using UnrealBuildTool;

public class OnlineSubsystemBeaconBox : ModuleRules
{
	public OnlineSubsystemBeaconBox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "OnlineBase", "OnlineSubsystem" });
		PrivateDependencyModuleNames.AddRange(new string[] { "BeaconBox", "Engine", "OnlineSubsystemUtils" });
	}
}
