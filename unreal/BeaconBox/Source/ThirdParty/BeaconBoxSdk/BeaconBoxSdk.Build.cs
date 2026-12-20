// Copyright Remne Technologies AB.

using System.IO;
using UnrealBuildTool;

/// The prebuilt BeaconBox library and its C header.
public class BeaconBoxSdk : ModuleRules
{
	public BeaconBoxSdk(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;
		PublicSystemIncludePaths.Add(Path.Combine(ModuleDirectory, "include"));

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			string Folder = Path.Combine(ModuleDirectory, "Win64");
			PublicAdditionalLibraries.Add(Path.Combine(Folder, "beaconbox_sdk.dll.lib"));
			PublicDelayLoadDLLs.Add("beaconbox_sdk.dll");
			RuntimeDependencies.Add("$(TargetOutputDir)/beaconbox_sdk.dll", Path.Combine(Folder, "beaconbox_sdk.dll"));
		}
		else if (Target.Platform == UnrealTargetPlatform.Linux)
		{
			string Library = Path.Combine(ModuleDirectory, "Linux", "libbeaconbox_sdk.so");
			PublicAdditionalLibraries.Add(Library);
			RuntimeDependencies.Add("$(TargetOutputDir)/libbeaconbox_sdk.so", Library);
		}
	}
}
