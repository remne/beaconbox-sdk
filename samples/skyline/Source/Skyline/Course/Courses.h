// Copyright Remne Technologies AB.

#pragma once

#include "CoreMinimal.h"

class UWorld;

/** A course that can be chosen. */
struct FCourse
{
	/** Names its leaderboard in progression.json and the folder of its ghosts. */
	FString Id;
	/** Also the name of its level. */
	FString Name;
	FText About;
	FName Map;
	/** The name of its music in /Game/Sounds. */
	FString Music;
};

namespace Courses
{
	/** The easiest first. */
	const TArray<FCourse>& All();
	/** The one that is loaded. */
	const FCourse& Of(const UWorld& World);
}
