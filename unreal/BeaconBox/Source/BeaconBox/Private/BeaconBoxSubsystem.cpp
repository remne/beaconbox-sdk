// Copyright BeaconBox.

#include "BeaconBoxSubsystem.h"

#include "BeaconBoxEvents.h"
#include "BeaconBoxJson.h"
#include "BeaconBoxLogin.h"
#include "BeaconBoxModule.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const char* RangeName(EBeaconBoxLeaderboardRange Range)
	{
		switch (Range)
		{
		case EBeaconBoxLeaderboardRange::AroundMe: return "around_me";
		case EBeaconBoxLeaderboardRange::Friends: return "friends";
		default: return "top";
		}
	}
}

FString FBeaconBoxServerEntry::Connect() const
{
	// An IPv6 address needs brackets before a port.
	const bool bBrackets = Address.Contains(TEXT(":")) && !Address.StartsWith(TEXT("["));
	return bBrackets ? FString::Printf(TEXT("[%s]:%d"), *Address, GamePort) : FString::Printf(TEXT("%s:%d"), *Address, GamePort);
}

UBeaconBoxSubsystem* UBeaconBoxSubsystem::Get()
{
	return GEngine != nullptr ? GEngine->GetEngineSubsystem<UBeaconBoxSubsystem>() : nullptr;
}

void UBeaconBoxSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (!FBeaconBoxModule::IsLibraryLoaded())
	{
		StartResult = { EBeaconBoxError::Library, TEXT("the BeaconBox library was not found") };
		return;
	}
	FBeaconBoxEvents::Get().SetClient([this](const FBeaconBoxAnswer& Answer) { OnAnswer(Answer); });
	StartResult = BeaconBox::ResultOf(bb_init(BB_ABI_VERSION));
	bStarted = StartResult.IsOk();
	UE_CLOG(!bStarted, LogBeaconBox, Log, TEXT("Playing without BeaconBox: %s"), *StartResult.Message);
}

void UBeaconBoxSubsystem::Deinitialize()
{
	FBeaconBoxEvents::Get().SetClient(nullptr);
	Waiting.Reset();
	CurrentLobby.Reset();
	if (bStarted)
	{
		bStarted = false;
		// Waits until the cloud saves are on the disk.
		bb_shutdown();
	}
	Super::Deinitialize();
}

void UBeaconBoxSubsystem::Expect(uint32 Request, FAnswered Answered)
{
	if (Request != 0)
	{
		Waiting.Add(Request, MoveTemp(Answered));
		return;
	}
	// The call itself failed. Say so later, as with every other answer.
	FBeaconBoxResult Failed = StartResult;
	if (bStarted)
	{
		Failed = { bDisconnected ? EBeaconBoxError::Disconnected : EBeaconBoxError::InvalidValue, BeaconBox::LastError() };
	}
	const TWeakObjectPtr<UBeaconBoxSubsystem> Weak(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak, Failed, Answered = MoveTemp(Answered)](float)
	{
		if (Weak.IsValid())
		{
			FBeaconBoxAnswer Answer;
			Answer.Failure = Failed;
			Answered(Answer);
		}
		return false;
	}));
}

void UBeaconBoxSubsystem::ExpectDone(uint32 Request, const FBeaconBoxDone& Done)
{
	Expect(Request, [Done](const FBeaconBoxAnswer& Answer) { Done.ExecuteIfBound(Answer.Result()); });
}

void UBeaconBoxSubsystem::ExpectReport(uint32 Request, const FBeaconBoxReportDone& Done)
{
	Expect(Request, [Done](const FBeaconBoxAnswer& Answer)
	{
		const FBeaconBoxResult Result = Answer.Result();
		const FBeaconBoxReported Reported = BeaconBoxJson::ReadReported(*Answer.Json);
		for (const TPair<FString, FString>& Item : Reported.Refused)
		{
			// Mostly a typing mistake, or a missing item in the Studio.
			UE_LOG(LogBeaconBox, Warning, TEXT("BeaconBox did not take '%s': %s"), *Item.Key, *Item.Value);
		}
		Done.ExecuteIfBound(Result, Reported);
	});
}

