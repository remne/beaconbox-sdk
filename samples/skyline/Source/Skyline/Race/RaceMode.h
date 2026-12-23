// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxGameMode.h"
#include "RaceMode.generated.h"

class ACheckpoint;
class ARaceState;
class ARunner;
class ARunnerState;

/**
 * The rules of the race. They run on the server, or in the game of somebody
 * who plays alone. ABeaconBoxGameMode puts a dedicated server into the server
 * list and lets in only players with a ticket.
 */
UCLASS(Config = Game)
class SKYLINE_API ARaceMode : public ABeaconBoxGameMode
{
	GENERATED_BODY()

public:
	ARaceMode();

	/** Time to gather once the first runner is here. Alone there is no wait. */
	UPROPERTY(Config, EditAnywhere, Category = "Race", meta = (Units = "s"))
	float GatherSeconds = 20;
	UPROPERTY(Config, EditAnywhere, Category = "Race", meta = (Units = "s"))
	float CountdownSeconds = 3;
	/** The flight over the course before the first race. */
	UPROPERTY(Config, EditAnywhere, Category = "Race", meta = (Units = "s"))
	float FlyoverSeconds = 14;
	/** The others have this long once the first has finished. */
	UPROPERTY(Config, EditAnywhere, Category = "Race", meta = (Units = "s"))
	float LastChanceSeconds = 40;
	UPROPERTY(Config, EditAnywhere, Category = "Race", meta = (Units = "s"))
	float ResultSeconds = 20;
	/** A runner this far below the last checkpoint has fallen. */
	UPROPERTY(Config, EditAnywhere, Category = "Race", meta = (Units = "cm"))
	float FallDepth = 2500;

	/** Goes on to the countdown, for somebody who plays alone. */
	void SkipFlyover();
	/** For admins: sends a runner away. */
	void Kick(ARunnerState& Runner);
	/** For admins: everybody goes on to the next course. */
	void NextCourse();
	void RunnerPassed(ARunner& Runner, const ACheckpoint& Checkpoint);

	virtual void PrepareServerInfo(FBeaconBoxServerInfo& Info) override;
	/** Nobody comes in during a race. */
	virtual void PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete) override;
	virtual void PostLogin(APlayerController* Player) override;
	virtual void InitGameState() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	/** A lobby's series of races on this PC, or null. */
	class URaceSeries* Series() const;
	/** Points for the race that ended. */
	void ScoreRace();
	/** After the last race of a series everyone goes back to the lobby. */
	void FinishSeries();
	/** In a series: the runner's team and the points so far. */
	void JoinSeries(APlayerController& Player, ARunnerState& State);
	/** The series travels on: nothing more happens on this course. */
	bool bLeaving = false;
	void StartCountdown();
	void BringBackTheFallen();
	void PlaceAtStart(AController& Player);
	bool EverybodyFinished() const;
	ARaceState& Race() const;
};
