// Copyright BeaconBox.

#include "OnlineSessionBeaconBox.h"

#include "BeaconBoxServer.h"
#include "BeaconBoxSubsystem.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSubsystemUtils.h"

namespace
{
	constexpr int32 ServersPerPage = 50;
	const TCHAR* const TagSeparator = TEXT(",");

	FString TextOf(const FOnlineSessionSettings& Settings, FName Name)
	{
		FString Text;
		Settings.Get(Name, Text);
		return Text;
	}

	FString TextOf(const FOnlineSearchSettings& Settings, FName Name)
	{
		FString Text;
		Settings.Get(Name, Text);
		return Text;
	}

	FOnlineSessionSearchResult ResultOf(const FBeaconBoxServerEntry& Server)
	{
		constexpr EOnlineDataAdvertisementType::Type Shown = EOnlineDataAdvertisementType::ViaOnlineService;
		FOnlineSessionSearchResult Result;
		Result.PingInMs = Server.Ping < 0 ? MAX_QUERY_PING : Server.Ping;
		FOnlineSession& Session = Result.Session;
		// A server belongs to nobody, but Unreal asks for an owner.
		Session.OwningUserId = FUniqueNetIdBeaconBox::Create(Server.ServerId);
		Session.OwningUserName = Server.Name;
		Session.SessionInfo = MakeShared<FOnlineSessionInfoBeaconBox>(Server.Connect(), Server.ServerId);
		Session.NumOpenPublicConnections = FMath::Max(0, Server.MaxPlayers - Server.Players);
		FOnlineSessionSettings& Settings = Session.SessionSettings;
		Settings.NumPublicConnections = Server.MaxPlayers;
		Settings.bIsDedicated = true;
		Settings.bShouldAdvertise = true;
		Settings.bAllowJoinInProgress = true;
		Settings.Set(SETTING_MAPNAME, Server.Map, Shown);
		Settings.Set(SETTING_GAMEMODE, Server.Mode, Shown);
		Settings.Set(SETTING_BEACONBOX_NAME, Server.Name, Shown);
		Settings.Set(SETTING_BEACONBOX_REGION, Server.Region, Shown);
		Settings.Set(SETTING_BEACONBOX_TAGS, FString::Join(Server.Tags, TagSeparator), Shown);
		Settings.Set(SETTING_BEACONBOX_PASSWORD_PROTECTED, Server.bPasswordProtected, Shown);
		return Result;
	}

	const FOnlineSessionInfoBeaconBox* InfoIn(const FOnlineSession& Session)
	{
		return Session.SessionInfo.IsValid() && Session.SessionInfo->IsValid() ? static_cast<const FOnlineSessionInfoBeaconBox*>(Session.SessionInfo.Get()) : nullptr;
	}

	/** The settings that others see, as a lobby's texts. */
	TMap<FString, FString> LobbySettingsOf(const FOnlineSessionSettings& Settings)
	{
		TMap<FString, FString> Texts;
		for (const TPair<FName, FOnlineSessionSetting>& Setting : Settings.Settings)
		{
			if (Setting.Value.AdvertisementType >= EOnlineDataAdvertisementType::ViaOnlineService)
			{
				Texts.Add(Setting.Key.ToString(), Setting.Value.Data.ToString());
			}
		}
		return Texts;
	}

	void SetLobbySettings(FOnlineSessionSettings& Settings, const TMap<FString, FString>& Texts)
	{
		for (const TPair<FString, FString>& Text : Texts)
		{
			Settings.Set(FName(*Text.Key), Text.Value, EOnlineDataAdvertisementType::ViaOnlineService);
		}
	}

	EBeaconBoxLobbyPrivacy PrivacyOf(const FOnlineSessionSettings& Settings)
	{
		if (Settings.bShouldAdvertise && !Settings.bAllowJoinViaPresenceFriendsOnly)
		{
			return EBeaconBoxLobbyPrivacy::Public;
		}
		return Settings.bAllowJoinViaPresence || Settings.bAllowJoinViaPresenceFriendsOnly ? EBeaconBoxLobbyPrivacy::Friends : EBeaconBoxLobbyPrivacy::Invited;
	}

	/** Search settings that are not a lobby's settings. */
	bool IsSearchOption(FName Name)
	{
		static const TSet<FName> Options{ SEARCH_LOBBIES, SEARCH_DEDICATED_ONLY, SEARCH_EMPTY_SERVERS_ONLY, SEARCH_NONEMPTY_SERVERS_ONLY,
			SEARCH_SECURE_SERVERS_ONLY, SEARCH_MINSLOTSAVAILABLE, SEARCH_EXCLUDE_UNIQUEIDS, SEARCH_USER, SEARCH_KEYWORDS,
			SEARCH_MATCHMAKING_QUEUE, SEARCH_SWITCH_SELECTION_METHOD, FName(TEXT("PRESENCESEARCH")) };
		return Options.Contains(Name);
	}

	FOnlineSessionSearchResult ResultOf(const FBeaconBoxLobby& Lobby)
	{
		FOnlineSessionSearchResult Result;
		Result.PingInMs = 0;
		FOnlineSession& Session = Result.Session;
		Session.OwningUserId = FUniqueNetIdBeaconBox::Create(Lobby.OwnerId);
		const FBeaconBoxLobbyMember* Owner = Lobby.FindMember(Lobby.OwnerId);
		Session.OwningUserName = Owner != nullptr ? Owner->GamerTag : FString();
		const TSharedRef<FOnlineSessionInfoBeaconBox> Info = MakeShared<FOnlineSessionInfoBeaconBox>(FString(), Lobby.LobbyId);
		Info->LobbyId = Lobby.LobbyId;
		Session.SessionInfo = Info;
		Session.NumOpenPublicConnections = FMath::Max(0, Lobby.MaxMembers - Lobby.Members.Num());
		FOnlineSessionSettings& Settings = Session.SessionSettings;
		Settings.NumPublicConnections = Lobby.MaxMembers;
		Settings.bUseLobbiesIfAvailable = true;
		Settings.bUsesPresence = true;
		Settings.bShouldAdvertise = Lobby.Privacy == EBeaconBoxLobbyPrivacy::Public;
		Settings.bAllowJoinInProgress = !Lobby.bInMatch || Lobby.bJoinableInMatch;
		SetLobbySettings(Settings, Lobby.Settings);
		return Result;
	}
}

