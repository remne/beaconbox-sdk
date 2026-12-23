// Copyright BeaconBox.

#include "BeaconBoxServer.h"

#include "BeaconBoxEvents.h"
#include "BeaconBoxJson.h"
#include "BeaconBoxLogin.h"
#include "BeaconBoxModule.h"
#include "BeaconBoxSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "BeaconBoxServer"

namespace
{
	/** A player with a good ticket must be in the game within this time. */
	constexpr double EnterSeconds = 60;
	/** Loading the next level may take longer. */
	constexpr double TravelSeconds = 180;
	constexpr float SweepSeconds = 5;
	const TCHAR* const ConfigSection = TEXT("OnlineSubsystemBeaconBox");

	/** The admins of -Admins=id1,id2; the library adds BEACONBOX_SERVER_ADMINS. */
	void AddCommandLineAdmins()
	{
		FString List;
		if (!FParse::Value(FCommandLine::Get(), TEXT("Admins="), List, false))
		{
			return;
		}
		TArray<FString> Admins;
		List.ParseIntoArrayWS(Admins, TEXT(","));
		for (const FString& Admin : Admins)
		{
			if (bb_server_add_admin(TCHAR_TO_UTF8(*Admin)) != 0)
			{
				UE_LOG(LogBeaconBox, Warning, TEXT("'%s' in -Admins= is not a BeaconBox user ID."), *Admin);
			}
		}
	}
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
	const FTCHARToUTF8 Json(*BeaconBoxJson::Write(NewInfo, true));
	return Begin(EBeaconBoxServerKind::Listed, NewInfo, [&Json] { return bb_server_start(BB_ABI_VERSION, nullptr, Json.Get()); });
}

FBeaconBoxResult UBeaconBoxServer::StartUnlisted(const FBeaconBoxServerInfo& NewInfo, const FString& GameId)
{
	FString Game = GameId;
	if (Game.IsEmpty())
	{
		FParse::Value(FCommandLine::Get(), TEXT("GameId="), Game);
	}
	if (Game.IsEmpty() && GConfig != nullptr)
	{
		GConfig->GetString(ConfigSection, TEXT("GameId"), Game, GEngineIni);
	}
	if (Game.IsEmpty())
	{
		return { EBeaconBoxError::InvalidValue, TEXT("there is no game ID: pass -GameId=, or set GameId in [OnlineSubsystemBeaconBox] of DefaultEngine.ini") };
	}
	const FTCHARToUTF8 GameUtf8(*Game);
	const FTCHARToUTF8 Json(*BeaconBoxJson::Write(NewInfo, true));
	return Begin(EBeaconBoxServerKind::Unlisted, NewInfo, [&] { return bb_server_start_unlisted(BB_ABI_VERSION, GameUtf8.Get(), Json.Get()); });
}

FBeaconBoxResult UBeaconBoxServer::StartListen(const FBeaconBoxServerInfo& NewInfo)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !BeaconBox->IsAvailable())
	{
		return { EBeaconBoxError::NotLaunched, TEXT("hosting needs the game to be started by BeaconBox") };
	}
	if (BeaconBox->GetGameId().IsEmpty())
	{
		// BeaconBox answers the game a moment after it started.
		PendingListen = NewInfo;
		BeaconBox->OnConnected.RemoveAll(this);
		BeaconBox->OnConnected.AddUObject(this, &UBeaconBoxServer::ListenOnceConnected);
		return {};
	}
	const FTCHARToUTF8 GameUtf8(*BeaconBox->GetGameId());
	const FTCHARToUTF8 Json(*BeaconBoxJson::Write(NewInfo, true));
	const FBeaconBoxResult Result = Begin(EBeaconBoxServerKind::Listen, NewInfo, [&] { return bb_server_start_unlisted(BB_ABI_VERSION, GameUtf8.Get(), Json.Get()); });
	if (Result.IsOk())
	{
		Host = { BeaconBox->GetUserId(), FString() };
		ShowHosting();
	}
	return Result;
}

void UBeaconBoxServer::ListenOnceConnected()
{
	UBeaconBoxSubsystem::Get()->OnConnected.RemoveAll(this);
	if (!PendingListen.IsSet() || bRunning)
	{
		return;
	}
	const FBeaconBoxServerInfo Pending = PendingListen.GetValue();
	PendingListen.Reset();
	const FBeaconBoxResult Result = StartListen(Pending);
	UE_CLOG(!Result.IsOk(), LogBeaconBox, Warning, TEXT("Friends cannot join this game: %s"), *Result.Message);
}