void UBeaconBoxSubsystem::OnAnswer(const FBeaconBoxAnswer& Answer)
{
	switch (Answer.Kind)
	{
	case BB_EVENT_KIND_COMPLETED:
	{
		FAnswered Answered;
		if (Waiting.RemoveAndCopyValue(Answer.Request, Answered))
		{
			Answered(Answer);
		}
		break;
	}
	case BB_EVENT_KIND_JOIN_REQUESTED:
	{
		const FBeaconBoxJoinRequest Join{ BeaconBoxJson::Text(*Answer.Json, TEXT("connect")), BeaconBoxJson::Text(*Answer.Json, TEXT("server_id")),
			BeaconBoxJson::Text(*Answer.Json, TEXT("lobby_id")) };
		if (OnJoinRequested.IsBound())
		{
			OnJoinRequested.Broadcast(Join);
		}
		else
		{
			EarlyJoin = Join;
		}
		break;
	}
	case BB_EVENT_KIND_CONNECTED:
		ConnectedGameId = BeaconBoxJson::Text(*Answer.Json, TEXT("game_id"));
		ConnectedUserId = BeaconBoxJson::Text(*Answer.Json, TEXT("user_id"));
		OnConnected.Broadcast();
		break;
	case BB_EVENT_KIND_HOST_UNREACHABLE:
		UE_LOG(LogBeaconBox, Warning, TEXT("A friend could not reach this game: forward its UDP ports in the router."));
		OnHostUnreachable.Broadcast();
		break;
	case BB_EVENT_KIND_DISCONNECTED:
		bDisconnected = true;
		CurrentLobby.Reset();
		OnDisconnected.Broadcast();
		break;
	default:
		if (Answer.Kind >= BB_EVENT_KIND_LOBBY_ENTERED && Answer.Kind <= BB_EVENT_KIND_LOBBY_LEFT)
		{
			OnLobbyEvent(Answer);
		}
		break;
	}
}

void UBeaconBoxSubsystem::OnLobbyEvent(const FBeaconBoxAnswer& Answer)
{
	const FJsonObject& Json = *Answer.Json;
	switch (Answer.Kind)
	{
	case BB_EVENT_KIND_LOBBY_ENTERED:
		CurrentLobby = BeaconBoxJson::ReadLobby(Json);
		OnLobbyEntered.Broadcast(CurrentLobby.GetValue());
		OnLobbyUpdated.Broadcast();
		break;
	case BB_EVENT_KIND_LOBBY_CHANGED:
		CurrentLobby = BeaconBoxJson::ReadLobby(Json);
		OnLobbyChanged.Broadcast(CurrentLobby.GetValue());
		OnLobbyUpdated.Broadcast();
		break;
	case BB_EVENT_KIND_LOBBY_SETTINGS_CHANGED:
		if (CurrentLobby.IsSet())
		{
			CurrentLobby->Settings = BeaconBoxJson::ReadValues(Json, TEXT("settings"));
			OnLobbySettingsChanged.Broadcast(CurrentLobby.GetValue());
		}
		break;
	case BB_EVENT_KIND_LOBBY_MEMBER_JOINED:
		OnLobbyMemberJoined.Broadcast(BeaconBoxJson::ReadLobbyMember(Json));
		break;
	case BB_EVENT_KIND_LOBBY_MEMBER_VALUES_CHANGED:
	{
		FBeaconBoxLobbyMember Member{ BeaconBoxJson::Text(Json, TEXT("user_id")) };
		const FBeaconBoxLobbyMember* Known = CurrentLobby.IsSet() ? CurrentLobby->FindMember(Member.UserId) : nullptr;
		Member.GamerTag = Known != nullptr ? Known->GamerTag : FString();
		Member.Values = BeaconBoxJson::ReadValues(Json, TEXT("values"));
		OnLobbyMemberChanged.Broadcast(Member);
		break;
	}
	case BB_EVENT_KIND_LOBBY_MEMBER_LEFT:
		OnLobbyMemberLeft.Broadcast(BeaconBoxJson::Text(Json, TEXT("user_id")));
		break;
	case BB_EVENT_KIND_LOBBY_OWNER_CHANGED:
		OnLobbyOwnerChanged.Broadcast(BeaconBoxJson::Text(Json, TEXT("owner_id")));
		break;
	case BB_EVENT_KIND_LOBBY_MATCH_STARTED:
		OnLobbyMatchStarted.Broadcast({ BeaconBoxJson::Text(Json, TEXT("connect")), BeaconBoxJson::Text(Json, TEXT("server_id")),
			BeaconBoxJson::Text(Json, TEXT("lobby_id")) });
		break;
	case BB_EVENT_KIND_LOBBY_MATCH_ENDED:
		OnLobbyMatchEnded.Broadcast();
		break;
	case BB_EVENT_KIND_LOBBY_LEFT:
		CurrentLobby.Reset();
		OnLobbyLeft.Broadcast(BeaconBoxJson::Text(Json, TEXT("lobby_id")), BeaconBoxJson::LeftReason(BeaconBoxJson::Text(Json, TEXT("reason"))));
		OnLobbyUpdated.Broadcast();
		break;
	default:
		break;
	}
}

