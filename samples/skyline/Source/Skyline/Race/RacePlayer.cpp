// Copyright Remne Technologies AB.

#include "Race/RacePlayer.h"

#include "Race/RaceCamera.h"

ARacePlayer::ARacePlayer()
{
	PlayerCameraManagerClass = ARaceCamera::StaticClass();
}
