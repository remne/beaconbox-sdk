// Copyright Remne Technologies AB.

#include "Race/GhostRace.h"

#include "BeaconBox/GhostSaves.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Race/RaceState.h"
#include "Runner/Robot.h"
#include "Runner/Runner.h"

namespace
{
	const FLinearColor RivalColor(0.1f, 0.2f, 1);
	/** The rival shows itself this far from the player's robot, in cm. Closer it would only be in the way. */
	constexpr double ShownFrom = 120;
}

bool UGhostRace::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer) && !IsRunningDedicatedServer();
}

bool UGhostRace::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UGhostRace::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGhostRace, STATGROUP_Tickables);
}

void UGhostRace::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const ARaceState* Race = GetWorld()->GetGameState<ARaceState>();
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const ARunner* Runner = Player != nullptr && Player->IsLocalController() ? Player->GetPawn<ARunner>() : nullptr;
	const ARunnerState* Me = Runner != nullptr ? Runner->GetPlayerState<ARunnerState>() : nullptr;
	if (Race == nullptr || Me == nullptr || Race->GetPhase() != ERacePhase::Racing)
	{
		if (Race != nullptr && Race->GetPhase() == ERacePhase::Countdown)
		{
			Recording = FGhost();
		}
		HideRival();
		return;
	}
	if (!Me->HasFinished())
	{
		Record(*Runner, Race->GetRaceTime());
	}
	if (GetWorld()->GetNetMode() == NM_Standalone)
	{
		ShowRival(*Race, DeltaTime);
	}
}

void UGhostRace::Record(const ARunner& Runner, double Time)
{
	const FRobotPose Pose = Runner.GetRobot().GetPose();
	while (Recording.Moments.Num() * FGhost::Step <= Time)
	{
		Recording.Moments.Add({ FVector3f(Pose.Location), FRotator3f(Pose.Rotation.Rotator()) });
	}
}

void UGhostRace::ShowRival(const ARaceState& Race, float DeltaTime)
{
	const FGhost* Ghost = GetWorld()->GetGameInstance()->GetSubsystem<UGhostSaves>()->GetRival();
	if (Ghost == nullptr || Race.GetRaceTime() > Ghost->FinishTime)
	{
		HideRival();
		return;
	}
	const FTransform Place = Ghost->At(Race.GetRaceTime());
	if (Rival == nullptr)
	{
		Rival = GetWorld()->SpawnActor<ARobotDouble>();
		if (Rival == nullptr)
		{
			return;
		}
		Rival->GetRobot().MakeGhost(RivalColor);
		Rival->SetActorLocation(Place.GetLocation());
	}
	const double Way = FVector::Dist2D(Rival->GetActorLocation(), Place.GetLocation());
	RivalWheel = FMath::Fmod(RivalWheel + static_cast<float>(Way) / URobot::Radius, UE_TWO_PI);
	Rival->GetRobot().SetPose({ Place.GetLocation(), Place.GetRotation(), FQuat(FVector::YAxisVector, RivalWheel), FQuat::Identity });

	const APawn* Mine = GetWorld()->GetFirstPlayerController()->GetPawn();
	Rival->SetActorHiddenInGame(Mine != nullptr && FVector::Dist(Mine->GetActorLocation(), Place.GetLocation()) < ShownFrom);
}

void UGhostRace::HideRival()
{
	if (Rival != nullptr)
	{
		Rival->Destroy();
		Rival = nullptr;
	}
}
