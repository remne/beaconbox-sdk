// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "RaceState.generated.h"

class ACheckpoint;

UENUM()
enum class ERacePhase : uint8
{
	/** Runners arrive and may look around. */
	Gathering,
	/** The camera shows the course. */
	Flyover,
	/** Everybody waits on the start. */
	Countdown,
	Racing,
	/** Results, until the next race. */
	Results
};

/** How far a runner is. */
UCLASS()
class SKYLINE_API ARunnerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** The last checkpoint passed; 0 is the start. */
	UPROPERTY(Replicated)
	int32 Checkpoint = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Falls)
	int32 Falls = 0;

	/** Race time in seconds, or 0 while the runner is on the way. */
	UPROPERTY(ReplicatedUsing = OnRep_FinishTime)
	float FinishTime = 0;

	/** Which of the colors the runner has; no two have the same. */
	UPROPERTY(Replicated)
	int32 ColorNumber = 0;

	/** May kick runners and change the course: see the server's -Admins=, or the host. */
	UPROPERTY(Replicated)
	bool bAdmin = false;

	/** In a series: the points of the races so far. */
	UPROPERTY(Replicated)
	int32 SeriesPoints = 0;

	/** In a series with teams: 0 or 1, otherwise -1. */
	UPROPERTY(Replicated)
	int32 Team = -1;

	FLinearColor GetColor() const;
	bool HasFinished() const { return FinishTime > 0; }
	/** Server only. */
	void StartOver();
	void AddFall();
	void Finish(float Time);

	DECLARE_MULTICAST_DELEGATE_OneParam(FRunnerEvent, ARunnerState&);
	/** For any runner in any world, on the server and on every client. */
	static FRunnerEvent OnFell;
	static FRunnerEvent OnFinished;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Falls(int32 Before);
	UFUNCTION()
	void OnRep_FinishTime(float Before);
};

/** The race as every player sees it. */
UCLASS()
class SKYLINE_API ARaceState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ERacePhase GetPhase() const { return Phase; }
	/** Server time at which the phase ends, or 0 for no end. */
	double GetPhaseEnd() const { return PhaseEnd; }
	/** Seconds since the start, 0 before it. */
	double GetRaceTime() const;
	/**
	 * What everything that moves on a course goes by: the race time, and before the start the time until then, below 0.
	 * So a course is the same in each race, for each player and for a ghost.
	 */
	double GetCourseTime() const;
	static double GetCourseTime(const UWorld& World);

	/** Server only. */
	void SetPhase(ERacePhase NewPhase, double NewPhaseEnd);
	/** The phase ends at this time at the latest. Server only. */
	void LimitPhase(double End) { PhaseEnd = End; }

	/** Most runners on this server, and whether it has a password; alone there is one place. Server only. */
	void SetPlaces(int32 NewPlaces, bool bNewPassword);
	/** A player's game is the server, and the player races in it. */
	void SetHostedByPlayer(bool bValue) { bHostedByPlayer = bValue; }
	bool IsHostedByPlayer() const { return bHostedByPlayer; }
	/** A race is on, which nobody can join: Match in progress. */
	bool IsInMatch() const { return Phase == ERacePhase::Countdown || Phase == ERacePhase::Racing; }
	int32 GetPlaces() const { return Places; }
	bool HasPassword() const { return bPassword; }

	/** A lobby's series of races: which race this is, from 1, of how many. Server only. */
	void SetSeries(int32 NewRace, int32 NewRaces, const TArray<int32>& NewTeamPoints);
	/** 0 outside a series. */
	int32 GetSeriesRaces() const { return SeriesRaces; }
	int32 GetSeriesRace() const { return SeriesRace; }
	/** In a series with teams: the points of each team. */
	const TArray<int32>& GetTeamPoints() const { return TeamPoints; }

	/** The gates in their order. */
	const TArray<TObjectPtr<ACheckpoint>>& GetCheckpoints() const { return Checkpoints; }
	/** The runners, the leader first. */
	TArray<ARunnerState*> GetRanking() const;

	DECLARE_EVENT_OneParam(ARaceState, FPhaseChanged, ERacePhase);
	/** On the server and on every client. */
	FPhaseChanged OnPhaseChanged;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Phase();

	UPROPERTY(ReplicatedUsing = OnRep_Phase)
	ERacePhase Phase = ERacePhase::Gathering;
	UPROPERTY(Replicated)
	double PhaseEnd = 0;
	UPROPERTY(Replicated)
	double StartedAt = 0;
	UPROPERTY(Replicated)
	int32 Places = 1;
	UPROPERTY(Replicated)
	bool bPassword = false;
	UPROPERTY(Replicated)
	bool bHostedByPlayer = false;
	UPROPERTY(Replicated)
	int32 SeriesRace = 0;
	UPROPERTY(Replicated)
	int32 SeriesRaces = 0;
	UPROPERTY(Replicated)
	TArray<int32> TeamPoints;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ACheckpoint>> Checkpoints;
};