FBeaconBoxResult UBeaconBoxServer::Begin(EBeaconBoxServerKind NewKind, const FBeaconBoxServerInfo& NewInfo, TFunctionRef<int32()> StartLibrary)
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
	const FBeaconBoxResult Result = BeaconBox::ResultOf(StartLibrary());
	if (!Result.IsOk())
	{
		FBeaconBoxEvents::Get().SetServer(nullptr);
		return Result;
	}
	Info = NewInfo;
	Kind = NewKind;
	bRunning = true;
	bInMatch = false;
	bb_server_allow_unverified_lan(bAllowUnverifiedLan);
	AddCommandLineAdmins();
	Sweeper = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBeaconBoxServer::Sweep), SweepSeconds);
	return Result;
}

void UBeaconBoxServer::SetInMatch(bool bNewInMatch)
{
	if (bRunning && bInMatch != bNewInMatch)
	{
		bInMatch = bNewInMatch;
		ShowHosting();
	}
}

void UBeaconBoxServer::AddAdmin(const FString& UserId)
{
	if (bRunning)
	{
		bb_server_add_admin(TCHAR_TO_UTF8(*UserId));
	}
}

bool UBeaconBoxServer::IsAdmin(const AController* Controller) const
{
	FBeaconBoxPlayer Player;
	if (!FindPlayer(Controller, Player))
	{
		return false;
	}
	// The host plays without a ticket.
	const bool bHost = Kind == EBeaconBoxServerKind::Listen && Controller->IsLocalController() && Player.UserId == Host.UserId;
	return bHost || (IsVerified(Controller) && bb_server_is_admin(TCHAR_TO_UTF8(*Player.UserId)));
}

void UBeaconBoxServer::SetAllowUnverifiedLan(bool bAllowed)
{
	bAllowUnverifiedLan = bAllowed;
	if (bRunning)
	{
		bb_server_allow_unverified_lan(bAllowed);
	}
}

bool UBeaconBoxServer::IsVerified(const AController* Controller) const
{
	const FInside* Found = Controller == nullptr ? nullptr
		: Inside.FindByPredicate([Controller](const FInside& Entry) { return Entry.Controller == Controller; });
	return Found != nullptr && Found->bVerified;
}

void UBeaconBoxServer::ShowHosting()
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	FBeaconBoxLobby Lobby;
	if (Kind != EBeaconBoxServerKind::Listen || BeaconBox == nullptr || BeaconBox->GetLobby(Lobby))
	{
		// In a lobby, the lobby is the way in: HostLobbyMatch.
		return;
	}
	const int32 Players = FMath::Max(1, Inside.Num());
	BeaconBox->HostGame(Info.GamePort, GetQueryPort(), Players, FMath::Max(Players, Info.MaxPlayers), !Info.Password.IsEmpty(), bInMatch, FBeaconBoxDone::CreateLambda([](const FBeaconBoxResult& Result)
	{
		UE_CLOG(!Result.IsOk(), LogBeaconBox, Warning, TEXT("Friends cannot join this game: %s"), *Result.Message);
	}));
}