bool UBeaconBoxSubsystem::GetLobby(FBeaconBoxLobby& Lobby) const
{
	if (!CurrentLobby.IsSet())
	{
		return false;
	}
	Lobby = CurrentLobby.GetValue();
	return true;
}

bool UBeaconBoxSubsystem::IsLobbyOwner() const
{
	return CurrentLobby.IsSet() && !ConnectedUserId.IsEmpty() && CurrentLobby->OwnerId == ConnectedUserId;
}

void UBeaconBoxSubsystem::ExpectLobby(uint32 Request, const FBeaconBoxLobbyRead& Done)
{
	Expect(Request, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::ReadLobby(*Answer.Json));
	});
}

void UBeaconBoxSubsystem::CreateLobby(int32 MaxMembers, EBeaconBoxLobbyPrivacy Privacy, const TMap<FString, FString>& Settings, FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_create_lobby(TCHAR_TO_UTF8(*BeaconBoxJson::WriteNewLobby(MaxMembers, Privacy, Settings))) : 0, Done);
}

void UBeaconBoxSubsystem::JoinLobby(const FString& LobbyId, FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_join_lobby(TCHAR_TO_UTF8(*LobbyId)) : 0, Done);
}

void UBeaconBoxSubsystem::LeaveLobby(FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_leave_lobby() : 0, Done);
}

void UBeaconBoxSubsystem::SetLobbySettings(const TMap<FString, FString>& Settings, TOptional<EBeaconBoxLobbyPrivacy> Privacy, int32 MaxMembers, FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_set_lobby_settings(TCHAR_TO_UTF8(*BeaconBoxJson::WriteLobbySettings(Settings, Privacy, MaxMembers))) : 0, Done);
}

void UBeaconBoxSubsystem::SetMemberValues(const TMap<FString, FString>& Values, FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_set_member_values(TCHAR_TO_UTF8(*BeaconBoxJson::Write(Values))) : 0, Done);
}

void UBeaconBoxSubsystem::KickMember(const FString& UserId, FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_kick_member(TCHAR_TO_UTF8(*UserId)) : 0, Done);
}

void UBeaconBoxSubsystem::ListLobbies(const FBeaconBoxLobbySearch& Search, FBeaconBoxLobbiesRead Done)
{
	Expect(bStarted ? bb_list_lobbies(TCHAR_TO_UTF8(*BeaconBoxJson::Write(Search))) : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		int32 Total = 0;
		const TArray<FBeaconBoxLobby> Lobbies = BeaconBoxJson::ReadLobbies(*Answer.Json, Total);
		Done.ExecuteIfBound(Answer.Result(), Lobbies, Total);
	});
}

void UBeaconBoxSubsystem::StartLobbyMatch(const FString& Connect, const FString& ServerId, bool bJoinableInMatch, FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_start_lobby_match(TCHAR_TO_UTF8(*BeaconBoxJson::WriteServerMatch(Connect, ServerId, bJoinableInMatch))) : 0, Done);
}

void UBeaconBoxSubsystem::HostLobbyMatch(int32 GamePort, int32 QueryPort, bool bJoinableInMatch, FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_start_lobby_match(TCHAR_TO_UTF8(*BeaconBoxJson::WriteHostMatch(GamePort, QueryPort, bJoinableInMatch))) : 0, Done);
}

void UBeaconBoxSubsystem::EndLobbyMatch(FBeaconBoxLobbyRead Done)
{
	ExpectLobby(bStarted ? bb_end_lobby_match() : 0, Done);
}

bool UBeaconBoxSubsystem::TakeJoinRequest(FBeaconBoxJoinRequest& Request)
{
	if (!EarlyJoin.IsSet())
	{
		return false;
	}
	Request = EarlyJoin.GetValue();
	EarlyJoin.Reset();
	return true;
}

