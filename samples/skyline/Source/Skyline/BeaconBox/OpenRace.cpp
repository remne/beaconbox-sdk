// Copyright Remne Technologies AB.

#include "BeaconBox/OpenRace.h"

#include "BeaconBox/Joining.h"
#include "BeaconBoxSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogOpenRace, Log, All);

void UOpenRace::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UOpenRace::Look), 1);
}

void UOpenRace::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	Super::Deinitialize();
}

void UOpenRace::SetFriendsJoin(bool bValue)
{
	bFriendsJoin = bValue;
	Look(0);
}

bool UOpenRace::Look(float)
{
	const UWorld* World = GetGameInstance()->GetWorld();
	const ARaceState* Race = World != nullptr && World->GetNetMode() == NM_Client ? World->GetGameState<ARaceState>() : nullptr;
	const int32 Runners = Race != nullptr ? Race->GetRanking().Num() : 0;
	const bool bOpen = bFriendsJoin && Runners > 0 && Runners < Race->GetPlaces();
	const FString Server = GetGameInstance()->GetSubsystem<UJoining>()->GetConnect();
	const FString Now = bOpen ? FString::Printf(TEXT("%s %d/%d"), *Server, Runners, Race->GetPlaces()) : FString();
	if (Now != Shown)
	{
		Shown = Now;
		UE_LOG(LogOpenRace, Log, TEXT("Friends can join: %s"), bOpen ? *Now : TEXT("no"));
		if (bOpen)
		{
			UBeaconBoxSubsystem::Get()->SetJoinable(Server, Runners, Race->GetPlaces(), Race->HasPassword());
		}
		else
		{
			UBeaconBoxSubsystem::Get()->ClearJoinable();
		}
	}
	return true;
}
