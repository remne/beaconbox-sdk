// Copyright Remne Technologies AB.

using UnrealBuildTool;

public class Skyline : ModuleRules
{
	public Skyline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Each file stands on its own, so two may use the same name for something of their own.
		bUseUnity = false;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "BeaconBox" });
		PrivateDependencyModuleNames.AddRange(new string[] { "HTTP", "Niagara", "Slate", "SlateCore" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// Reads the players' pictures.
			PublicSystemLibraries.Add("windowscodecs.lib");
		}
	}
}
