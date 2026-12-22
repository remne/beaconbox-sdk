// Copyright Remne Technologies AB.

#include "Race/RaceMode.h"

#include "BeaconBox/RaceServer.h"
#include "Course/Courses.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Race/Checkpoint.h"
#include "Race/RaceHud.h"
#include "Race/RacePlayer.h"
#include "Race/RaceState.h"
#include "Runner/Runner.h"

ARaceMode::ARaceMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ARunner::StaticClass();
	GameStateClass = ARaceState::StaticClass();
	PlayerStateClass = ARunnerState::StaticClass();
	HUDClass = ARaceHud::StaticClass();
	PlayerControllerClass = ARacePlayer::StaticClass();
#if !UE_BUILD_SHIPPING
	// For tests on one's own PC, with a server that has no key.
	bAllowWithoutTicket = FParse::Param(FCommandLine::Get(), TEXT("AllowWithoutTicket"));
#endif
	// A dedicated server without a key, outside the server list.
	bRunWithoutKey = FParse::Param(FCommandLine::Get(), TEXT("Unlisted"));
	// A LAN party without the internet still races: runners from the local
	// network come in unverified, and their wins are not reported.
	bAllowUnverifiedLan = true;
}

ARaceState& ARaceMode::Race() const
{
	return *GetGameState<ARaceState>();
}

void ARaceMode::PrepareServerInfo(FBeaconBoxServerInfo& Info)
{
	URaceServer::Describe(Info);
	Race().SetPlaces(Info.MaxPlayers, !Info.Password.IsEmpty());
	Race().SetHostedByPlayer(GetNetMode() == NM_ListenServer);
}

void ARaceMode::PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete)
{
	if (Race().IsInMatch())
	{
		OnComplete.ExecuteIfBound(TEXT("A race is on. Join when it ends."));
		return;
	}
	Super::PreLoginAsync(Options, Address, UniqueId, OnComplete);
}

void ARaceMode::Kick(ARunnerState& Runner)
{
	APlayerController* Player = Cast<APlayerController>(Runner.GetOwningController());
	if (Player != nullptr && !Player->IsLocalController() && GameSession != nullptr)
	{
		GameSession->KickPlayer(Player, NSLOCTEXT("Skyline", "Kicked", "An admin sent you away."));
	}
}

void ARaceMode::NextCourse()
{
	const TArray<FCourse>& All = Courses::All();
	const int32 Here = All.IndexOfByPredicate([this](const FCourse& Course) { return &Course == &Courses::Of(*GetWorld()); });
	const FCourse& Next = All[(Here + 1) % All.Num()];
	const TCHAR* Listen = GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT("");
	GetWorld()->ServerTravel(FString::Printf(TEXT("%s?game=Race%s"), *Next.Map.ToString(), Listen));
}

void ARaceMode::PostLogin(APlayerController* Player)
{
	if (ARunnerState* State = Player->GetPlayerState<ARunnerState>())
	{
		// The first color that nobody has.
		const TArray<ARunnerState*> Runners = Race().GetRanking();
		int32 Number = 0;
		while (Runners.ContainsByPredicate([State, Number](const ARunnerState* Other) { return Other != State && Other->ColorNumber == Number; }))
		{
			++Number;
		}
		State->ColorNumber = Number;
		State->bAdmin = URaceServer::IsAdmin(Player);
	}
	Super::PostLogin(Player);
}

void ARaceMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	BringBackTheFallen();
	ARaceState& State = Race();
	const double Now = State.GetServerWorldTimeSeconds();
	const bool bOver = State.GetPhaseEnd() > 0 && Now >= State.GetPhaseEnd();
	if (GetNumPlayers() == 0)
	{
		if (State.GetPhase() != ERacePhase::Gathering || State.GetPhaseEnd() > 0)
		{
			State.SetPhase(ERacePhase::Gathering, 0);
		}
		return;
	}
	switch (State.GetPhase())
	{
	case ERacePhase::Gathering:
		if (bOver || GetNetMode() == NM_Standalone)
		{
			State.SetPhase(ERacePhase::Flyover, Now + FlyoverSeconds);
		}
		else if (State.GetPhaseEnd() == 0)
		{
			State.LimitPhase(Now + GatherSeconds);
		}
		break;
	case ERacePhase::Flyover:
		if (bOver)
		{
			StartCountdown();
		}
		break;
	case ERacePhase::Countdown:
		if (bOver)
		{
			State.SetPhase(ERacePhase::Racing, 0);
		}
		break;
	case ERacePhase::Racing:
		if (bOver || EverybodyFinished())
		{
			State.SetPhase(ERacePhase::Results, Now + ResultSeconds);
		}
		break;
	case ERacePhase::Results:
		if (bOver)
		{
			StartCountdown();
		}
		break;
	}
}

void ARaceMode::SkipFlyover()
{
	if (GetNetMode() == NM_Standalone && Race().GetPhase() == ERacePhase::Flyover)
	{
		StartCountdown();
	}
}

void ARaceMode::StartCountdown()
{
	for (FConstPlayerControllerIterator Player = GetWorld()->GetPlayerControllerIterator(); Player; ++Player)
	{
		if (Player->IsValid())
		{
			PlaceAtStart(**Player);
		}
	}
	Race().SetPhase(ERacePhase::Countdown, Race().GetServerWorldTimeSeconds() + CountdownSeconds);
}

void ARaceMode::PlaceAtStart(AController& Player)
{
	if (ARunnerState* State = Player.GetPlayerState<ARunnerState>())
	{
		State->StartOver();
	}
	const AActor* Start = FindPlayerStart(&Player);
	ARunner* Runner = Player.GetPawn<ARunner>();
	if (Runner != nullptr && Start != nullptr)
	{
		Runner->PlaceAt(Start->GetActorTransform());
	}
}

void ARaceMode::RunnerPassed(ARunner& Runner, const ACheckpoint& Checkpoint)
{
	ARunnerState* State = Runner.GetPlayerState<ARunnerState>();
	// One after the other: no shortcuts.
	if (State == nullptr || Race().GetPhase() != ERacePhase::Racing || State->HasFinished() || Checkpoint.Number != State->Checkpoint + 1)
	{
		return;
	}
	State->Checkpoint = Checkpoint.Number;
	if (State->Checkpoint == Race().GetCheckpoints().Num())
	{
		State->Finish(Race().GetRaceTime());
		if (Race().GetPhaseEnd() == 0)
		{
			Race().LimitPhase(Race().GetServerWorldTimeSeconds() + LastChanceSeconds);
		}
	}
}

void ARaceMode::BringBackTheFallen()
{
	const TArray<TObjectPtr<ACheckpoint>>& Checkpoints = Race().GetCheckpoints();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		ARunner* Runner = Player != nullptr ? Player->GetPawn<ARunner>() : nullptr;
		ARunnerState* State = Player != nullptr ? Player->GetPlayerState<ARunnerState>() : nullptr;
		if (Runner == nullptr || State == nullptr)
		{
			continue;
		}
		const AActor* Back = nullptr;
		if (Checkpoints.IsValidIndex(State->Checkpoint - 1))
		{
			Back = Checkpoints[State->Checkpoint - 1];
		}
		else
		{
			Back = FindPlayerStart(Player);
		}
		if (Back != nullptr && Runner->GetActorLocation().Z < Back->GetActorLocation().Z - FallDepth)
		{
			if (Race().GetPhase() == ERacePhase::Racing && !State->HasFinished())
			{
				State->AddFall();
			}
			Runner->PlaceAt(Back->GetActorTransform());
		}
	}
}

bool ARaceMode::EverybodyFinished() const
{
	return !Race().GetRanking().ContainsByPredicate([](const ARunnerState* Runner) { return !Runner->HasFinished(); });
}