FOnlineSessionInfoBeaconBox::FOnlineSessionInfoBeaconBox(const FString& InConnect, const FString& InServerId)
	: Connect(InConnect)
	, ServerId(FUniqueNetIdBeaconBox::Create(InServerId))
{
}

FOnlineSessionBeaconBox::FOnlineSessionBeaconBox(FOnlineSubsystemBeaconBox& InSubsystem, const FOnlineIdentityBeaconBoxRef& InIdentity)
	: Subsystem(InSubsystem)
	, Identity(InIdentity)
{
}

const FNamedOnlineSession* FOnlineSessionBeaconBox::Find(FName SessionName) const
{
	const TSharedRef<FNamedOnlineSession>* Found = Sessions.FindByPredicate([SessionName](const TSharedRef<FNamedOnlineSession>& Session) { return Session->SessionName == SessionName; });
	return Found != nullptr ? &Found->Get() : nullptr;
}

FNamedOnlineSession* FOnlineSessionBeaconBox::GetNamedSession(FName SessionName)
{
	if (IsLan(SessionName))
	{
		IOnlineSessionPtr Null = Lan();
		return Null.IsValid() ? Null->GetNamedSession(SessionName) : nullptr;
	}
	return const_cast<FNamedOnlineSession*>(Find(SessionName));
}

FNamedOnlineSession* FOnlineSessionBeaconBox::AddNamedSession(FName SessionName, const FOnlineSessionSettings& SessionSettings)
{
	return &Sessions.Add_GetRef(MakeShared<FNamedOnlineSession>(SessionName, SessionSettings)).Get();
}

FNamedOnlineSession* FOnlineSessionBeaconBox::AddNamedSession(FName SessionName, const FOnlineSession& Session)
{
	return &Sessions.Add_GetRef(MakeShared<FNamedOnlineSession>(SessionName, Session)).Get();
}

void FOnlineSessionBeaconBox::RemoveNamedSession(FName SessionName)
{
	Sessions.RemoveAll([SessionName](const TSharedRef<FNamedOnlineSession>& Session) { return Session->SessionName == SessionName; });
}

FUniqueNetIdPtr FOnlineSessionBeaconBox::CreateSessionIdFromString(const FString& SessionIdStr)
{
	return SessionIdStr.IsEmpty() ? nullptr : FUniqueNetIdPtr(FUniqueNetIdBeaconBox::Create(SessionIdStr));
}

bool FOnlineSessionBeaconBox::HasPresenceSession()
{
	return Sessions.ContainsByPredicate([](const TSharedRef<FNamedOnlineSession>& Session) { return Session->SessionSettings.bUsesPresence; });
}

EOnlineSessionState::Type FOnlineSessionBeaconBox::GetSessionState(FName SessionName) const
{
	if (IsLan(SessionName))
	{
		IOnlineSessionPtr Null = Lan();
		return Null.IsValid() ? Null->GetSessionState(SessionName) : EOnlineSessionState::NoSession;
	}
	const FNamedOnlineSession* Session = Find(SessionName);
	return Session != nullptr ? Session->SessionState : EOnlineSessionState::NoSession;
}

FBeaconBoxServerInfo FOnlineSessionBeaconBox::InfoOf(const FOnlineSessionSettings& Settings) const
{
	FBeaconBoxServerInfo Info;
	Info.Name = TextOf(Settings, SETTING_BEACONBOX_NAME);
	Info.Region = TextOf(Settings, SETTING_BEACONBOX_REGION);
	Info.Map = TextOf(Settings, SETTING_MAPNAME);
	Info.Mode = TextOf(Settings, SETTING_GAMEMODE);
	Info.Password = TextOf(Settings, SETTING_BEACONBOX_PASSWORD);
	TextOf(Settings, SETTING_BEACONBOX_TAGS).ParseIntoArray(Info.Tags, TagSeparator);
	Info.MaxPlayers = Settings.NumPublicConnections + Settings.NumPrivateConnections;
	const FString NetVersion = TextOf(Settings, SETTING_BEACONBOX_NETVERSION);
	Info.NetVersion = NetVersion.IsEmpty() ? Info.NetVersion : NetVersion;
	Info.GamePort = GetPortFromNetDriver(Subsystem.GetInstanceName());
	// 0: the system picks a free one.
	Info.QueryPort = Info.GamePort == 0 ? 0 : Info.GamePort + 1;
	return Info;
}

bool FOnlineSessionBeaconBox::IsLobby(const FOnlineSession& Session)
{
	const FOnlineSessionInfoBeaconBox* Info = InfoIn(Session);
	return Info != nullptr && !Info->LobbyId.IsEmpty();
}

FNamedOnlineSession* FOnlineSessionBeaconBox::LobbySession()
{
	const TSharedRef<FNamedOnlineSession>* Found = Sessions.FindByPredicate([](const TSharedRef<FNamedOnlineSession>& Session) { return IsLobby(*Session); });
	return Found != nullptr ? &Found->Get() : nullptr;
}

