// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/PlayerController.h"
#include "RacePlayer.generated.h"

/** A player, with the camera of the race. */
UCLASS()
class SKYLINE_API ARacePlayer : public APlayerController
{
	GENERATED_BODY()

public:
	ARacePlayer();
};
