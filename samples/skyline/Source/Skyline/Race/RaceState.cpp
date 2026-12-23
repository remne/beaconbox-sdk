// Copyright Remne Technologies AB.

#include "Race/RaceState.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Race/Checkpoint.h"

ARunnerState::FRunnerEvent ARunnerState::OnFell;
ARunnerState::FRunnerEvent ARunnerState::OnFinished;

FLinearColor ARunnerState::GetColor() const
{
	// One for each runner of a full race.
	static const FLinearColor Colors[] = {
		FLinearColor(0.05f, 0.7f, 1), FLinearColor(1, 0.08f, 0.55f), FLinearColor(1, 0.35f, 0.05f), FLinearColor(0.25f, 1, 0.15f),
		FLinearColor(0.45f, 0.15f, 1), FLinearColor(1, 0.8f, 0.1f), FLinearColor(1, 0.05f, 0.05f), FLinearColor(0.8f, 0.9f, 1)
	};
	return Colors[ColorNumber % UE_ARRAY_COUNT(Colors)];
}

void ARunnerState::StartOver()
{
	Checkpoint = 0;
	Falls = 0;
	FinishTime = 0;
}

void ARunnerState::AddFall()
{
	++Falls;
	OnRep_Falls(Falls - 1);
}

void ARunnerState::Finish(float Time)
{
	FinishTime = Time;
	OnRep_FinishTime(0);
}

void ARunnerState::OnRep_Falls(int32 Before)
{
	// Falls count from 0 again in the next race.
	if (Falls > Before)
	{
		OnFell.Broadcast(*this);
	}
}

void ARunnerState::OnRep_FinishTime(float Before)
{
	if (HasFinished() && Before == 0)
	{
		OnFinished.Broadcast(*this);
	}
}

void ARunnerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARunnerState, Checkpoint);
	DOREPLIFETIME(ARunnerState, Falls);
	DOREPLIFETIME(ARunnerState, FinishTime);
	DOREPLIFETIME(ARunnerState, ColorNumber);
	DOREPLIFETIME(ARunnerState, bAdmin);
	DOREPLIFETIME(ARunnerState, SeriesPoints);
	DOREPLIFETIME(ARunnerState, Team);
}

void ARaceState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARaceState, Phase);
	DOREPLIFETIME(ARaceState, PhaseEnd);
	DOREPLIFETIME(ARaceState, StartedAt);
	DOREPLIFETIME(ARaceState, Places);
	DOREPLIFETIME(ARaceState, bPassword);
	DOREPLIFETIME(ARaceState, bHostedByPlayer);
	DOREPLIFETIME(ARaceState, SeriesRace);
	DOREPLIFETIME(ARaceState, SeriesRaces);
	DOREPLIFETIME(ARaceState, TeamPoints);
}

void ARaceState::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<ACheckpoint> Checkpoint(GetWorld()); Checkpoint; ++Checkpoint)
	{
		Checkpoints.Add(*Checkpoint);
	}
	Checkpoints.Sort([](const ACheckpoint& A, const ACheckpoint& B) { return A.Number < B.Number; });
}

double ARaceState::GetRaceTime() const
{
	return StartedAt > 0 ? FMath::Max(0.0, GetServerWorldTimeSeconds() - StartedAt) : 0;
}

double ARaceState::GetCourseTime() const
{
	const double Start = StartedAt > 0 ? StartedAt : PhaseEnd;
	return Start > 0 ? GetServerWorldTimeSeconds() - Start : 0;
}

double ARaceState::GetCourseTime(const UWorld& World)
{
	const ARaceState* Race = World.GetGameState<ARaceState>();
	// In the menu there is no race, and the course moves all the same.
	return Race != nullptr ? Race->GetCourseTime() : World.GetTimeSeconds();
}

void ARaceState::SetPlaces(int32 NewPlaces, bool bNewPassword)
{
	Places = NewPlaces;
	bPassword = bNewPassword;
}

void ARaceState::SetSeries(int32 NewRace, int32 NewRaces, const TArray<int32>& NewTeamPoints)
{
	SeriesRace = NewRace;
	SeriesRaces = NewRaces;
	TeamPoints = NewTeamPoints;
	ForceNetUpdate();
}

void ARaceState::SetPhase(ERacePhase NewPhase, double NewPhaseEnd)
{
	if (NewPhase != ERacePhase::Results)
	{
		StartedAt = NewPhase == ERacePhase::Racing ? GetServerWorldTimeSeconds() : 0;
	}
	Phase = NewPhase;
	PhaseEnd = NewPhaseEnd;
	ForceNetUpdate();
	OnRep_Phase();
}

void ARaceState::OnRep_Phase()
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player != nullptr && Player->IsLocalController())
	{
		Player->ResetIgnoreMoveInput();
		Player->SetIgnoreMoveInput(Phase == ERacePhase::Flyover || Phase == ERacePhase::Countdown);
	}
	OnPhaseChanged.Broadcast(Phase);
}

TArray<ARunnerState*> ARaceState::GetRanking() const
{
	struct FEntry
	{
		ARunnerState* Runner;
		double ToNext;

		bool IsBefore(const FEntry& Other) const
		{
			if (Runner->HasFinished() != Other.Runner->HasFinished())
			{
				return Runner->HasFinished();
			}
			if (Runner->HasFinished())
			{
				return Runner->FinishTime < Other.Runner->FinishTime;
			}
			return Runner->Checkpoint != Other.Runner->Checkpoint ? Runner->Checkpoint > Other.Runner->Checkpoint : ToNext < Other.ToNext;
		}
	};
	TArray<FEntry> Entries;
	for (APlayerState* Player : PlayerArray)
	{
		ARunnerState* Runner = Cast<ARunnerState>(Player);
		if (Runner != nullptr && !Runner->IsInactive())
		{
			const bool bHasNext = Checkpoints.IsValidIndex(Runner->Checkpoint) && Runner->GetPawn() != nullptr;
			Entries.Add({ Runner, bHasNext ? FVector::Dist(Checkpoints[Runner->Checkpoint]->GetActorLocation(), Runner->GetPawn()->GetActorLocation()) : 0 });
		}
	}
	Entries.StableSort([](const FEntry& A, const FEntry& B) { return A.IsBefore(B); });
	TArray<ARunnerState*> Ranking;
	for (const FEntry& Entry : Entries)
	{
		Ranking.Add(Entry.Runner);
	}
	return Ranking;
}
