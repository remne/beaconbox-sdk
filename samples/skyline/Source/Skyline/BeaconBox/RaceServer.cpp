// Copyright Remne Technologies AB.

#include "BeaconBox/RaceServer.h"

#include "BeaconBox/Lobby.h"
#include "BeaconBoxServer.h"
#include "BeaconBoxSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Controller.h"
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
	FParse::Value(Line, TEXT("ServerAddress="), Info.Address);
	Info.MaxPlayers = FMath::Clamp(Info.MaxPlayers, 1, MostRunners);
	Info.Password = FPlatformMisc::GetEnvironmentVariable(TEXT("SKYLINE_SERVER_PASSWORD"));
}

void URaceServer::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	ARaceState* Race = World.GetGameState<ARaceState>();
	const bool bServer = World.GetNetMode() == NM_DedicatedServer || World.GetNetMode() == NM_ListenServer;
	if (!bServer || Race == nullptr)
	{
		return;
	}
	Race->OnPhaseChanged.AddUObject(this, &URaceServer::PhaseChanged);

	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	Server->OnRegistered.AddDynamic(this, &URaceServer::Registered);
	Server->OnReady.AddDynamic(this, &URaceServer::Ready);
	Server->OnOutOfReach.AddDynamic(this, &URaceServer::OutOfReach);
	Server->OnRefused.AddDynamic(this, &URaceServer::Refused);
	Server->OnClosed.AddDynamic(this, &URaceServer::Closed);
	Server->OnPlayerReported.AddDynamic(this, &URaceServer::PlayerReported);
}

void URaceServer::Deinitialize()
{
	if (UBeaconBoxServer* Server = UBeaconBoxServer::Get())
	{
		Server->OnRegistered.RemoveAll(this);
		Server->OnReady.RemoveAll(this);
		Server->OnOutOfReach.RemoveAll(this);
		Server->OnRefused.RemoveAll(this);
		Server->OnClosed.RemoveAll(this);
		Server->OnPlayerReported.RemoveAll(this);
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
	ShowTag(Phase == ERacePhase::Racing ? RacingTag : WaitingTag);
	// Friends see Join greyed out until the results.
	Server->SetInMatch(GetWorld()->GetGameState<ARaceState>()->IsInMatch());
	// Only a server with a key may report: BeaconBox knows who runs it.
	if (Phase == ERacePhase::Results && Server->GetKind() == EBeaconBoxServerKind::Listed)
	{
		ReportWinner();
	}
}

void URaceServer::ShowTag(const FString& Tag)
{
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	FBeaconBoxServerInfo Info = Server->GetInfo();
	if (Info.Tags != TArray<FString>{ Tag })
	{
		Info.Tags = { Tag };
		Server->Update(Info);
	}
}

void URaceServer::ReportWinner()
{
	const TArray<ARunnerState*> Ranking = GetWorld()->GetGameState<ARaceState>()->GetRanking();
	// Nobody wins against nobody.
	if (Ranking.Num() < 2 || !Ranking[0]->HasFinished())
	{
		return;
	}
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	FBeaconBoxPlayer Winner;
	// A runner let in without a ticket, at a LAN party without the
	// internet, could be anyone.
	const AController* First = Ranking[0]->GetOwningController();
	if (Server->FindPlayer(First, Winner) && Server->IsVerified(First))
	{
		FBeaconBoxReport Report;
		Report.Stats.Add(TEXT("wins"), 1);
		Server->ReportProgress(Winner.UserId, Report);
	}
}

void URaceServer::PlayerReported(const FString& UserId, const FBeaconBoxResult& Result, const FBeaconBoxReported& Answer)
{
	UE_CLOG(!Result.IsOk(), LogRaceServer, Warning, TEXT("The win of %s was not reported: %s"), *UserId, *Result.Message);
	for (const FString& Name : Answer.Unlocked)
	{
		UE_LOG(LogRaceServer, Display, TEXT("%s unlocked %s."), *UserId, *Name);
	}
}

void URaceServer::Registered(const FString& ServerId)
{
	UE_LOG(LogRaceServer, Display, TEXT("In the server list as %s, answers pings on port %d."), *ServerId, UBeaconBoxServer::Get()->GetQueryPort());
}

bool URaceServer::IsAdmin(const AController* Player)
{
	const UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	return Server != nullptr && Server->IsRunning() && Server->IsAdmin(Player);
}

FString URaceServer::UserIdOf(const AController* Player)
{
	const UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	FBeaconBoxPlayer Found;
	if (Server != nullptr && Server->IsRunning() && Server->FindPlayer(Player, Found))
	{
		return Found.UserId;
	}
	const UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	return Player != nullptr && Player->IsLocalController() && BeaconBox != nullptr ? BeaconBox->GetUserId() : FString();
}

void URaceServer::Ready()
{
	UE_LOG(LogRaceServer, Log, TEXT("The race is not in the server list; it checks tickets with BeaconBox's keys"));
	// A race that a lobby's owner hosts: now the others can come.
	if (ULobby* Lobby = GetWorld()->GetGameInstance()->GetSubsystem<ULobby>())
	{
		Lobby->Hosted();
	}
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
