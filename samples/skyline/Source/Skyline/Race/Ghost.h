// Copyright Remne Technologies AB.

#pragma once

#include "CoreMinimal.h"

/** A recorded run: where the robot was, many times a second. */
struct FGhost
{
	struct FMoment
	{
		FVector3f Location;
		FRotator3f Rotation;
	};

	/** Seconds between two moments. */
	static constexpr double Step = 0.05;

	/** Of the whole run, in seconds. */
	float FinishTime = 0;
	TArray<FMoment> Moments;

	/** Where the robot is at this time of the race. The ghost needs a moment for that. */
	FTransform At(double Time) const;

	/** As a small file, about 30 kB for a run. */
	TArray<uint8> ToFile() const;
	/** False if this is no ghost, or one of another version. */
	bool FromFile(const TArray<uint8>& File);
};
