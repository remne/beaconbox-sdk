// Copyright Remne Technologies AB.

#include "BeaconBoxServer.h"

#include "BeaconBoxEvents.h"
#include "BeaconBoxJson.h"
#include "BeaconBoxLogin.h"
#include "BeaconBoxModule.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "BeaconBoxServer"

namespace
{
	/** A player with a good ticket must be in the game within this time. */
	constexpr double EnterSeconds = 60;
	/** Loading the next level may take longer. */
	constexpr double TravelSeconds = 180;
	constexpr float SweepSeconds = 5;
}

UBeaconBoxServer* UBeaconBoxServer::Get()
{
	return GEngine != nullptr ? GEngine->GetEngineSubsystem<UBeaconBoxServer>() : nullptr;
}

void UBeaconBoxServer::Deinitialize()
{
	Stop();
	Super::Deinitialize();
}

FBeaconBoxResult UBeaconBoxServer::Start(const FBeaconBoxServerInfo& NewInfo)
{
	if (bRunning)
	{
		return { EBeaconBoxError::CannotStart, TEXT("the server is already running") };
	}
	if (!FBeaconBoxModule::IsLibraryLoaded())
	{
		return { EBeaconBoxError::Library, TEXT("the BeaconBox library was not found") };
	}
	FBeaconBoxEvents::Get().SetServer([this](const FBeaconBoxAnswer& Answer) { OnAnswer(Answer); });
	const FBeaconBoxResult Result = BeaconBox::ResultOf(bb_server_start(BB_ABI_VERSION, nullptr, TCHAR_TO_UTF8(*BeaconBoxJson::Write(NewInfo, true))));
	if (!Result.IsOk())
	{
		FBeaconBoxEvents::Get().SetServer(nullptr);
		return Result;
	}
	Info = NewInfo;
	bRunning = true;
	Sweeper = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBeaconBoxServer::Sweep), SweepSeconds);
	return Result;
}

void UBeaconBoxServer::Stop()
{
	if (!bRunning)
	{
		return;
	}
	bRunning = false;
	FTSTicker::RemoveTicker(Sweeper);
	Sweeper.Reset();
	FBeaconBoxEvents::Get().SetServer(nullptr);
	bb_server_stop();

	const TMap<uint32, FCheck> Unanswered = MoveTemp(Checks);
	Checks.Reset();
	Expected.Reset();
	Inside.Reset();
	Reports.Reset();
	for (const TPair<uint32, FCheck>& Check : Unanswered)
	{
		Check.Value.Checked.ExecuteIfBound(TEXT("The server closed."));
	}
}

FBeaconBoxResult UBeaconBoxServer::Update(const FBeaconBoxServerInfo& NewInfo)
{
	if (!bRunning)
	{
		return { EBeaconBoxError::CannotStart, TEXT("the server is not running") };
	}
	const FBeaconBoxResult Result = BeaconBox::ResultOf(bb_server_update(TCHAR_TO_UTF8(*BeaconBoxJson::Write(NewInfo, false))));
	if (Result.IsOk())
	{
		Info.Name = NewInfo.Name;
		Info.Map = NewInfo.Map;
		Info.Mode = NewInfo.Mode;
		Info.Tags = NewInfo.Tags;
		Info.MaxPlayers = NewInfo.MaxPlayers;
		Info.Password = NewInfo.Password;
	}
	return Result;
}

int32 UBeaconBoxServer::GetQueryPort() const
{
	return bRunning ? bb_server_query_port() : 0;
}

FBeaconBoxResult UBeaconBoxServer::ReportProgress(const FString& UserId, const FBeaconBoxReport& Report)
{
	if (!bRunning)
	{
		return { EBeaconBoxError::CannotStart, TEXT("the server is not running") };
	}
	const uint32 Request = bb_server_report_progress(TCHAR_TO_UTF8(*UserId), TCHAR_TO_UTF8(*BeaconBoxJson::Write(Report)));
	if (Request == 0)
	{
		return { EBeaconBoxError::InvalidValue, BeaconBox::LastError() };
	}
	Reports.Add(Request, UserId);
	return {};
}