bool FOnlineSessionBeaconBox::CreateLobby(FName SessionName, const FOnlineSessionSettings& Settings)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || Find(SessionName) != nullptr || LobbySession() != nullptr)
	{
		UE_LOG_ONLINE_SESSION(Warning, TEXT("No lobby '%s': BeaconBox is missing, or there is a session already"), *SessionName.ToString());
		TriggerOnCreateSessionCompleteDelegates(SessionName, false);
		return false;
	}
	FNamedOnlineSession* Session = AddNamedSession(SessionName, Settings);
	Session->SessionState = EOnlineSessionState::Creating;
	Session->bHosting = true;
	LobbySettingsSeen = LobbySettingsOf(Settings);
	Session->LocalOwnerId = Identity->MyId();
	const int32 MaxMembers = Settings.NumPublicConnections + Settings.NumPrivateConnections;
	BeaconBox->CreateLobby(MaxMembers, PrivacyOf(Settings), LobbySettingsOf(Settings), FBeaconBoxLobbyRead::CreateSPLambda(this, [this, SessionName](const FBeaconBoxResult& Result, const FBeaconBoxLobby& Lobby)
	{
		FNamedOnlineSession* Created = GetNamedSession(SessionName);
		if (Created == nullptr)
		{
			return;
		}
		if (!Result.IsOk())
		{
			UE_LOG_ONLINE_SESSION(Warning, TEXT("No lobby '%s': %s"), *SessionName.ToString(), *Result.Message);
			RemoveNamedSession(SessionName);
			TriggerOnCreateSessionCompleteDelegates(SessionName, false);
			return;
		}
		const TSharedRef<FOnlineSessionInfoBeaconBox> Info = MakeShared<FOnlineSessionInfoBeaconBox>(FString(), Lobby.LobbyId);
		Info->LobbyId = Lobby.LobbyId;
		Created->SessionInfo = Info;
		Created->SessionState = EOnlineSessionState::Pending;
		Created->NumOpenPublicConnections = FMath::Max(0, Lobby.MaxMembers - Lobby.Members.Num());
		TriggerOnCreateSessionCompleteDelegates(SessionName, true);
	}));
	return true;
}

bool FOnlineSessionBeaconBox::FindLobbies(const TSharedRef<FOnlineSessionSearch>& SearchSettings)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || Search.IsValid())
	{
		return false;
	}
	FBeaconBoxLobbySearch Query;
	for (const TPair<FName, FOnlineSessionSearchParam>& Param : SearchSettings->QuerySettings.SearchParams)
	{
		if (!IsSearchOption(Param.Key) && Param.Value.ComparisonOp == EOnlineComparisonOp::Equals)
		{
			Query.Settings.Add(Param.Key.ToString(), Param.Value.Data.ToString());
		}
	}
	int32 FreePlaces = 0;
	Query.bWithSpace = SearchSettings->QuerySettings.Get(SEARCH_MINSLOTSAVAILABLE, FreePlaces) && FreePlaces > 0;
	Search = SearchSettings;
	SearchSettings->SearchResults.Reset();
	SearchSettings->SearchState = EOnlineAsyncTaskState::InProgress;
	const int32 Most = SearchSettings->MaxSearchResults > 0 ? SearchSettings->MaxSearchResults : MAX_int32;
	BeaconBox->ListLobbies(Query, FBeaconBoxLobbiesRead::CreateSPLambda(this, [this, SearchSettings, Most](const FBeaconBoxResult& Result, const TArray<FBeaconBoxLobby>& Lobbies, int32)
	{
		if (Search != SearchSettings)
		{
			return;
		}
		Search.Reset();
		for (const FBeaconBoxLobby& Lobby : Lobbies)
		{
			if (SearchSettings->SearchResults.Num() < Most)
			{
				SearchSettings->SearchResults.Add(ResultOf(Lobby));
			}
		}
		SearchSettings->SearchState = Result.IsOk() ? EOnlineAsyncTaskState::Done : EOnlineAsyncTaskState::Failed;
		TriggerOnFindSessionsCompleteDelegates(Result.IsOk());
	}));
	return true;
}

bool FOnlineSessionBeaconBox::JoinLobby(FName SessionName, const FOnlineSessionSearchResult& DesiredSession)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	const FOnlineSessionInfoBeaconBox* Info = InfoIn(DesiredSession.Session);
	if (Find(SessionName) != nullptr || LobbySession() != nullptr || Info == nullptr || BeaconBox == nullptr)
	{
		TriggerOnJoinSessionCompleteDelegates(SessionName, Find(SessionName) != nullptr || LobbySession() != nullptr ? EOnJoinSessionCompleteResult::AlreadyInSession : EOnJoinSessionCompleteResult::SessionDoesNotExist);
		return false;
	}
	FNamedOnlineSession* Session = AddNamedSession(SessionName, DesiredSession.Session);
	Session->SessionState = EOnlineSessionState::Creating;
	Session->HostingPlayerNum = INDEX_NONE;
	Session->LocalOwnerId = Identity->MyId();
	const TSharedRef<FOnlineSessionInfoBeaconBox> Mine = MakeShared<FOnlineSessionInfoBeaconBox>(*Info);
	Session->SessionInfo = Mine;
	LobbySettingsSeen = LobbySettingsOf(DesiredSession.Session.SessionSettings);
	BeaconBox->JoinLobby(Info->LobbyId, FBeaconBoxLobbyRead::CreateSPLambda(this, [this, SessionName, Mine](const FBeaconBoxResult& Result, const FBeaconBoxLobby&)
	{
		FNamedOnlineSession* Joined = GetNamedSession(SessionName);
		if (Joined == nullptr || Joined->SessionInfo != Mine)
		{
			return;
		}
		if (!Result.IsOk())
		{
			UE_LOG_ONLINE_SESSION(Warning, TEXT("Not in the lobby: %s"), *Result.Message);
			RemoveNamedSession(SessionName);
			const bool bFull = Result.Message.Contains(TEXT("full"));
			TriggerOnJoinSessionCompleteDelegates(SessionName, bFull ? EOnJoinSessionCompleteResult::SessionIsFull : EOnJoinSessionCompleteResult::UnknownError);
			return;
		}
		Joined->SessionState = EOnlineSessionState::Pending;
		TriggerOnJoinSessionCompleteDelegates(SessionName, EOnJoinSessionCompleteResult::Success);
	}));
	return true;
}