void UBeaconBoxServer::Stop()
{
	PendingListen.Reset();
	if (!bRunning)
	{
		return;
	}
	bRunning = false;
	FTSTicker::RemoveTicker(Sweeper);
	Sweeper.Reset();
	FBeaconBoxEvents::Get().SetServer(nullptr);
	bb_server_stop();
	if (Kind == EBeaconBoxServerKind::Listen)
	{
		if (UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get())
		{
			BeaconBox->StopHosting();
		}
	}
	Kind = EBeaconBoxServerKind::None;
	bInMatch = false;
	Verifying = 0;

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
		ShowHosting();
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
	if (Kind != EBeaconBoxServerKind::Listed)
	{
		return { EBeaconBoxError::Unsupported, TEXT("only servers with a key report progress") };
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
	return Inside.Num() + Expected.Num() + Checks.Num() + Verifying >= Info.MaxPlayers;
}

void UBeaconBoxServer::CheckLogin(const FString& Options, FBeaconBoxLoginChecked Checked, const FString& Address)
{
	if (!bRunning)
	{
		Checked.ExecuteIfBound(TEXT("The server is closed."));
		return;
	}
	const FString Ticket = BeaconBoxLogin::Ticket(Options);
	const FString Key = BeaconBoxLogin::Key(Options);
	if (FExpected* Returning = Key.IsEmpty() ? nullptr : Expected.Find(Key))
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
	if (Ticket.IsEmpty() && !Key.IsEmpty())
	{
		AdmitUnverified(Options, Address, Checked);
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

void UBeaconBoxServer::AdmitUnverified(const FString& Options, const FString& Address, const FBeaconBoxLoginChecked& Checked)
{
	const FBeaconBoxPlayer Player{ BeaconBoxLogin::UserId(Options), BeaconBoxLogin::GamerTag(Options) };
	const FString Ip = BeaconBoxLogin::Ip(Address);
	if (bb_server_player_joined_unverified(TCHAR_TO_UTF8(*Player.UserId), TCHAR_TO_UTF8(*Player.GamerTag), TCHAR_TO_UTF8(*Ip)) != 0)
	{
		Checked.ExecuteIfBound(FString::Printf(TEXT("This server needs a BeaconBox ticket: %s."), *BeaconBox::LastError()));
		return;
	}
	UE_LOG(LogBeaconBox, Log, TEXT("%s plays without a ticket, from %s."), *Player.GamerTag, *Ip);
	FExpected& Expecting = Expected.Add(BeaconBoxLogin::Key(Options));
	Expecting.Player = Player;
	Expecting.Until = FPlatformTime::Seconds() + EnterSeconds;
	Expecting.bVerified = false;
	Checked.ExecuteIfBound(FString());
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
	const FBeaconBoxPlayer Player{ BeaconBoxJson::Text(*Answer.Json, TEXT("user_id")), BeaconBoxJson::Text(*Answer.Json, TEXT("gamer_tag")) };
	if (Kind == EBeaconBoxServerKind::Listen)
	{
		VerifyOnline(Check, Player);
		return;
	}
	Admit(Check, Player);
}

void UBeaconBoxServer::VerifyOnline(const FCheck& Check, const FBeaconBoxPlayer& Player)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr)
	{
		Check.Checked.ExecuteIfBound(TEXT("The host lost BeaconBox."));
		return;
	}
	++Verifying;
	BeaconBox->VerifyTicket(Check.Ticket, FBeaconBoxTicketVerified::CreateWeakLambda(this, [this, Check, Player](const FBeaconBoxResult& Result, const FBeaconBoxPlayer&)
	{
		Verifying = FMath::Max(0, Verifying - 1);
		if (!bRunning)
		{
			Check.Checked.ExecuteIfBound(TEXT("The server closed."));
			return;
		}
		if (!Result.IsOk())
		{
			UE_LOG(LogBeaconBox, Log, TEXT("BeaconBox refused a ticket: %s"), *Result.Message);
			Check.Checked.ExecuteIfBound(FString::Printf(TEXT("Your BeaconBox ticket was not accepted: %s."), *Result.Message));
			ReportLeft(Player.UserId);
			return;
		}
		Admit(Check, Player);
	}));
}

void UBeaconBoxServer::Admit(const FCheck& Check, const FBeaconBoxPlayer& Player)
{
	FExpected& Expecting = Expected.Add(Check.Ticket);
	Expecting.Player = Player;
	Expecting.Until = FPlatformTime::Seconds() + EnterSeconds;
	Check.Checked.ExecuteIfBound(FString());
}

TOptional<FBeaconBoxPlayer> UBeaconBoxServer::PlayerEntered(AController* Controller, const FString& Options)
{
	if (Kind == EBeaconBoxServerKind::Listen && Controller != nullptr && Controller->IsLocalController())
	{
		// The host plays in their own game, without a ticket.
		FBeaconBoxPlayer HostPlayer = Host;
		HostPlayer.GamerTag = Controller->PlayerState != nullptr ? Controller->PlayerState->GetPlayerName() : FString();
		Inside.Add({ Controller, HostPlayer, FString() });
		ShowHosting();
		return HostPlayer;
	}
	const FString Key = BeaconBoxLogin::Key(Options);
	FExpected Found;
	if (Key.IsEmpty() || !Expected.RemoveAndCopyValue(Key, Found))
	{
		return {};
	}
	Inside.Add({ Controller, Found.Player, Key, Found.bVerified });
	ShowHosting();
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
		ShowHosting();
	}
}

void UBeaconBoxServer::BeforeTravel()
{
	for (const FInside& Entry : Inside)
	{
		if (Entry.Ticket.IsEmpty())
		{
			// The host comes along without one.
			continue;
		}
		FExpected& Returning = Expected.Add(Entry.Ticket);
		Returning.Player = Entry.Player;
		Returning.Until = FPlatformTime::Seconds() + TravelSeconds;
		Returning.bVerified = Entry.bVerified;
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
		if (Player != nullptr && Player->IsLocalController())
		{
			// A listen server's host stays in their own game.
			continue;
		}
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
	case BB_EVENT_KIND_SERVER_READY:
		UE_LOG(LogBeaconBox, Display, TEXT("The server checks tickets with BeaconBox's public keys."));
		OnReady.Broadcast();
		break;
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
