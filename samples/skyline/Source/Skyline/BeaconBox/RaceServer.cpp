// Copyright Remne Technologies AB.

#include "BeaconBox/RaceServer.h"

#include "BeaconBoxServer.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogRaceServer, Log, All);

namespace
{
	/** Colors for eight runners. */
	constexpr int32 MostRunners = 8;
	/** Tags that the server list can be filtered by. */
	const FString RacingTag(TEXT("racing"));
	const FString WaitingTag(TEXT("waiting"));
}

void URaceServer::Describe(FBeaconBoxServerInfo& Info)
{
	Info.Name = TEXT("Skyline server");
	Info.Region = TEXT("eu-north");
	Info.Mode = TEXT("Race");
	Info.Tags = { WaitingTag };
	Info.MaxPlayers = MostRunners;
	const TCHAR* Line = FCommandLine::Get();
	FParse::Value(Line, TEXT("ServerName="), Info.Name);
	FParse::Value(Line, TEXT("Region="), Info.Region);
	FParse::Value(Line, TEXT("MaxPlayers="), Info.MaxPlayers);
	Info.MaxPlayers = FMath::Clamp(Info.MaxPlayers, 1, MostRunners);
	Info.Password = FPlatformMisc::GetEnvironmentVariable(TEXT("SKYLINE_SERVER_PASSWORD"));
}

void URaceServer::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	ARaceState* Race = World.GetGameState<ARaceState>();
	if (World.GetNetMode() != NM_DedicatedServer || Race == nullptr)
	{
		return;
	}
	Race->OnPhaseChanged.AddUObject(this, &URaceServer::PhaseChanged);

	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	Server->OnRegistered.AddDynamic(this, &URaceServer::Registered);
	Server->OnOutOfReach.AddDynamic(this, &URaceServer::OutOfReach);
	Server->OnRefused.AddDynamic(this, &URaceServer::Refused);
	Server->OnClosed.AddDynamic(this, &URaceServer::Closed);
}

void URaceServer::Deinitialize()
{
	if (UBeaconBoxServer* Server = UBeaconBoxServer::Get())
	{
		Server->OnRegistered.RemoveAll(this);
		Server->OnOutOfReach.RemoveAll(this);
		Server->OnRefused.RemoveAll(this);
		Server->OnClosed.RemoveAll(this);
	}
	Super::Deinitialize();
}

void URaceServer::PhaseChanged(ERacePhase Phase)
{
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	if (!Server->IsRunning())
	{
		return;
	}
	FBeaconBoxServerInfo Info = Server->GetInfo();
	const TArray<FString> Tags = { Phase == ERacePhase::Racing ? RacingTag : WaitingTag };
	if (Info.Tags != Tags)
	{
		Info.Tags = Tags;
		Server->Update(Info);
	}
}

void URaceServer::Registered(const FString& ServerId)
{
	UE_LOG(LogRaceServer, Display, TEXT("In the server list as %s."), *ServerId);
}

void URaceServer::OutOfReach(const FString& Message)
{
	UE_LOG(LogRaceServer, Warning, TEXT("BeaconBox is out of reach, the race goes on: %s"), *Message);
}

void URaceServer::Refused(const FString& Message)
{
	UE_LOG(LogRaceServer, Error, TEXT("BeaconBox does not list the server: %s"), *Message);
}

void URaceServer::Closed(const FString& Message)
{
	// Without BeaconBox nobody can come in any more.
	UE_LOG(LogRaceServer, Error, TEXT("BeaconBox closed the server: %s"), *Message);
	FPlatformMisc::RequestExit(false);
}