void UBeaconBoxSubsystem::GetUser(FBeaconBoxUserRead Done)
{
	Expect(bStarted ? bb_get_user() : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::ReadUser(*Answer.Json));
	});
}

void UBeaconBoxSubsystem::SetRichPresence(const FString& Status, FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_set_rich_presence(TCHAR_TO_UTF8(*Status)) : 0, Done);
}

void UBeaconBoxSubsystem::ClearRichPresence(FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_clear_rich_presence() : 0, Done);
}

void UBeaconBoxSubsystem::SetJoinable(const FString& Connect, int32 SlotsUsed, int32 SlotsMax, bool bPassword, bool bInMatch, FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_set_joinable(TCHAR_TO_UTF8(*Connect), FMath::Max(0, SlotsUsed), FMath::Max(0, SlotsMax), bPassword, bInMatch) : 0, Done);
}

void UBeaconBoxSubsystem::HostGame(int32 GamePort, int32 QueryPort, int32 SlotsUsed, int32 SlotsMax, bool bPassword, bool bInMatch, FBeaconBoxDone Done)
{
	const auto Port = [](int32 Value) { return static_cast<uint16>(FMath::Clamp(Value, 0, MAX_uint16)); };
	ExpectDone(bStarted ? bb_host_game(Port(GamePort), Port(QueryPort), FMath::Max(0, SlotsUsed), FMath::Max(0, SlotsMax), bPassword, bInMatch) : 0, Done);
}

void UBeaconBoxSubsystem::VerifyTicket(const FString& Ticket, FBeaconBoxTicketVerified Done)
{
	Expect(bStarted ? bb_verify_ticket(TCHAR_TO_UTF8(*Ticket)) : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		FBeaconBoxResult Result = Answer.Result();
		const FBeaconBoxPlayer Player{ BeaconBoxJson::Text(*Answer.Json, TEXT("user_id")), BeaconBoxJson::Text(*Answer.Json, TEXT("gamer_tag")) };
		bool bSuspended = false;
		if (Result.IsOk() && Answer.Json->TryGetBoolField(TEXT("suspended"), bSuspended) && bSuspended)
		{
			Result = { EBeaconBoxError::Refused, TEXT("the account is suspended") };
		}
		Done.ExecuteIfBound(Result, Player);
	});
}

void UBeaconBoxSubsystem::ClearJoinable(FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_clear_joinable() : 0, Done);
}

void UBeaconBoxSubsystem::ListFriends(FBeaconBoxFriendsRead Done)
{
	Expect(bStarted ? bb_list_friends() : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::ReadFriends(*Answer.Json));
	});
}

void UBeaconBoxSubsystem::InviteFriend(const FString& UserId, FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_invite_friend(TCHAR_TO_UTF8(*UserId)) : 0, Done);
}

void UBeaconBoxSubsystem::ListServers(const FBeaconBoxServerQuery& Query, FBeaconBoxServersRead Done)
{
	Expect(bStarted ? bb_list_servers(TCHAR_TO_UTF8(*BeaconBoxJson::Write(Query))) : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		int32 Total = 0;
		const TArray<FBeaconBoxServerEntry> Servers = BeaconBoxJson::ReadServers(*Answer.Json, Total);
		Done.ExecuteIfBound(Answer.Result(), Servers, Total);
	});
}

void UBeaconBoxSubsystem::JoinServer(APlayerController* Player, const FString& Connect, const FString& ServerId, const FString& Password, FBeaconBoxDone Done)
{
	const TWeakObjectPtr<APlayerController> Weak(Player);
	GetTicket(ServerId, FBeaconBoxTicketReady::CreateWeakLambda(this, [this, Weak, Connect, Password, Done](const FBeaconBoxResult& Result, const FString& Ticket)
	{
		if (Result.Error == EBeaconBoxError::Offline)
		{
			JoinOffline(Weak, Connect, Password, Result, Done);
			return;
		}
		Done.ExecuteIfBound(Result);
		if (Result.IsOk() && Weak.IsValid())
		{
			Weak->ClientTravel(TravelUrl(Connect, Ticket, Password), TRAVEL_Absolute);
		}
	}));
}

