// Copyright Remne Technologies AB.

#include "BeaconBoxGameMode.h"

#include "BeaconBoxModule.h"
#include "BeaconBoxServer.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** The type of IDs from the module OnlineSubsystemBeaconBox. */
	const FName SubsystemName(TEXT("BeaconBox"));

	/** The server part while it runs, otherwise null. */
	UBeaconBoxServer* RunningServer()
	{
		UBeaconBoxServer* Server = UBeaconBoxServer::Get();
		return Server != nullptr && Server->IsRunning() ? Server : nullptr;
	}
}

void ABeaconBoxGameMode::StartPlay()
{
	Super::StartPlay();
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	const bool bDedicated = GetNetMode() == NM_DedicatedServer && bRegisterServer;
	const bool bListen = GetNetMode() == NM_ListenServer && bHostListenServer;
	if (Server == nullptr || !(bDedicated || bListen))
	{
		return;
	}
	FBeaconBoxServerInfo Info = ServerInfo;
	Info.Map = Info.Map.IsEmpty() ? GetWorld()->GetMapName() : Info.Map;
	Info.GamePort = Info.GamePort == 0 ? GetWorld()->URL.Port : Info.GamePort;
	Info.QueryPort = Info.QueryPort == 0 ? Info.GamePort + 1 : Info.QueryPort;
	PrepareServerInfo(Info);
	Server->SetAllowUnverifiedLan(bAllowUnverifiedLan);
	if (GameSession != nullptr)
	{
		GameSession->MaxPlayers = Info.MaxPlayers;
	}
	FBeaconBoxResult Result;
	if (Server->IsRunning())
	{
		// After a travel it runs already.
		Result = Server->Update(Info);
	}
	else if (bListen)
	{
		Result = Server->StartListen(Info);
	}
	else if (!FPlatformMisc::GetEnvironmentVariable(TEXT("BEACONBOX_SERVER_KEY")).IsEmpty() || !bRunWithoutKey)
	{
		Result = Server->Start(Info);
	}
	else
	{
		Result = Server->StartUnlisted(Info);
	}
	if (Result.IsOk())
	{
		return;
	}
	if (bListen)
	{
		// In the editor or without BeaconBox, the player hosts on their own.
		UE_LOG(LogBeaconBox, Log, TEXT("Friends cannot join through BeaconBox: %s"), *Result.Message);
	}
	else
	{
		UE_LOG(LogBeaconBox, Error, TEXT("The server is not in BeaconBox: %s"), *Result.Message);
	}
}

void ABeaconBoxGameMode::PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete)
{
	FString Refusal;
	PreLogin(Options, Address, UniqueId, Refusal);
	if (Refusal.IsEmpty())
	{
		if (UBeaconBoxServer* Server = RunningServer())
		{
			Server->CheckLogin(Options, FBeaconBoxLoginChecked::CreateLambda([OnComplete](const FString& Answer) { OnComplete.ExecuteIfBound(Answer); }), Address);
			return;
		}
		if (!bAllowWithoutTicket && !GetWorld()->IsPlayInEditor())
		{
			Refusal = TEXT("The server is closed.");
		}
	}
	OnComplete.ExecuteIfBound(Refusal);
}

FString ABeaconBoxGameMode::InitNewPlayer(APlayerController* NewPlayer, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	const FString Refusal = Super::InitNewPlayer(NewPlayer, UniqueId, Options, Portal);
	UBeaconBoxServer* Server = RunningServer();
	if (Refusal.IsEmpty() && Server != nullptr)
	{
		const TOptional<FBeaconBoxPlayer> Player = Server->PlayerEntered(NewPlayer, Options);
		if (!Player.IsSet())
		{
			return TEXT("Join this server through BeaconBox.");
		}
		// The ID is what the game claims; only the ticket proves it.
		if (UniqueId.IsValid() && UniqueId.GetType() == SubsystemName && UniqueId->ToString() != Player->UserId)
		{
			return TEXT("The ticket belongs to another player.");
		}
		ChangeName(NewPlayer, Player->GamerTag, false);
	}
	return Refusal;
}

void ABeaconBoxGameMode::HandleSeamlessTravelPlayer(AController*& Controller)
{
	const AController* Old = Controller;
	Super::HandleSeamlessTravelPlayer(Controller);
	UBeaconBoxServer* Server = RunningServer();
	if (Server != nullptr && Controller != Old)
	{
		Server->PlayerReplaced(Old, Controller);
	}
}

void ABeaconBoxGameMode::Logout(AController* Exiting)
{
	if (UBeaconBoxServer* Server = RunningServer())
	{
		Server->PlayerLeft(Exiting);
	}
	Super::Logout(Exiting);
}

void ABeaconBoxGameMode::ProcessServerTravel(const FString& URL, bool bAbsolute)
{
	Super::ProcessServerTravel(URL, bAbsolute);
	UBeaconBoxServer* Server = RunningServer();
	if (Server != nullptr && !bUseSeamlessTravel)
	{
		Server->BeforeTravel();
	}
}