void FOnlineSessionBeaconBox::ListenToLobby()
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox != nullptr && !bLobbyListened)
	{
		bLobbyListened = true;
		BeaconBox->OnLobbyUpdated.AddSP(this, &FOnlineSessionBeaconBox::SyncLobby);
	}
}

void FOnlineSessionBeaconBox::SyncLobby()
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	FNamedOnlineSession* Session = LobbySession();
	if (BeaconBox == nullptr || Session == nullptr || Session->SessionState == EOnlineSessionState::Creating)
	{
		return;
	}
	const FName SessionName = Session->SessionName;
	FBeaconBoxLobby Lobby;
	if (!BeaconBox->GetLobby(Lobby) || Lobby.LobbyId != InfoIn(*Session)->LobbyId)
	{
		// Kicked, idle, or the game left it in another way.
		RemoveNamedSession(SessionName);
		TriggerOnDestroySessionCompleteDelegates(SessionName, true);
		return;
	}
	if (!LobbySettingsSeen.OrderIndependentCompareEqual(Lobby.Settings))
	{
		LobbySettingsSeen = Lobby.Settings;
		SetLobbySettings(Session->SessionSettings, Lobby.Settings);
		TriggerOnSessionSettingsUpdatedDelegates(SessionName, Session->SessionSettings);
	}
	TArray<FUniqueNetIdRef> Gone = Session->RegisteredPlayers;
	for (const FBeaconBoxLobbyMember& Member : Lobby.Members)
	{
		const FUniqueNetIdRef Id = FUniqueNetIdBeaconBox::Create(Member.UserId);
		if (Gone.RemoveAll([&Id](const FUniqueNetIdRef& Other) { return *Other == *Id; }) == 0)
		{
			Session->RegisteredPlayers.Add(Id);
			TriggerOnSessionParticipantJoinedDelegates(SessionName, *Id);
		}
	}
	for (const FUniqueNetIdRef& Id : Gone)
	{
		Session->RegisteredPlayers.RemoveAll([&Id](const FUniqueNetIdRef& Other) { return *Other == *Id; });
		TriggerOnSessionParticipantLeftDelegates(SessionName, *Id, EOnSessionParticipantLeftReason::Left);
	}
	Session->bHosting = Lobby.OwnerId == BeaconBox->GetUserId();
	Session->OwningUserId = FUniqueNetIdBeaconBox::Create(Lobby.OwnerId);
	Session->SessionSettings.NumPublicConnections = Lobby.MaxMembers;
	Session->NumOpenPublicConnections = FMath::Max(0, Lobby.MaxMembers - Lobby.Members.Num());
	Session->SessionState = Lobby.bInMatch ? EOnlineSessionState::InProgress : EOnlineSessionState::Pending;
}

bool FOnlineSessionBeaconBox::CreateSession(int32 HostingPlayerNum, FName SessionName, const FOnlineSessionSettings& NewSessionSettings)
{
	if (NewSessionSettings.bIsLANMatch)
	{
		return CreateLan(HostingPlayerNum, SessionName, NewSessionSettings);
	}
	if (NewSessionSettings.bUseLobbiesIfAvailable && !Subsystem.IsDedicated())
	{
		return CreateLobby(SessionName, NewSessionSettings);
	}
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	FBeaconBoxResult Result{ EBeaconBoxError::Unsupported, TEXT("the BeaconBox server part is missing") };
	if (Find(SessionName) != nullptr)
	{
		Result.Message = TEXT("there is a session of this name");
	}
	else if (Server != nullptr && Server->IsRunning())
	{
		Result = Server->Update(InfoOf(NewSessionSettings));
	}
	else if (Server != nullptr && !Subsystem.IsDedicated())
	{
		// The player's own game: a listen server for friends.
		Result = Server->StartListen(InfoOf(NewSessionSettings));
	}
	else if (Server != nullptr)
	{
		const bool bKey = !FPlatformMisc::GetEnvironmentVariable(TEXT("BEACONBOX_SERVER_KEY")).IsEmpty();
		const FBeaconBoxServerInfo Info = InfoOf(NewSessionSettings);
		Result = bKey ? Server->Start(Info) : Server->StartUnlisted(Info);
	}
	if (Result.IsOk())
	{
		FNamedOnlineSession* Session = AddNamedSession(SessionName, NewSessionSettings);
		Session->SessionState = EOnlineSessionState::Pending;
		Session->bHosting = true;
		Session->NumOpenPublicConnections = NewSessionSettings.NumPublicConnections;
		Session->NumOpenPrivateConnections = NewSessionSettings.NumPrivateConnections;
	}
	UE_CLOG_ONLINE_SESSION(!Result.IsOk(), Warning, TEXT("No session '%s': %s"), *SessionName.ToString(), *Result.Message);
	TriggerOnCreateSessionCompleteDelegates(SessionName, Result.IsOk());
	return Result.IsOk();
}

