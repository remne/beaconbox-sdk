// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "PlayerFeature.generated.h"

/** Something BeaconBox does for the player at this PC. A dedicated server has none of it. */
UCLASS(Abstract)
class SKYLINE_API UPlayerFeature : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
};
