// Copyright Remne Technologies AB.

#include "BeaconBox/Leaderboard.h"

#include "BeaconBoxSubsystem.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogLeaderboard, Log, All);

namespace
{
	// progression.json has a leaderboard for each course, with its ID as the name. Scores are milliseconds, fewer are better.
	constexpr double MillisecondsPerSecond = 1000;
	/** BeaconBox sends this many places at once. */
	constexpr int32 PlacesPerPage = 50;
}

void ULeaderboard::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Course = &Courses::All()[0];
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
	UBeaconBoxSubsystem::Get()->SubmitScore(Courses::Of(*Runner.GetWorld()).Id, Score, FBeaconBoxReportDone::CreateLambda([Score](const FBeaconBoxResult& Result, const FBeaconBoxReported&)
	{
		UE_LOG(LogLeaderboard, Log, TEXT("Time of %lld ms: %s"), Score, Result.IsOk() ? TEXT("submitted") : *Result.Message);
	}));
}

void ULeaderboard::Show(const FCourse& NewCourse, EBeaconBoxLeaderboardRange NewRange, int32 NewPage)
{
	Course = &NewCourse;
	Range = NewRange;
	Page = NewPage;
	UBeaconBoxSubsystem::Get()->GetLeaderboard(Course->Id, Range, Page, FBeaconBoxPlacesRead::CreateWeakLambda(this, [this, Asked = Course, NewRange, NewPage](const FBeaconBoxResult& Result, const FBeaconBoxPlaces& Found)
	{
		// The player may have asked for something else meanwhile.
		if (Asked == Course && NewRange == Range && NewPage == Page)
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
