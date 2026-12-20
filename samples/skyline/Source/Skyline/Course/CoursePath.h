// Copyright Remne Technologies AB.

#pragma once

#include "CoreMinimal.h"

/** The way along the pieces of a course, for cameras that fly over it. */
class FCoursePath
{
public:
	/** Finds the way from the start. False without a course. */
	bool Find(UWorld& World);

	/** In cm. */
	double GetLength() const { return Distances.IsEmpty() ? 0 : Distances.Last(); }
	/** A point this far along, without the corners of the course. */
	FVector At(double Distance) const;

private:
	FVector CornerAt(double Distance) const;

	TArray<FVector> Points;
	/** How far along each point is. */
	TArray<double> Distances;
};
