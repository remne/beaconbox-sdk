// Copyright Remne Technologies AB.

#include "BeaconBox/Joining.h"

#include "BeaconBox/Lobby.h"
#include "BeaconBoxSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UJoining::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UBeaconBoxSubsystem::Get()->OnJoinRequested.AddDynamic(this, &UJoining::Requested);

	// Unreal's own events, for what goes wrong after BeaconBox has done its part.
	GEngine->OnNetworkFailure().AddUObject(this, &UJoining::NetworkFailed);
	GEngine->OnTravelFailure().AddUObject(this, &UJoining::TravelFailed);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UJoining::MapLoaded);
}

void UJoining::Deinitialize()
{
	if (UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get())
	{
		BeaconBox->OnJoinRequested.RemoveAll(this);
	}
	if (GEngine != nullptr)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	Super::Deinitialize();
}

void UJoining::Join(const FBeaconBoxServerEntry& Server)
{
	Target.Connect = Server.Connect();
	Target.ServerId = Server.ServerId;
	if (Server.bPasswordProtected)
	{
		SetStep(EJoinStep::Password);
	}
	else
	{
		JoinWith(FString());
	}
}

void UJoining::JoinWith(const FString& Password)
{
	APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
	if (Player == nullptr)
	{
		return;
	}
	SetStep(EJoinStep::Going);
	// Gets a ticket and travels to the server, which checks it.
	UBeaconBoxSubsystem::Get()->JoinServer(Player, Target.Connect, Target.ServerId, Password, FBeaconBoxDone::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result)
	{
		if (!Result.IsOk())
		{
			SetStep(EJoinStep::Failed, Result.Message);
		}
	}));
}

void UJoining::GiveUp()
{
	SetStep(EJoinStep::None);
}

void UJoining::TakeRequest()
{
	FBeaconBoxJoinRequest Request;
	if (UBeaconBoxSubsystem::Get()->TakeJoinRequest(Request))
	{
		Requested(Request);
	}
}

void UJoining::Requested(const FBeaconBoxJoinRequest& Request)
{
	// A friend in a lobby: the player goes into it, not onto a server.
	if (!Request.LobbyId.IsEmpty())
	{
		GetGameInstance()->GetSubsystem<ULobby>()->Join(Request.LobbyId);
		return;
	}
	Go(Request);
}

void UJoining::Go(const FBeaconBoxJoinRequest& Request)
{
	// If the server wants a password it refuses, and the player can type it then.
	Target = Request;
	JoinWith(FString());
}

void UJoining::SetStep(EJoinStep NewStep, const FString& NewProblem)
{
	Step = NewStep;
	Problem = NewProblem;
	OnChanged.Broadcast();
}

void UJoining::Fail(const UWorld* World, const FString& Message)
{
	// One failure often leads to others; the first says why.
	const bool bOurs = World == nullptr || World->GetGameInstance() == GetGameInstance();
	if (bOurs && Step != EJoinStep::Failed && !Target.Connect.IsEmpty())
	{
		SetStep(EJoinStep::Failed, Message);
	}
}

void UJoining::NetworkFailed(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Kind, const FString& Message)
{
	// A refusal comes with the server's own words. Unreal's words for a lost server are for programmers.
	const bool bLost = Kind == ENetworkFailure::ConnectionLost || Kind == ENetworkFailure::ConnectionTimeout;
	Fail(World, bLost ? FString(TEXT("The server does not answer any more.")) : Message);
}

void UJoining::TravelFailed(UWorld* World, ETravelFailure::Type Kind, const FString& Message)
{
	Fail(World, Message.IsEmpty() ? FString(ETravelFailure::ToString(Kind)) : Message);
}

void UJoining::MapLoaded(UWorld* World)
{
	if (Step == EJoinStep::Going && World != nullptr && World->GetGameInstance() == GetGameInstance())
	{
		SetStep(EJoinStep::None);
	}
}
