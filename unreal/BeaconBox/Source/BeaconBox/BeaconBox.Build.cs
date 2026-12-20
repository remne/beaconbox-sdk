// Copyright Remne Technologies AB.

using UnrealBuildTool;

public class BeaconBox : ModuleRules
{
	public BeaconBox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "BeaconBoxSdk", "Json", "Projects" });
	}
}
