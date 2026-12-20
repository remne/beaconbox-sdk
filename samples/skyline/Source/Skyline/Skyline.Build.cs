// Copyright Remne Technologies AB.

using UnrealBuildTool;

public class Skyline : ModuleRules
{
	public Skyline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "BeaconBox" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Niagara", "Slate", "SlateCore" });
	}
}