bool FOnlineSessionBeaconBox::CreateSession(const FUniqueNetId&, FName SessionName, const FOnlineSessionSettings& NewSessionSettings)
{
	return CreateSession(0, SessionName, NewSessionSettings);
}

bool FOnlineSessionBeaconBox::StartSession(FName SessionName)
{
	if (IsLan(SessionName))
	{
		return Lan()->StartSession(SessionName);
	}
	FNamedOnlineSession* Session = GetNamedSession(SessionName);
	if (Session != nullptr && IsLobby(*Session) && Session->bHosting && Session->SessionState == EOnlineSessionState::Pending)
	{
		// The owner's game, a listen server, hosts the match.
		UBeaconBoxServer* Server = UBeaconBoxServer::Get();
		const int32 Port = GetPortFromNetDriver(Subsystem.GetInstanceName());
		const int32 QueryPort = Server != nullptr && Server->IsRunning() ? Server->GetQueryPort() : Port + 1;
		Session->SessionState = EOnlineSessionState::Starting;
		UBeaconBoxSubsystem::Get()->HostLobbyMatch(Port, QueryPort, Session->SessionSettings.bAllowJoinInProgress, FBeaconBoxLobbyRead::CreateSPLambda(this, [this, SessionName](const FBeaconBoxResult& Result, const FBeaconBoxLobby&)
		{
			FNamedOnlineSession* Started = GetNamedSession(SessionName);
			if (Started != nullptr)
			{
				Started->SessionState = Result.IsOk() ? EOnlineSessionState::InProgress : EOnlineSessionState::Pending;
			}
			UE_CLOG_ONLINE_SESSION(!Result.IsOk(), Warning, TEXT("The lobby's match did not start: %s"), *Result.Message);
			TriggerOnStartSessionCompleteDelegates(SessionName, Result.IsOk());
		}));
		return true;
	}
	const bool bStarted = Session != nullptr && (Session->SessionState == EOnlineSessionState::Pending || Session->SessionState == EOnlineSessionState::Ended);
	if (bStarted)
	{
		Session->SessionState = EOnlineSessionState::InProgress;
		UBeaconBoxServer* Server = UBeaconBoxServer::Get();
		if (Session->bHosting && !Session->SessionSettings.bAllowJoinInProgress && Server != nullptr)
		{
			// Friends see Match in progress until the session ends.
			Server->SetInMatch(true);
		}
	}
	TriggerOnStartSessionCompleteDelegates(SessionName, bStarted);
	return bStarted;
}

bool FOnlineSessionBeaconBox::UpdateSession(FName SessionName, FOnlineSessionSettings& UpdatedSessionSettings, bool bShouldRefreshOnlineData)
{
	if (IsLan(SessionName))
	{
		return Lan()->UpdateSession(SessionName, UpdatedSessionSettings, bShouldRefreshOnlineData);
	}
	FNamedOnlineSession* Session = GetNamedSession(SessionName);
	bool bUpdated = Session != nullptr;
	if (bUpdated)
	{
		Session->SessionSettings = UpdatedSessionSettings;
		if (IsLobby(*Session))
		{
			if (Session->bHosting)
			{
				UBeaconBoxSubsystem::Get()->SetLobbySettings(LobbySettingsOf(UpdatedSessionSettings), PrivacyOf(UpdatedSessionSettings),
					UpdatedSessionSettings.NumPublicConnections + UpdatedSessionSettings.NumPrivateConnections);
			}
		}
		else if (Session->bHosting && bShouldRefreshOnlineData)
		{
			bUpdated = UBeaconBoxServer::Get()->Update(InfoOf(UpdatedSessionSettings)).IsOk();
		}
	}
	TriggerOnUpdateSessionCompleteDelegates(SessionName, bUpdated);
	return bUpdated;
}

bool FOnlineSessionBeaconBox::EndSession(FName SessionName)
{
	if (IsLan(SessionName))
	{
		return Lan()->EndSession(SessionName);
	}
	FNamedOnlineSession* Session = GetNamedSession(SessionName);
	const bool bEnded = Session != nullptr && Session->SessionState == EOnlineSessionState::InProgress;
	if (bEnded && IsLobby(*Session))
	{
		// Back in the lobby, ready for the next match.
		Session->SessionState = EOnlineSessionState::Pending;
		if (Session->bHosting)
		{
			UBeaconBoxSubsystem::Get()->EndLobbyMatch();
		}
	}
	else if (bEnded)
	{
		Session->SessionState = EOnlineSessionState::Ended;
		UBeaconBoxServer* Server = UBeaconBoxServer::Get();
		if (Session->bHosting && Server != nullptr)
		{
			Server->SetInMatch(false);
		}
	}
	TriggerOnEndSessionCompleteDelegates(SessionName, bEnded);
	return bEnded;
}

bool FOnlineSessionBeaconBox::DestroySession(FName SessionName, const FOnDestroySessionCompleteDelegate& CompletionDelegate)
{
	if (IsLan(SessionName))
	{
		return Lan()->DestroySession(SessionName, CompletionDelegate);
	}
	const FNamedOnlineSession* Session = Find(SessionName);
	const bool bFound = Session != nullptr;
	if (bFound && IsLobby(*Session))
	{
		UBeaconBoxSubsystem::Get()->LeaveLobby();
		RemoveNamedSession(SessionName);
	}
	else if (bFound)
	{
		UBeaconBoxServer* Server = UBeaconBoxServer::Get();
		if (Session->bHosting && Server != nullptr)
		{
			Server->Stop();
		}
		RemoveNamedSession(SessionName);
	}
	CompletionDelegate.ExecuteIfBound(SessionName, bFound);
	TriggerOnDestroySessionCompleteDelegates(SessionName, bFound);
	return bFound;
}

