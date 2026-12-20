// Copyright Remne Technologies AB.

#include "BeaconBox/Presence.h"

#include "BeaconBoxSubsystem.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogPresence, Log, All);

namespace
{
	/** Places change often in a close race. Friends do not need each change. */
	constexpr float SecondsBetween = 4;
}

void UPresence::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UPresence::Look), SecondsBetween);
}

void UPresence::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	Super::Deinitialize();
}

bool UPresence::Look(float)
{
	const FString Now = Describe();
	if (Now != Shown)
	{
		Shown = Now;
		UE_LOG(LogPresence, Log, TEXT("Friends see: \"%s\""), *Now);
		if (Now.IsEmpty())
		{
			UBeaconBoxSubsystem::Get()->ClearRichPresence();
		}
		else
		{
			UBeaconBoxSubsystem::Get()->SetRichPresence(Now);
		}
	}
	return true;
}

FString UPresence::Describe() const
{
	const UWorld* World = GetGameInstance()->GetWorld();
	const ARaceState* Race = World != nullptr ? World->GetGameState<ARaceState>() : nullptr;
	const APlayerController* Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	ARunnerState* Me = Player != nullptr ? Player->GetPlayerState<ARunnerState>() : nullptr;
	if (Race == nullptr || Me == nullptr)
	{
		return FString();
	}
	const FString& Course = Courses::Of(*World).Name;
	const TArray<ARunnerState*> Ranking = Race->GetRanking();
	const bool bOnTheWay = Race->GetPhase() == ERacePhase::Racing && !Me->HasFinished();
	if (Ranking.Num() < 2)
	{
		return FString::Printf(TEXT("%s on %s"), bOnTheWay ? TEXT("Racing alone") : TEXT("Getting ready"), *Course);
	}
	const FString Place = FText::Format(INVTEXT("{0}{0}|ordinal(one=st,two=nd,few=rd,other=th)"), Ranking.Find(Me) + 1).ToString();
	if (bOnTheWay)
	{
		return FString::Printf(TEXT("Racing on %s, %s of %d"), *Course, *Place, Ranking.Num());
	}
	if (Me->HasFinished())
	{
		return FString::Printf(TEXT("Finished %s as %s of %d"), *Course, *Place, Ranking.Num());
	}
	return FString::Printf(TEXT("Waiting for a race on %s"), *Course);
}
