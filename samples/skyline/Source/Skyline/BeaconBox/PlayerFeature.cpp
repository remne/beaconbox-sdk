// Copyright Remne Technologies AB.

#include "BeaconBox/PlayerFeature.h"

#include "Engine/GameInstance.h"

bool UPlayerFeature::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer) && !CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance();
}
