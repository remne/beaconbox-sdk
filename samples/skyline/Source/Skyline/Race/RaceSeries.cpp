// Copyright Remne Technologies AB.

#include "Race/RaceSeries.h"

namespace
{
	/** For the first to the eighth. */
	constexpr int32 PlacePoints[] = { 10, 8, 6, 5, 4, 3, 2, 1 };
}

int32 URaceSeries::PointsFor(int32 Place)
{
	return Place >= 0 && Place < UE_ARRAY_COUNT(PlacePoints) ? PlacePoints[Place] : 0;
}

FString URaceSeries::TeamName(int32 Team)
{
	return Team == 0 ? TEXT("BLUE") : TEXT("GOLD");
}

void URaceSeries::Start(int32 InRaces, bool bInTeams, const TMap<FString, int32>& InTeams)
{
	Races = InRaces;
	Done = 0;
	bTeams = bInTeams;
	Teams = InTeams;
	Points.Reset();
	TeamPoints.Init(0, TeamCount);
}

void URaceSeries::Stop()
{
	Races = 0;
	Done = 0;
	Teams.Reset();
	Points.Reset();
	TeamPoints.Reset();
}

int32 URaceSeries::ChosenTeam(const FString& UserId) const
{
	const int32* Team = Teams.Find(UserId);
	return Team != nullptr ? *Team : -1;
}

int32 URaceSeries::PointsOf(const FString& UserId) const
{
	const int32* Found = Points.Find(UserId);
	return Found != nullptr ? *Found : 0;
}

void URaceSeries::Score(const TArray<TPair<FString, int32>>& FinishersAndTeams)
{
	for (int32 Place = 0; Place < FinishersAndTeams.Num(); ++Place)
	{
		const auto& [UserId, Team] = FinishersAndTeams[Place];
		Points.FindOrAdd(UserId) += PointsFor(Place);
		if (bTeams && TeamPoints.IsValidIndex(Team))
		{
			TeamPoints[Team] += PointsFor(Place);
		}
	}
	++Done;
}