bool UBeaconBoxServer::FindPlayer(const AController* Controller, FBeaconBoxPlayer& Player) const
{
	const FInside* Found = Controller == nullptr ? nullptr
		: Inside.FindByPredicate([Controller](const FInside& Entry) { return Entry.Controller == Controller; });
	if (Found == nullptr)
	{
		return false;
	}
	Player = Found->Player;
	return true;
}

bool UBeaconBoxServer::IsFull() const
{
	return Inside.Num() + Expected.Num() + Checks.Num() >= Info.MaxPlayers;
}

void UBeaconBoxServer::CheckLogin(const FString& Options, FBeaconBoxLoginChecked Checked)
{
	if (!bRunning)
	{
		Checked.ExecuteIfBound(TEXT("The server is closed."));
		return;
	}
	const FString Ticket = BeaconBoxLogin::Ticket(Options);
	if (FExpected* Returning = Expected.Find(Ticket))
	{
		// Back after a travel: the ticket was good, and BeaconBox takes it
		// only once.
		Returning->Until = FPlatformTime::Seconds() + EnterSeconds;
		Checked.ExecuteIfBound(FString());
		return;
	}
	if (!Info.Password.IsEmpty() && !BeaconBoxLogin::Password(Options).Equals(Info.Password, ESearchCase::CaseSensitive))
	{
		Checked.ExecuteIfBound(TEXT("The password is wrong."));
		return;
	}
	if (IsFull())
	{
		Checked.ExecuteIfBound(TEXT("The server is full."));
		return;
	}
	const uint32 Request = Ticket.IsEmpty() ? 0 : bb_server_player_joined(TCHAR_TO_UTF8(*Ticket));
	if (Request == 0)
	{
		Checked.ExecuteIfBound(TEXT("Join this server through BeaconBox."));
		return;
	}
	Checks.Add(Request, { Ticket, MoveTemp(Checked) });
}

void UBeaconBoxServer::OnTicketChecked(const FBeaconBoxAnswer& Answer)
{
	FCheck Check;
	if (!Checks.RemoveAndCopyValue(Answer.Request, Check))
	{
		return;
	}
	if (Answer.Code != 0)
	{
		UE_LOG(LogBeaconBox, Log, TEXT("A ticket was refused: %s"), *Answer.Message);
		Check.Checked.ExecuteIfBound(FString::Printf(TEXT("Your BeaconBox ticket was not accepted: %s."), *Answer.Message));
		return;
	}
	FExpected& Player = Expected.Add(Check.Ticket);
	Player.Player = { BeaconBoxJson::Text(*Answer.Json, TEXT("user_id")), BeaconBoxJson::Text(*Answer.Json, TEXT("gamer_tag")) };
	Player.Until = FPlatformTime::Seconds() + EnterSeconds;
	Check.Checked.ExecuteIfBound(FString());
}

TOptional<FBeaconBoxPlayer> UBeaconBoxServer::PlayerEntered(AController* Controller, const FString& Options)
{
	const FString Ticket = BeaconBoxLogin::Ticket(Options);
	FExpected Found;
	if (!Expected.RemoveAndCopyValue(Ticket, Found))
	{
		return {};
	}
	Inside.Add({ Controller, Found.Player, Ticket });
	// The same player again, for example after a crash: the new one stays.
	Kick(Found.Player.UserId, LOCTEXT("Elsewhere", "You joined from somewhere else."), Controller);
	return Found.Player;
}

void UBeaconBoxServer::PlayerReplaced(const AController* Old, AController* New)
{
	for (FInside& Entry : Inside)
	{
		if (Entry.Controller == Old)
		{
			Entry.Controller = New;
		}
	}
}

void UBeaconBoxServer::PlayerLeft(const AController* Controller)
{
	const int32 Index = Inside.IndexOfByPredicate([Controller](const FInside& Entry) { return Entry.Controller == Controller; });
	if (Index != INDEX_NONE)
	{
		const FString UserId = Inside[Index].Player.UserId;
		Inside.RemoveAt(Index);
		ReportLeft(UserId);
	}
}

void UBeaconBoxServer::BeforeTravel()
{
	for (const FInside& Entry : Inside)
	{
		FExpected& Returning = Expected.Add(Entry.Ticket);
		Returning.Player = Entry.Player;
		Returning.Until = FPlatformTime::Seconds() + TravelSeconds;
	}
	Inside.Reset();
}

