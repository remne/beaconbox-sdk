// Copyright Remne Technologies AB.

#include "Course/CoursePath.h"

#include "Algo/BinarySearch.h"
#include "Course/CoursePieces.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"

namespace
{
	/** A point is the middle of this much of the course in both directions, in cm. */
	constexpr double SmoothReach = 5000;
	constexpr int32 SmoothSteps = 8;
}

bool FCoursePath::Find(UWorld& World)
{
	Points.Reset();
	Distances.Reset();
	const TActorIterator<APlayerStart> Start(&World);
	if (!Start)
	{
		return false;
	}
	TArray<const ACoursePiece*> Pieces;
	for (TActorIterator<ACoursePiece> Piece(&World); Piece; ++Piece)
	{
		if (!Piece->bBesideTheWay)
		{
			Pieces.Add(*Piece);
		}
	}
	// Each piece begins near the end of the one before.
	FVector End = Start->GetActorLocation();
	while (Pieces.Num() > 0)
	{
		int32 Next = 0;
		for (int32 Index = 1; Index < Pieces.Num(); ++Index)
		{
			if (FVector::DistSquared(Pieces[Index]->GetActorLocation(), End) < FVector::DistSquared(Pieces[Next]->GetActorLocation(), End))
			{
				Next = Index;
			}
		}
		const ACoursePiece* Piece = Pieces[Next];
		Pieces.RemoveAtSwap(Next);
		End = Piece->GetActorLocation() + Piece->GetActorForwardVector() * Piece->Length;
		for (const FVector& Point : { Piece->GetActorLocation(), End })
		{
			Distances.Add(Points.Num() > 0 ? Distances.Last() + FVector::Dist(Points.Last(), Point) : 0);
			Points.Add(Point);
		}
	}
	return Points.Num() > 1;
}

FVector FCoursePath::CornerAt(double Distance) const
{
	const int32 Next = FMath::Clamp(Algo::LowerBound(Distances, Distance), 1, Points.Num() - 1);
	const double Share = FMath::GetRangePct(Distances[Next - 1], Distances[Next], Distance);
	return FMath::Lerp(Points[Next - 1], Points[Next], FMath::Clamp(Share, 0.0, 1.0));
}

FVector FCoursePath::At(double Distance) const
{
	FVector Sum = FVector::ZeroVector;
	for (int32 Step = -SmoothSteps; Step <= SmoothSteps; ++Step)
	{
		Sum += CornerAt(Distance + SmoothReach * Step / SmoothSteps);
	}
	return Sum / (2 * SmoothSteps + 1);
}