bool FOnlineSessionBeaconBox::IsPlayerInSession(FName SessionName, const FUniqueNetId& UniqueId)
{
	if (IsLan(SessionName))
	{
		return Lan()->IsPlayerInSession(SessionName, UniqueId);
	}
	const FNamedOnlineSession* Session = Find(SessionName);
	return Session != nullptr && Session->RegisteredPlayers.ContainsByPredicate([&UniqueId](const FUniqueNetIdRef& Player) { return *Player == UniqueId; });
}

bool FOnlineSessionBeaconBox::StartMatchmaking(const TArray<FUniqueNetIdRef>&, FName SessionName, const FOnlineSessionSettings&, TSharedRef<FOnlineSessionSearch>&)
{
	TriggerOnMatchmakingCompleteDelegates(SessionName, false);
	return false;
}

bool FOnlineSessionBeaconBox::CancelMatchmaking(int32, FName SessionName)
{
	TriggerOnCancelMatchmakingCompleteDelegates(SessionName, false);
	return false;
}

bool FOnlineSessionBeaconBox::CancelMatchmaking(const FUniqueNetId&, FName SessionName)
{
	return CancelMatchmaking(0, SessionName);
}

bool FOnlineSessionBeaconBox::FindSessions(int32 SearchingPlayerNum, const TSharedRef<FOnlineSessionSearch>& SearchSettings)
{
	if (SearchSettings->bIsLanQuery)
	{
		return FindLan(SearchingPlayerNum, SearchSettings);
	}
	bool bLobbies = false;
	if (SearchSettings->QuerySettings.Get(SEARCH_LOBBIES, bLobbies) && bLobbies)
	{
		return FindLobbies(SearchSettings);
	}
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || Search.IsValid())
	{
		return false;
	}
	const FOnlineSearchSettings& Wanted = SearchSettings->QuerySettings;
	FBeaconBoxServerQuery Query;
	Query.Map = TextOf(Wanted, SETTING_MAPNAME);
	Query.Mode = TextOf(Wanted, SETTING_GAMEMODE);
	Query.Name = TextOf(Wanted, SETTING_BEACONBOX_NAME);
	Query.Region = TextOf(Wanted, SETTING_BEACONBOX_REGION);
	Query.NetVersion = TextOf(Wanted, SETTING_BEACONBOX_NETVERSION);
	TextOf(Wanted, SETTING_BEACONBOX_TAGS).ParseIntoArray(Query.Tags, TagSeparator);
	int32 FreePlaces = 0;
	Query.bNotFull = Wanted.Get(SEARCH_MINSLOTSAVAILABLE, FreePlaces) && FreePlaces > 0;
	Wanted.Get(SEARCH_NONEMPTY_SERVERS_ONLY, Query.bNotEmpty);
	bool bProtected = true;
	Query.bNoPassword = Wanted.Get(SETTING_BEACONBOX_PASSWORD_PROTECTED, bProtected) && !bProtected;
	Query.bRefresh = true;

	Search = SearchSettings;
	SearchSettings->SearchResults.Reset();
	SearchSettings->SearchState = EOnlineAsyncTaskState::InProgress;
	const int32 Most = SearchSettings->MaxSearchResults > 0 ? FMath::Min(SearchSettings->MaxSearchResults, ServersPerPage) : ServersPerPage;
	BeaconBox->ListServers(Query, FBeaconBoxServersRead::CreateSPLambda(this, [this, SearchSettings, FreePlaces, Most](const FBeaconBoxResult& Result, const TArray<FBeaconBoxServerEntry>& Servers, int32)
	{
		if (Search != SearchSettings)
		{
			// Cancelled.
			return;
		}
		Search.Reset();
		for (const FBeaconBoxServerEntry& Server : Servers)
		{
			if (SearchSettings->SearchResults.Num() < Most && Server.MaxPlayers - Server.Players >= FreePlaces)
			{
				SearchSettings->SearchResults.Add(ResultOf(Server));
			}
		}
		SearchSettings->SearchState = Result.IsOk() ? EOnlineAsyncTaskState::Done : EOnlineAsyncTaskState::Failed;
		TriggerOnFindSessionsCompleteDelegates(Result.IsOk());
	}));
	return true;
}

bool FOnlineSessionBeaconBox::FindSessions(const FUniqueNetId&, const TSharedRef<FOnlineSessionSearch>& SearchSettings)
{
	return FindSessions(0, SearchSettings);
}

bool FOnlineSessionBeaconBox::FindSessionById(const FUniqueNetId&, const FUniqueNetId& SessionId, const FUniqueNetId&, const FOnSingleSessionResultCompleteDelegate& CompletionDelegate)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr)
	{
		return false;
	}
	BeaconBox->ListServers(FBeaconBoxServerQuery(), FBeaconBoxServersRead::CreateLambda([Wanted = SessionId.ToString(), CompletionDelegate](const FBeaconBoxResult&, const TArray<FBeaconBoxServerEntry>& Servers, int32)
	{
		const FBeaconBoxServerEntry* Found = Servers.FindByPredicate([&Wanted](const FBeaconBoxServerEntry& Server) { return Server.ServerId == Wanted; });
		CompletionDelegate.ExecuteIfBound(0, Found != nullptr, Found != nullptr ? ResultOf(*Found) : FOnlineSessionSearchResult());
	}));
	return true;
}

bool FOnlineSessionBeaconBox::CancelFindSessions()
{
	if (bLanSearch)
	{
		return Lan()->CancelFindSessions();
	}
	const bool bSearching = Search.IsValid();
	if (bSearching)
	{
		Search->SearchState = EOnlineAsyncTaskState::Failed;
		Search.Reset();
	}
	TriggerOnCancelFindSessionsCompleteDelegates(bSearching);
	return bSearching;
}