void UBeaconBoxServer::ReportLeft(const FString& UserId)
{
	bool bHere = Inside.ContainsByPredicate([&UserId](const FInside& Entry) { return Entry.Player.UserId == UserId; });
	for (const TPair<FString, FExpected>& Entry : Expected)
	{
		bHere |= Entry.Value.Player.UserId == UserId;
	}
	if (bRunning && !bHere)
	{
		bb_server_player_left(TCHAR_TO_UTF8(*UserId));
	}
}

void UBeaconBoxServer::Kick(const FString& UserId, const FText& Reason, const AController* Except)
{
	// Kicking ends in PlayerLeft, which changes the list.
	TArray<TWeakObjectPtr<AController>> Leaving;
	for (const FInside& Entry : Inside)
	{
		if (Entry.Player.UserId == UserId && Entry.Controller != Except)
		{
			Leaving.Add(Entry.Controller);
		}
	}
	for (const TWeakObjectPtr<AController>& Entry : Leaving)
	{
		APlayerController* Player = Cast<APlayerController>(Entry.Get());
		const AGameModeBase* GameMode = Player != nullptr ? Player->GetWorld()->GetAuthGameMode() : nullptr;
		if (GameMode != nullptr && GameMode->GameSession != nullptr)
		{
			GameMode->GameSession->KickPlayer(Player, Reason);
		}
	}
}

bool UBeaconBoxServer::Sweep(float)
{
	const double Now = FPlatformTime::Seconds();
	TArray<FString> Gone;
	for (auto Entry = Expected.CreateIterator(); Entry; ++Entry)
	{
		if (Entry.Value().Until < Now)
		{
			Gone.Add(Entry.Value().Player.UserId);
			Entry.RemoveCurrent();
		}
	}
	for (const FString& UserId : Gone)
	{
		ReportLeft(UserId);
	}
	return true;
}

void UBeaconBoxServer::OnAnswer(const FBeaconBoxAnswer& Answer)
{
	switch (Answer.Kind)
	{
	case BB_EVENT_KIND_SERVER_REGISTERED:
	{
		const FString ServerId = BeaconBoxJson::Text(*Answer.Json, TEXT("server_id"));
		UE_LOG(LogBeaconBox, Display, TEXT("The server is in the list as %s."), *ServerId);
		OnRegistered.Broadcast(ServerId);
		break;
	}
	case BB_EVENT_KIND_SERVER_DISCONNECTED:
		UE_LOG(LogBeaconBox, Warning, TEXT("BeaconBox is out of reach: %s"), *Answer.Message);
		OnOutOfReach.Broadcast(Answer.Message);
		break;
	case BB_EVENT_KIND_SERVER_REFUSED:
	{
		const FString Message = BeaconBoxJson::Text(*Answer.Json, TEXT("message"));
		UE_LOG(LogBeaconBox, Error, TEXT("BeaconBox does not list the server: %s"), *Message);
		OnRefused.Broadcast(Message);
		break;
	}
	case BB_EVENT_KIND_SERVER_CLOSED:
	{
		const FString Reason = BeaconBoxJson::Text(*Answer.Json, TEXT("reason"));
		UE_LOG(LogBeaconBox, Error, TEXT("BeaconBox closed the server: %s"), *Reason);
		OnClosed.Broadcast(Reason);
		break;
	}
	case BB_EVENT_KIND_TICKET_CHECKED:
		OnTicketChecked(Answer);
		break;
	case BB_EVENT_KIND_PLAYER_REFUSED:
	{
		const FString UserId = BeaconBoxJson::Text(*Answer.Json, TEXT("user_id"));
		for (auto Entry = Expected.CreateIterator(); Entry; ++Entry)
		{
			if (Entry.Value().Player.UserId == UserId)
			{
				Entry.RemoveCurrent();
			}
		}
		Kick(UserId, LOCTEXT("Refused", "BeaconBox does not let you play here."));
		break;
	}
	case BB_EVENT_KIND_PLAYER_PROGRESS_REPORTED:
	{
		FString UserId;
		Reports.RemoveAndCopyValue(Answer.Request, UserId);
		OnPlayerReported.Broadcast(UserId, Answer.Result(), BeaconBoxJson::ReadReported(*Answer.Json));
		break;
	}
	default:
		break;
	}
}

#undef LOCTEXT_NAMESPACE
