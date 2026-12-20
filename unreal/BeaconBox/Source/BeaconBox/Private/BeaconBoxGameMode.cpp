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
	if (!bRegisterServer || GetNetMode() != NM_DedicatedServer || Server == nullptr)
	{
		return;
	}
	FBeaconBoxServerInfo Info = ServerInfo;
	Info.Map = Info.Map.IsEmpty() ? GetWorld()->GetMapName() : Info.Map;
	Info.GamePort = Info.GamePort == 0 ? GetWorld()->URL.Port : Info.GamePort;
	Info.QueryPort = Info.QueryPort == 0 ? Info.GamePort + 1 : Info.QueryPort;
	PrepareServerInfo(Info);
	if (GameSession != nullptr)
	{
		GameSession->MaxPlayers = Info.MaxPlayers;
	}
	// After a travel it is in the list already.
	const FBeaconBoxResult Result = Server->IsRunning() ? Server->Update(Info) : Server->Start(Info);
	UE_CLOG(!Result.IsOk(), LogBeaconBox, Error, TEXT("The server is not in BeaconBox: %s"), *Result.Message);
}

void ABeaconBoxGameMode::PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete)
{
	FString Refusal;
	PreLogin(Options, Address, UniqueId, Refusal);
	if (Refusal.IsEmpty())
	{
		if (UBeaconBoxServer* Server = RunningServer())
		{
			Server->CheckLogin(Options, FBeaconBoxLoginChecked::CreateLambda([OnComplete](const FString& Answer) { OnComplete.ExecuteIfBound(Answer); }));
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