void UBeaconBoxSubsystem::JoinOffline(TWeakObjectPtr<APlayerController> Weak, const FString& Connect, const FString& Password, const FBeaconBoxResult& Offline, FBeaconBoxDone Done)
{
	// No ticket without the internet. The BeaconBox client still knows who
	// plays, and a server on the local network may believe it.
	GetUser(FBeaconBoxUserRead::CreateWeakLambda(this, [Weak, Connect, Password, Offline, Done](const FBeaconBoxResult& Result, const FBeaconBoxUser& User)
	{
		if (!Result.IsOk() || User.UserId.IsEmpty())
		{
			Done.ExecuteIfBound(Offline);
			return;
		}
		Done.ExecuteIfBound({});
		if (Weak.IsValid())
		{
			UE_LOG(LogBeaconBox, Log, TEXT("BeaconBox is offline: joining without a ticket, for LAN play."));
			Weak->ClientTravel(BeaconBoxLogin::UnverifiedUrl(Connect, User.UserId, User.GamerTag, Password), TRAVEL_Absolute);
		}
	}));
}

void UBeaconBoxSubsystem::GetTicket(const FString& ServerId, FBeaconBoxTicketReady Done)
{
	const FTCHARToUTF8 Server(*ServerId);
	Expect(bStarted ? bb_get_ticket(ServerId.IsEmpty() ? nullptr : Server.Get()) : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::Text(*Answer.Json, TEXT("ticket")));
	});
}

FString UBeaconBoxSubsystem::TravelUrl(const FString& Connect, const FString& Ticket, const FString& Password)
{
	return BeaconBoxLogin::Url(Connect, Ticket, Password);
}

void UBeaconBoxSubsystem::UnlockAchievement(const FString& ApiName, FBeaconBoxReportDone Done)
{
	ExpectReport(bStarted ? bb_unlock_achievement(TCHAR_TO_UTF8(*ApiName)) : 0, Done);
}

void UBeaconBoxSubsystem::ReportStat(const FString& ApiName, double Value, FBeaconBoxReportDone Done)
{
	ExpectReport(bStarted ? bb_report_stat(TCHAR_TO_UTF8(*ApiName), Value) : 0, Done);
}

void UBeaconBoxSubsystem::SubmitScore(const FString& Leaderboard, int64 Score, FBeaconBoxReportDone Done)
{
	ExpectReport(bStarted ? bb_submit_score(TCHAR_TO_UTF8(*Leaderboard), Score) : 0, Done);
}

void UBeaconBoxSubsystem::ReportProgress(const FBeaconBoxReport& Report, FBeaconBoxReportDone Done)
{
	ExpectReport(bStarted ? bb_report_progress(TCHAR_TO_UTF8(*BeaconBoxJson::Write(Report))) : 0, Done);
}

void UBeaconBoxSubsystem::GetProgress(FBeaconBoxProgressRead Done)
{
	Expect(bStarted ? bb_get_progress() : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::ReadProgress(*Answer.Json));
	});
}

void UBeaconBoxSubsystem::GetLeaderboard(const FString& Leaderboard, EBeaconBoxLeaderboardRange Range, int32 Page, FBeaconBoxPlacesRead Done)
{
	Expect(bStarted ? bb_get_leaderboard(TCHAR_TO_UTF8(*Leaderboard), RangeName(Range), FMath::Max(0, Page)) : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::ReadPlaces(*Answer.Json));
	});
}

void UBeaconBoxSubsystem::CloudWrite(const FString& Path, const TArray<uint8>& Data, FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_cloud_write(TCHAR_TO_UTF8(*Path), Data.GetData(), Data.Num()) : 0, Done);
}

void UBeaconBoxSubsystem::CloudRead(const FString& Path, FBeaconBoxCloudRead Done)
{
	Expect(bStarted ? bb_cloud_read(TCHAR_TO_UTF8(*Path)) : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), Answer.Data);
	});
}

void UBeaconBoxSubsystem::CloudDelete(const FString& Path, FBeaconBoxDone Done)
{
	ExpectDone(bStarted ? bb_cloud_delete(TCHAR_TO_UTF8(*Path)) : 0, Done);
}

void UBeaconBoxSubsystem::CloudList(FBeaconBoxCloudListed Done)
{
	Expect(bStarted ? bb_cloud_list() : 0, [Done](const FBeaconBoxAnswer& Answer)
	{
		Done.ExecuteIfBound(Answer.Result(), BeaconBoxJson::ReadFiles(*Answer.Json));
	});
}
