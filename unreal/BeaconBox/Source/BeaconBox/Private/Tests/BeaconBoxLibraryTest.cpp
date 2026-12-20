// Copyright Remne Technologies AB.

#include "BeaconBoxModule.h"
#include "Misc/AutomationTest.h"

#include "beaconbox_sdk.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxLibraryTest, "BeaconBox.Library.ChecksTheVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FBeaconBoxLibraryTest::RunTest(const FString&)
{
	if (!TestTrue(TEXT("The library is loaded"), FBeaconBoxModule::IsLibraryLoaded()))
	{
		return false;
	}
	TestEqual(TEXT("Another version is refused"), bb_init(BB_ABI_VERSION + 1), static_cast<int32>(BB_ERROR_WRONG_ABI));
	return true;
}

#endif