bool FOnlineSessionBeaconBox::PingSearchResults(const FOnlineSessionSearchResult&)
{
	// The results hold pings already.
	TriggerOnPingSearchResultsCompleteDelegates(false);
	return false;
}

bool FOnlineSessionBeaconBox::Join(FName SessionName, const FOnlineSessionSearchResult& DesiredSession)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	const FOnlineSessionInfoBeaconBox* Info = InfoIn(DesiredSession.Session);
	if (Find(SessionName) != nullptr || Info == nullptr || BeaconBox == nullptr)
	{
		TriggerOnJoinSessionCompleteDelegates(SessionName, Find(SessionName) != nullptr ? EOnJoinSessionCompleteResult::AlreadyInSession : EOnJoinSessionCompleteResult::SessionDoesNotExist);
		return false;
	}
	FNamedOnlineSession* Session = AddNamedSession(SessionName, DesiredSession.Session);
	Session->SessionState = EOnlineSessionState::Creating;
	Session->HostingPlayerNum = INDEX_NONE;
	Session->LocalOwnerId = Identity->MyId();
	// An own copy: the search result stays as it is.
	const TSharedRef<FOnlineSessionInfoBeaconBox> Mine = MakeShared<FOnlineSessionInfoBeaconBox>(*Info);
	Session->SessionInfo = Mine;
	const FString Password = TextOf(DesiredSession.Session.SessionSettings, SETTING_BEACONBOX_PASSWORD);
	BeaconBox->GetTicket(Info->ServerId->ToString(), FBeaconBoxTicketReady::CreateSPLambda(this, [this, SessionName, Mine, Password](const FBeaconBoxResult& Result, const FString& Ticket)
	{
		FNamedOnlineSession* Joined = GetNamedSession(SessionName);
		if (Joined == nullptr || Joined->SessionInfo != Mine)
		{
			// Left again meanwhile.
			return;
		}
		if (!Result.IsOk())
		{
			UE_LOG_ONLINE_SESSION(Warning, TEXT("No ticket: %s"), *Result.Message);
			RemoveNamedSession(SessionName);
			TriggerOnJoinSessionCompleteDelegates(SessionName, EOnJoinSessionCompleteResult::CouldNotRetrieveAddress);
			return;
		}
		Mine->TravelUrl = UBeaconBoxSubsystem::TravelUrl(Mine->Connect, Ticket, Password);
		Joined->SessionState = EOnlineSessionState::Pending;
		TriggerOnJoinSessionCompleteDelegates(SessionName, EOnJoinSessionCompleteResult::Success);
	}));
	return true;
}

bool FOnlineSessionBeaconBox::JoinSession(int32 LocalUserNum, FName SessionName, const FOnlineSessionSearchResult& DesiredSession)
{
	if (IsLanResult(DesiredSession))
	{
		return JoinLan(LocalUserNum, SessionName, DesiredSession);
	}
	return IsLobby(DesiredSession.Session) ? JoinLobby(SessionName, DesiredSession) : Join(SessionName, DesiredSession);
}

bool FOnlineSessionBeaconBox::JoinSession(const FUniqueNetId&, FName SessionName, const FOnlineSessionSearchResult& DesiredSession)
{
	return JoinSession(0, SessionName, DesiredSession);
}

bool FOnlineSessionBeaconBox::FindFriendSession(int32 LocalUserNum, const FUniqueNetId&)
{
	TriggerOnFindFriendSessionCompleteDelegates(LocalUserNum, false, {});
	return false;
}

bool FOnlineSessionBeaconBox::FindFriendSession(const FUniqueNetId&, const FUniqueNetId& Friend)
{
	return FindFriendSession(0, Friend);
}

bool FOnlineSessionBeaconBox::FindFriendSession(const FUniqueNetId&, const TArray<FUniqueNetIdRef>&)
{
	TriggerOnFindFriendSessionCompleteDelegates(0, false, {});
	return false;
}

bool FOnlineSessionBeaconBox::SendSessionInviteToFriend(int32, FName, const FUniqueNetId& Friend)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !BeaconBox->IsAvailable())
	{
		return false;
	}
	BeaconBox->InviteFriend(Friend.ToString());
	return true;
}

bool FOnlineSessionBeaconBox::SendSessionInviteToFriend(const FUniqueNetId&, FName SessionName, const FUniqueNetId& Friend)
{
	return SendSessionInviteToFriend(0, SessionName, Friend);
}

bool FOnlineSessionBeaconBox::SendSessionInviteToFriends(int32, FName SessionName, const TArray<FUniqueNetIdRef>& Friends)
{
	bool bSent = !Friends.IsEmpty();
	for (const FUniqueNetIdRef& Friend : Friends)
	{
		bSent &= SendSessionInviteToFriend(0, SessionName, *Friend);
	}
	return bSent;
}

bool FOnlineSessionBeaconBox::SendSessionInviteToFriends(const FUniqueNetId&, FName SessionName, const TArray<FUniqueNetIdRef>& Friends)
{
	return SendSessionInviteToFriends(0, SessionName, Friends);
}

bool FOnlineSessionBeaconBox::GetResolvedConnectString(FName SessionName, FString& ConnectInfo, FName PortType)
{
	if (IsLan(SessionName))
	{
		return Lan()->GetResolvedConnectString(SessionName, ConnectInfo, PortType);
	}
	const FNamedOnlineSession* Session = Find(SessionName);
	const FOnlineSessionInfoBeaconBox* Info = Session != nullptr ? InfoIn(*Session) : nullptr;
	if (Info == nullptr || Info->TravelUrl.IsEmpty())
	{
		return false;
	}
	ConnectInfo = Info->TravelUrl;
	return true;
}

