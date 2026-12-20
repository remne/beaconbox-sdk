// Copyright Remne Technologies AB.

#include "BeaconBox/Leaderboard.h"

#include "BeaconBoxSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogLeaderboard, Log, All);

namespace
{
	/** From progression.json. Scores are milliseconds, fewer are better. */
	const FString Board(TEXT("cloudbreak"));
	constexpr double MillisecondsPerSecond = 1000;
	/** BeaconBox sends this many places at once. */
	constexpr int32 PlacesPerPage = 50;
}

void ULeaderboard::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ARunnerState::OnFinished.AddUObject(this, &ULeaderboard::Finished);
}

void ULeaderboard::Deinitialize()
{
	ARunnerState::OnFinished.RemoveAll(this);
	Super::Deinitialize();
}

void ULeaderboard::Finished(ARunnerState& Runner)
{
	const APlayerController* Player = Runner.GetPlayerController();
	if (Player == nullptr || !Player->IsLocalController() || Player->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	const int64 Score = FMath::RoundToInt64(Runner.FinishTime * MillisecondsPerSecond);
	UBeaconBoxSubsystem::Get()->SubmitScore(Board, Score, FBeaconBoxReportDone::CreateLambda([Score](const FBeaconBoxResult& Result, const FBeaconBoxReported&)
	{
		UE_LOG(LogLeaderboard, Log, TEXT("Time of %lld ms: %s"), Score, Result.IsOk() ? TEXT("submitted") : *Result.Message);
	}));
}

void ULeaderboard::Show(EBeaconBoxLeaderboardRange NewRange, int32 NewPage)
{
	Range = NewRange;
	Page = NewPage;
	UBeaconBoxSubsystem::Get()->GetLeaderboard(Board, Range, Page, FBeaconBoxPlacesRead::CreateWeakLambda(this, [this, NewRange, NewPage](const FBeaconBoxResult& Result, const FBeaconBoxPlaces& Found)
	{
		// The player may have asked for something else meanwhile.
		if (NewRange == Range && NewPage == Page)
		{
			Problem = Result.Message;
			Places = Found;
			OnChanged.Broadcast();
		}
	}));
}

bool ULeaderboard::HasNextPage() const
{
	return (Page + 1) * PlacesPerPage < Places.Total;
}
