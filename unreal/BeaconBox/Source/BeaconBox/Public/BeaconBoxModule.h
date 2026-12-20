// Copyright Remne Technologies AB.

#pragma once

#include "Modules/ModuleInterface.h"

BEACONBOX_API DECLARE_LOG_CATEGORY_EXTERN(LogBeaconBox, Log, All);

/** Loads the BeaconBox library. */
class BEACONBOX_API FBeaconBoxModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Whether the library was found. Without it, no SDK function may be called. */
	static bool IsLibraryLoaded();

private:
	void* Library = nullptr;
};
