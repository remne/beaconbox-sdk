// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "RaceSeries.generated.h"

/**
 * A series of races that a lobby starts on the owner's PC: three to five
 * races in a row, with points for each place, alone or in two teams. It
 * lives in the host's game instance, so the points outlast the travel from
 * one course to the next. Runners are known by their BeaconBox user ID.
 */
UCLASS()
class SKYLINE_API URaceSeries : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 TeamCount = 2;

	/** Points for a finish in this place, from 0; nothing after the eighth. */
	static int32 PointsFor(int32 Place);
	/** BLUE and GOLD. */
	static FString TeamName(int32 Team);

	/** Starts a series: the lobby's teams by user ID, or none. */
	void Start(int32 InRaces, bool bInTeams, const TMap<FString, int32>& InTeams);
	void Stop();

	bool IsOn() const { return Races > 0; }
	int32 GetRaces() const { return Races; }
	/** Races that have ended. */
	int32 GetDone() const { return Done; }
	bool IsOver() const { return IsOn() && Done >= Races; }
	bool HasTeams() const { return bTeams; }
	/** The lobby's team for this runner, or -1 for a newcomer. */
	int32 ChosenTeam(const FString& UserId) const;
	int32 PointsOf(const FString& UserId) const;
	const TArray<int32>& GetTeamPoints() const { return TeamPoints; }

	/** A race ended: these runners, in the order they finished, get points. */
	void Score(const TArray<TPair<FString, int32>>& FinishersAndTeams);

private:
	int32 Races = 0;
	int32 Done = 0;
	bool bTeams = false;
	TMap<FString, int32> Teams;
	TMap<FString, int32> Points;
	TArray<int32> TeamPoints;
};
