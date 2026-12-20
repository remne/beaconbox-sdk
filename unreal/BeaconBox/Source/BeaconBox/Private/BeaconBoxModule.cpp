// Copyright Remne Technologies AB.

#include "BeaconBoxModule.h"

#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogBeaconBox);
IMPLEMENT_MODULE(FBeaconBoxModule, BeaconBox)

void FBeaconBoxModule::StartupModule()
{
#if PLATFORM_WINDOWS
	// A packaged game has the library beside its program; the editor loads it
	// from the plugin.
	const FString Name = TEXT("beaconbox_sdk.dll");
	const FString Beside = FPaths::Combine(FPlatformProcess::BaseDir(), Name);
	if (FPaths::FileExists(Beside))
	{
		Library = FPlatformProcess::GetDllHandle(*Beside);
	}
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("BeaconBox"));
	if (Library == nullptr && Plugin.IsValid())
	{
		Library = FPlatformProcess::GetDllHandle(*FPaths::Combine(
			Plugin->GetBaseDir(), TEXT("Source/ThirdParty/BeaconBoxSdk/Win64"), Name));
	}
	UE_CLOG(Library == nullptr, LogBeaconBox, Error, TEXT("%s was not found; BeaconBox is off."), *Name);
#endif
}

void FBeaconBoxModule::ShutdownModule()
{
	if (Library != nullptr)
	{
		FPlatformProcess::FreeDllHandle(Library);
		Library = nullptr;
	}
}

bool FBeaconBoxModule::IsLibraryLoaded()
{
#if PLATFORM_WINDOWS
	const FBeaconBoxModule* Module = FModuleManager::GetModulePtr<FBeaconBoxModule>(TEXT("BeaconBox"));
	return Module != nullptr && Module->Library != nullptr;
#else
	// Linked, so the program would not have started without it.
	return true;
#endif
}