bool FOnlineSessionBeaconBox::GetResolvedConnectString(const FOnlineSessionSearchResult& SearchResult, FName PortType, FString& ConnectInfo)
{
	if (IsLanResult(SearchResult))
	{
		IOnlineSessionPtr Null = Lan();
		return Null.IsValid() && Null->GetResolvedConnectString(SearchResult, PortType, ConnectInfo);
	}
	// Without a ticket: good for showing it, not for joining.
	const FOnlineSessionInfoBeaconBox* Info = InfoIn(SearchResult.Session);
	ConnectInfo = Info != nullptr ? Info->Connect : FString();
	return Info != nullptr;
}

FOnlineSessionSettings* FOnlineSessionBeaconBox::GetSessionSettings(FName SessionName)
{
	FNamedOnlineSession* Session = GetNamedSession(SessionName);
	return Session != nullptr ? &Session->SessionSettings : nullptr;
}

bool FOnlineSessionBeaconBox::RegisterPlayer(FName SessionName, const FUniqueNetId& PlayerId, bool bWasInvited)
{
	return RegisterPlayers(SessionName, { PlayerId.AsShared() }, bWasInvited);
}

bool FOnlineSessionBeaconBox::RegisterPlayers(FName SessionName, const TArray<FUniqueNetIdRef>& Players, bool bWasInvited)
{
	if (IsLan(SessionName))
	{
		return Lan()->RegisterPlayers(SessionName, Players, bWasInvited);
	}
	// BeaconBox knows them from their tickets; this list is for the game.
	FNamedOnlineSession* Session = GetNamedSession(SessionName);
	if (Session != nullptr)
	{
		for (const FUniqueNetIdRef& Player : Players)
		{
			if (!IsPlayerInSession(SessionName, *Player))
			{
				Session->RegisteredPlayers.Add(Player);
				Session->NumOpenPublicConnections = FMath::Max(0, Session->NumOpenPublicConnections - 1);
			}
		}
	}
	TriggerOnRegisterPlayersCompleteDelegates(SessionName, Players, Session != nullptr);
	return Session != nullptr;
}

bool FOnlineSessionBeaconBox::UnregisterPlayer(FName SessionName, const FUniqueNetId& PlayerId)
{
	return UnregisterPlayers(SessionName, { PlayerId.AsShared() });
}

bool FOnlineSessionBeaconBox::UnregisterPlayers(FName SessionName, const TArray<FUniqueNetIdRef>& Players)
{
	if (IsLan(SessionName))
	{
		return Lan()->UnregisterPlayers(SessionName, Players);
	}
	FNamedOnlineSession* Session = GetNamedSession(SessionName);
	if (Session != nullptr)
	{
		for (const FUniqueNetIdRef& Player : Players)
		{
			const int32 Removed = Session->RegisteredPlayers.RemoveAll([&Player](const FUniqueNetIdRef& Other) { return *Other == *Player; });
			Session->NumOpenPublicConnections = FMath::Min(Session->SessionSettings.NumPublicConnections, Session->NumOpenPublicConnections + Removed);
		}
	}
	TriggerOnUnregisterPlayersCompleteDelegates(SessionName, Players, Session != nullptr);
	return Session != nullptr;
}

void FOnlineSessionBeaconBox::RegisterLocalPlayer(const FUniqueNetId& PlayerId, FName, const FOnRegisterLocalPlayerCompleteDelegate& Delegate)
{
	Delegate.ExecuteIfBound(PlayerId, EOnJoinSessionCompleteResult::Success);
}

void FOnlineSessionBeaconBox::UnregisterLocalPlayer(const FUniqueNetId& PlayerId, FName, const FOnUnregisterLocalPlayerCompleteDelegate& Delegate)
{
	Delegate.ExecuteIfBound(PlayerId, true);
}

void FOnlineSessionBeaconBox::DumpSessionState()
{
	for (const TSharedRef<FNamedOnlineSession>& Session : Sessions)
	{
		DumpNamedSession(&Session.Get());
	}
}

void FOnlineSessionBeaconBox::DeliverInvite()
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	FBeaconBoxJoinRequest Request;
	if (BeaconBox == nullptr || !OnSessionUserInviteAcceptedDelegates.IsBound() || !BeaconBox->TakeJoinRequest(Request))
	{
		return;
	}
	FOnlineSessionSearchResult Result;
	if (!Request.LobbyId.IsEmpty())
	{
		// A friend's lobby: JoinSession joins it.
		const TSharedRef<FOnlineSessionInfoBeaconBox> Info = MakeShared<FOnlineSessionInfoBeaconBox>(FString(), Request.LobbyId);
		Info->LobbyId = Request.LobbyId;
		Result.Session.OwningUserId = FUniqueNetIdBeaconBox::Create(Request.LobbyId);
		Result.Session.SessionInfo = Info;
		Result.Session.SessionSettings.bUseLobbiesIfAvailable = true;
		TriggerOnSessionUserInviteAcceptedDelegates(true, 0, Identity->MyId(), Result);
		return;
	}
	Result.Session.OwningUserId = FUniqueNetIdBeaconBox::Create(Request.ServerId.IsEmpty() ? Request.Connect : Request.ServerId);
	Result.Session.SessionInfo = MakeShared<FOnlineSessionInfoBeaconBox>(Request.Connect, Request.ServerId);
	Result.Session.SessionSettings.bIsDedicated = true;
	TriggerOnSessionUserInviteAcceptedDelegates(true, 0, Identity->MyId(), Result);
}
