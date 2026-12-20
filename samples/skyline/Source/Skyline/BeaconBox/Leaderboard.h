// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "BeaconBoxTypes.h"
#include "Leaderboard.generated.h"

class ARunnerState;

/** The best times on the course. */
UCLASS()
class SKYLINE_API ULeaderboard : public UPlayerFeature
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Asks for the best, for the players around the own place, or for friends. */
	void Show(EBeaconBoxLeaderboardRange NewRange, int32 NewPage = 0);

	EBeaconBoxLeaderboardRange GetRange() const { return Range; }
	int32 GetPage() const { return Page; }
	bool HasNextPage() const;
	const FBeaconBoxPlaces& GetPlaces() const { return Places; }
	/** Why there is nothing to show, or empty. */
	const FString& GetProblem() const { return Problem; }

	FSimpleMulticastDelegate OnChanged;

private:
	/** Submits the time. BeaconBox keeps the best one. */
	void Finished(ARunnerState& Runner);

	EBeaconBoxLeaderboardRange Range = EBeaconBoxLeaderboardRange::Top;
	int32 Page = 0;
	FBeaconBoxPlaces Places;
	FString Problem;
};
