// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "Presence.generated.h"

/** What friends see in BeaconBox: "Racing on Cloudbreak, 2nd of 6". */
UCLASS()
class SKYLINE_API UPresence : public UPlayerFeature
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** What is shown now. */
	const FString& GetShown() const { return Shown; }

private:
	/** Looks at the race now and then, and tells BeaconBox only what is new. */
	bool Look(float);
	/** Empty in the menu. */
	FString Describe() const;

	FString Shown;
	FTSTicker::FDelegateHandle Ticker;
};
