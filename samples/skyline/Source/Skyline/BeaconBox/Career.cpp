// Copyright Remne Technologies AB.

#include "BeaconBox/Career.h"

#include "BeaconBoxSubsystem.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Race/RaceState.h"
#include "Runner/Runner.h"

DEFINE_LOG_CATEGORY_STATIC(LogCareer, Log, All);

namespace
{
	/** The achievement "in-a-hurry" is for this course and time, in seconds. */
	const FString HurryCourse(TEXT("cloudbreak"));
	constexpr float HurryTime = 70;
	/** The achievement "night-shift" is for a finish on this one. */
	const FString NightCourse(TEXT("nightfall"));
	constexpr double CentimetersPerMeter = 100;
}

void UCareer::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ARunnerState::OnFell.AddUObject(this, &UCareer::Fell);
	ARunnerState::OnFinished.AddUObject(this, &UCareer::Finished);
}

void UCareer::Deinitialize()
{
	ARunnerState::OnFell.RemoveAll(this);
	ARunnerState::OnFinished.RemoveAll(this);
	Super::Deinitialize();
}

void UCareer::Fell(ARunnerState& Runner)
{
	if (IsMe(Runner))
	{
		// One thing at a time, as it happens.
		UBeaconBoxSubsystem::Get()->ReportStat(TEXT("falls"), 1, FBeaconBoxReportDone::CreateStatic(&UCareer::Reported));
	}
}

void UCareer::Finished(ARunnerState& Runner)
{
	if (!IsMe(Runner))
	{
		return;
	}
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();

	// Several things at once. "first-finish" and "marathon" unlock by themselves, because they have a stat as their goal.
	FBeaconBoxReport Report;
	Report.Stats.Add(TEXT("races"), 1);
	if (ARunner* Robot = Runner.GetPawn<ARunner>())
	{
		Report.Stats.Add(TEXT("distance"), FMath::RoundToDouble(Robot->TakeDistance() / CentimetersPerMeter));
	}
	const FString& Course = Courses::Of(*Runner.GetWorld()).Id;
	if (Course == HurryCourse && Runner.FinishTime < HurryTime)
	{
		Report.Unlock.Add(TEXT("in-a-hurry"));
	}
	if (Course == NightCourse)
	{
		Report.Unlock.Add(TEXT("night-shift"));
	}
	BeaconBox->ReportProgress(Report, FBeaconBoxReportDone::CreateStatic(&UCareer::Reported));

	if (Runner.Falls == 0)
	{
		BeaconBox->UnlockAchievement(TEXT("clean-run"), FBeaconBoxReportDone::CreateStatic(&UCareer::Reported));
	}
}

void UCareer::Refresh()
{
	UBeaconBoxSubsystem::Get()->GetProgress(FBeaconBoxProgressRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const FBeaconBoxProgress& Found)
	{
		Problem = Result.Message;
		Progress = Found;
		OnChanged.Broadcast();
	}));
}

bool UCareer::IsMe(const ARunnerState& Runner) const
{
	const APlayerController* Player = Runner.GetPlayerController();
	return Player != nullptr && Player->IsLocalController() && Player->GetGameInstance() == GetGameInstance();
}

void UCareer::Reported(const FBeaconBoxResult& Result, const FBeaconBoxReported& Answer)
{
	UE_CLOG(!Result.IsOk(), LogCareer, Log, TEXT("Not reported: %s"), *Result.Message);
	UE_CLOG(Answer.bQueued, LogCareer, Log, TEXT("BeaconBox is out of reach and gets the report later."));
	for (const FString& Name : Answer.Unlocked)
	{
		UE_LOG(LogCareer, Log, TEXT("Unlocked: %s"), *Name);
	}
	for (const TPair<FString, double>& Stat : Answer.Stats)
	{
		UE_LOG(LogCareer, Log, TEXT("%s is now %.0f"), *Stat.Key, Stat.Value);
	}
	for (const TPair<FString, FString>& Item : Answer.Refused)
	{
		UE_LOG(LogCareer, Warning, TEXT("%s was refused: %s"), *Item.Key, *Item.Value);
	}
}
