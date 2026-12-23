// Copyright BeaconBox.

// The Online Subsystem, answered by the library's mock mode: the tests run
// with BEACONBOX_SDK_MOCK=1 and a folder in BEACONBOX_CLOUD_DIR.

#include "BeaconBoxServer.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/OnlineAchievementsInterface.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineLeaderboardInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineStatsInterface.h"
#include "Interfaces/OnlineUserCloudInterface.h"
#include "Misc/AutomationTest.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineError.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystemBeaconBox.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;
	constexpr double TimeoutSeconds = 10;
	const FName TestSession(TEXT("BeaconBoxTest"));

	/** Lets frames pass until Done says so; it is not asked again after that. */
	bool WaitFor(TFunctionRef<bool()> Done)
	{
		const double Until = FPlatformTime::Seconds() + TimeoutSeconds;
		while (FPlatformTime::Seconds() < Until)
		{
			if (Done())
			{
				return true;
			}
			FTSTicker::GetCoreTicker().Tick(0.01f);
			FPlatformProcess::Sleep(0.001f);
		}
		return false;
	}

	/** The subsystem with its player signed in, otherwise null. */
	IOnlineSubsystem* SignedIn(FAutomationTestBase& Test)
	{
		IOnlineSubsystem* Online = IOnlineSubsystem::Get(BEACONBOX_SUBSYSTEM);
		if (!Test.TestNotNull(TEXT("The subsystem exists"), Online))
		{
			return nullptr;
		}
		const IOnlineIdentityPtr Identity = Online->GetIdentityInterface();
		const bool bSignedIn = WaitFor([&] { return Identity->GetLoginStatus(0) == ELoginStatus::LoggedIn; });
		Test.TestTrue(TEXT("The player is signed in without a call"), bSignedIn);
		return bSignedIn ? Online : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxIdentityTest, "BeaconBox.Online.Identity", Flags)

bool FOnlineBeaconBoxIdentityTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("It is the default"), IOnlineSubsystem::Get() == Online);
	const IOnlineIdentityPtr Identity = Online->GetIdentityInterface();
	const FUniqueNetIdPtr Me = Identity->GetUniquePlayerId(0);
	TestEqual(TEXT("Name"), Identity->GetPlayerNickname(0), FString(TEXT("MockPlayer")));
	TestFalse(TEXT("A second player has no ID"), Identity->GetUniquePlayerId(1).IsValid());
	TestTrue(TEXT("The ID survives as text"), *Identity->CreateUniquePlayerId(Me->ToString()) == *Me);
	TestFalse(TEXT("Bytes that are no ID"), Identity->CreateUniquePlayerId(nullptr, 0).IsValid());

	FString Token;
	Identity->GetLinkedAccountAuthToken(0, FString(), IOnlineIdentity::FOnGetLinkedAccountAuthTokenCompleteDelegate::CreateLambda(
		[&](int32, bool bOk, const FExternalAuthToken& Answer) { Token = bOk ? Answer.TokenString : FString(); }));
	TestTrue(TEXT("A ticket"), WaitFor([&] { return !Token.IsEmpty(); }));
	TestTrue(TEXT("A ticket, fetched ahead"), WaitFor([&] { return !Identity->GetAuthToken(0).IsEmpty(); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxFriendsTest, "BeaconBox.Online.FriendsAndPresence", Flags)

bool FOnlineBeaconBoxFriendsTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	const IOnlineFriendsPtr Friends = Online->GetFriendsInterface();
	bool bRead = false;
	Friends->ReadFriendsList(0, EFriendsLists::ToString(EFriendsLists::Default), FOnReadFriendsListComplete::CreateLambda(
		[&](int32, bool bOk, const FString&, const FString&) { bRead = bOk; }));
	TestTrue(TEXT("The list is read"), WaitFor([&] { return bRead; }));
	TArray<TSharedRef<FOnlineFriend>> List;
	TestTrue(TEXT("The list is there"), Friends->GetFriendsList(0, FString(), List));
	if (!TestEqual(TEXT("Friends"), List.Num(), 3))
	{
		return false;
	}
	TestTrue(TEXT("In this game"), List[0]->GetPresence().bIsPlayingThisGame && List[0]->GetPresence().bIsOnline);
	TestEqual(TEXT("Status text"), List[0]->GetPresence().Status.StatusStr, FString(TEXT("Harbor, round 2")));
	TestTrue(TEXT("Found by ID"), Friends->IsFriend(0, *List[0]->GetUserId(), FString()));

	const IOnlinePresencePtr Presence = Online->GetPresenceInterface();
	const FUniqueNetIdPtr Me = Online->GetIdentityInterface()->GetUniquePlayerId(0);
	TestFalse(TEXT("Nobody is their own friend"), Friends->IsFriend(0, *Me, FString()));
	bool bSet = false;
	FOnlineUserPresenceStatus Status;
	Status.StatusStr = TEXT("Cloudbreak, 2nd of 6");
	Presence->SetPresence(*Me, Status, IOnlinePresence::FOnPresenceTaskCompleteDelegate::CreateLambda([&](const FUniqueNetId&, const bool bOk) { bSet = bOk; }));
	TestTrue(TEXT("The status is set"), WaitFor([&] { return bSet; }));
	TSharedPtr<FOnlineUserPresence> Mine;
	TestEqual(TEXT("It is remembered"), Presence->GetCachedPresence(*Me, Mine), EOnlineCachedResult::Success);
	TestTrue(TEXT("As it was set"), Mine.IsValid() && Mine->Status.StatusStr == Status.StatusStr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxSessionTest, "BeaconBox.Online.Sessions", Flags)

bool FOnlineBeaconBoxSessionTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	const IOnlineSessionPtr Sessions = Online->GetSessionInterface();
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	FOnlineSessionSettings Hosted;
	Hosted.NumPublicConnections = 4;
	Hosted.bAllowJoinInProgress = false;
	TestTrue(TEXT("A player hosts a listen server"), Sessions->CreateSession(0, TestSession, Hosted));
	TestEqual(TEXT("For friends"), Server->GetKind(), EBeaconBoxServerKind::Listen);
	TestTrue(TEXT("The match starts"), Sessions->StartSession(TestSession));
	TestTrue(TEXT("Friends see Match in progress"), Server->IsInMatch());
	TestTrue(TEXT("The match ends"), Sessions->EndSession(TestSession));
	TestFalse(TEXT("Friends may join again"), Server->IsInMatch());
	TestTrue(TEXT("Hosting stops"), Sessions->DestroySession(TestSession));
	TestEqual(TEXT("No server is left"), Server->GetKind(), EBeaconBoxServerKind::None);
	TestNull(TEXT("Nor the session"), Sessions->GetNamedSession(TestSession));

	const TSharedRef<FOnlineSessionSearch> Search = MakeShared<FOnlineSessionSearch>();
	Search->MaxSearchResults = 10;
	Search->QuerySettings.Set(SETTING_BEACONBOX_PASSWORD_PROTECTED, false, EOnlineComparisonOp::Equals);
	Search->QuerySettings.Set(SEARCH_MINSLOTSAVAILABLE, 1, EOnlineComparisonOp::GreaterThanEquals);
	TestTrue(TEXT("Search"), Sessions->FindSessions(0, Search));
	TestFalse(TEXT("One search at a time"), Sessions->FindSessions(0, MakeShared<FOnlineSessionSearch>()));
	TestTrue(TEXT("The search ends"), WaitFor([&] { return Search->SearchState == EOnlineAsyncTaskState::Done; }));
	if (!TestEqual(TEXT("The filters apply"), Search->SearchResults.Num(), 2))
	{
		return false;
	}
	FOnlineSessionSearchResult& Wanted = Search->SearchResults[0];
	TestTrue(TEXT("A valid result"), Wanted.IsValid());
	FString Address;
	TestTrue(TEXT("Its address"), Sessions->GetResolvedConnectString(Wanted, NAME_GamePort, Address));
	TestEqual(TEXT("Its address, without a ticket"), Address, FString(TEXT("127.0.0.1:7777")));

	Wanted.Session.SessionSettings.Set(SETTING_BEACONBOX_PASSWORD, FString(TEXT("a?b")), EOnlineDataAdvertisementType::DontAdvertise);
	TOptional<EOnJoinSessionCompleteResult::Type> Joined;
	FDelegateHandle Handle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateLambda(
		[&](FName, EOnJoinSessionCompleteResult::Type Result) { Joined = Result; }));
	Sessions->JoinSession(0, TestSession, Wanted);
	TestFalse(TEXT("No address before the ticket"), Sessions->GetResolvedConnectString(TestSession, Address));
	TestTrue(TEXT("The join ends"), WaitFor([&] { return Joined.IsSet(); }));
	TestTrue(TEXT("It worked"), Joined.IsSet() && Joined.GetValue() == EOnJoinSessionCompleteResult::Success);
	TestTrue(TEXT("The address for travelling"), Sessions->GetResolvedConnectString(TestSession, Address));
	TestTrue(TEXT("It has the ticket"), Address.StartsWith(TEXT("127.0.0.1:7777?")) && Address.Contains(TEXT("BeaconBoxTicket=")));
	TestFalse(TEXT("The password cannot add options"), Address.Contains(TEXT("a?b")));

	Joined.Reset();
	TestFalse(TEXT("Not twice"), Sessions->JoinSession(0, TestSession, Wanted));
	TestTrue(TEXT("It says why"), Joined.IsSet() && Joined.GetValue() == EOnJoinSessionCompleteResult::AlreadyInSession);
	Sessions->ClearOnJoinSessionCompleteDelegate_Handle(Handle);

	const FUniqueNetIdPtr Me = Online->GetIdentityInterface()->GetUniquePlayerId(0);
	TestTrue(TEXT("Register"), Sessions->RegisterPlayer(TestSession, *Me, false));
	TestTrue(TEXT("Registered"), Sessions->IsPlayerInSession(TestSession, *Me));
	TestTrue(TEXT("Unregister"), Sessions->UnregisterPlayer(TestSession, *Me));
	TestFalse(TEXT("Unregistered"), Sessions->IsPlayerInSession(TestSession, *Me));
	TestTrue(TEXT("Leave"), Sessions->DestroySession(TestSession));
	TestEqual(TEXT("Left"), Sessions->GetSessionState(TestSession), EOnlineSessionState::NoSession);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxLobbyTest, "BeaconBox.Online.LobbySessions", Flags)

bool FOnlineBeaconBoxLobbyTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	const IOnlineSessionPtr Sessions = Online->GetSessionInterface();
	FOnlineSessionSettings Lobby;
	Lobby.NumPublicConnections = 4;
	Lobby.bUseLobbiesIfAvailable = true;
	Lobby.bUsesPresence = true;
	Lobby.bShouldAdvertise = true;
	Lobby.Set(SETTING_MAPNAME, FString(TEXT("Cloudbreak")), EOnlineDataAdvertisementType::ViaOnlineService);
	TOptional<bool> Created;
	FDelegateHandle Handle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateLambda(
		[&](FName, bool bOk) { Created = bOk; }));
	int32 Arrived = 0;
	FDelegateHandle Joining = Sessions->AddOnSessionParticipantJoinedDelegate_Handle(FOnSessionParticipantJoinedDelegate::CreateLambda(
		[&](FName, const FUniqueNetId&) { ++Arrived; }));
	TestTrue(TEXT("A lobby is asked for"), Sessions->CreateSession(0, TestSession, Lobby));
	TestTrue(TEXT("And created"), WaitFor([&] { return Created.IsSet(); }) && Created.GetValue());
	Sessions->ClearOnCreateSessionCompleteDelegate_Handle(Handle);
	TestTrue(TEXT("The owner is a participant"), WaitFor([&] { return Arrived == 1; }));
	TestEqual(TEXT("Waiting for the match"), Sessions->GetSessionState(TestSession), EOnlineSessionState::Pending);
	FString Address;
	TestFalse(TEXT("No address before the match"), Sessions->GetResolvedConnectString(TestSession, Address));

	FString Map;
	FOnlineSessionSettings Changed = *Sessions->GetSessionSettings(TestSession);
	Changed.Set(SETTING_MAPNAME, FString(TEXT("Harbor")), EOnlineDataAdvertisementType::ViaOnlineService);
	bool bUpdated = false;
	FDelegateHandle Updating = Sessions->AddOnSessionSettingsUpdatedDelegate_Handle(FOnSessionSettingsUpdatedDelegate::CreateLambda(
		[&](FName, const FOnlineSessionSettings& Now) { bUpdated = Now.Get(SETTING_MAPNAME, Map); }));
	TestTrue(TEXT("The owner changes the settings"), Sessions->UpdateSession(TestSession, Changed, true));
	TestTrue(TEXT("Every member hears of it"), WaitFor([&] { return bUpdated; }) && Map == TEXT("Harbor"));
	Sessions->ClearOnSessionSettingsUpdatedDelegate_Handle(Updating);
	TestTrue(TEXT("Leaving destroys it"), Sessions->DestroySession(TestSession));

	const TSharedRef<FOnlineSessionSearch> Search = MakeShared<FOnlineSessionSearch>();
	Search->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
	Search->QuerySettings.Set(FName(TEXT("mode")), FString(TEXT("Rush")), EOnlineComparisonOp::Equals);
	TestTrue(TEXT("Search lobbies"), Sessions->FindSessions(0, Search));
	TestTrue(TEXT("The search ends"), WaitFor([&] { return Search->SearchState == EOnlineAsyncTaskState::Done; }));
	if (!TestEqual(TEXT("A friend's public lobby"), Search->SearchResults.Num(), 1))
	{
		return false;
	}
	TOptional<EOnJoinSessionCompleteResult::Type> Joined;
	Handle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateLambda(
		[&](FName, EOnJoinSessionCompleteResult::Type Result) { Joined = Result; }));
	Arrived = 0;
	TestTrue(TEXT("Join it"), Sessions->JoinSession(0, TestSession, Search->SearchResults[0]));
	TestTrue(TEXT("Joined"), WaitFor([&] { return Joined.IsSet(); }) && Joined.GetValue() == EOnJoinSessionCompleteResult::Success);
	Sessions->ClearOnJoinSessionCompleteDelegate_Handle(Handle);
	TestTrue(TEXT("Both members are participants"), WaitFor([&] { return Arrived == 2; }));
	Sessions->ClearOnSessionParticipantJoinedDelegate_Handle(Joining);
	TestTrue(TEXT("Leave"), Sessions->DestroySession(TestSession));
	TestEqual(TEXT("Left"), Sessions->GetSessionState(TestSession), EOnlineSessionState::NoSession);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxLanTest, "BeaconBox.Online.LanSessions", Flags)

bool FOnlineBeaconBoxLanTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	// LAN games are the engine's own: they reach BeaconBox not at all.
	const IOnlineSessionPtr Sessions = Online->GetSessionInterface();
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	TOptional<bool> Created;
	FDelegateHandle Handle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateLambda(
		[&](FName, bool bOk) { Created = bOk; }));
	FOnlineSessionSettings Lan;
	Lan.bIsLANMatch = true;
	Lan.bShouldAdvertise = true;
	Lan.NumPublicConnections = 4;
	TestTrue(TEXT("A LAN game is hosted"), Sessions->CreateSession(0, TestSession, Lan));
	TestTrue(TEXT("The LAN beacon answers through BeaconBox's interface"), WaitFor([&] { return Created.IsSet(); }) && Created.GetValue());
	Sessions->ClearOnCreateSessionCompleteDelegate_Handle(Handle);
	TestEqual(TEXT("BeaconBox hosts nothing"), Server->GetKind(), EBeaconBoxServerKind::None);
	const FNamedOnlineSession* Session = Sessions->GetNamedSession(TestSession);
	TestTrue(TEXT("The session is the LAN beacon's"), Session != nullptr && Session->SessionSettings.bIsLANMatch);
	TestEqual(TEXT("It counts"), Sessions->GetNumSessions(), 1);

	TOptional<bool> Found;
	Handle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateLambda(
		[&](bool bOk) { Found = bOk; }));
	const TSharedRef<FOnlineSessionSearch> Search = MakeShared<FOnlineSessionSearch>();
	Search->bIsLanQuery = true;
	TestTrue(TEXT("A LAN search"), Sessions->FindSessions(0, Search));
	TestTrue(TEXT("It ends through BeaconBox's interface"), WaitFor([&] { return Found.IsSet(); }));
	Sessions->ClearOnFindSessionsCompleteDelegate_Handle(Handle);

	TestTrue(TEXT("The LAN game ends"), Sessions->DestroySession(TestSession));
	TestTrue(TEXT("It is gone"), WaitFor([&] { return Sessions->GetNamedSession(TestSession) == nullptr; }));
	TestEqual(TEXT("Nothing counts"), Sessions->GetNumSessions(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxProgressTest, "BeaconBox.Online.Progress", Flags)

bool FOnlineBeaconBoxProgressTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	// New names for each run: the mock remembers what it was told.
	const FString Run = FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower().Left(8);
	const FString Half = TEXT("half-") + Run;
	const FString Full = TEXT("full-") + Run;
	const FString Stat = TEXT("falls-") + Run;
	const FString Board = TEXT("skyway-") + Run;
	const FUniqueNetIdRef Me = Online->GetIdentityInterface()->GetUniquePlayerId(0).ToSharedRef();

	const IOnlineAchievementsPtr Achievements = Online->GetAchievementsInterface();
	FOnlineAchievementsWriteRef Write = MakeShared<FOnlineAchievementsWrite>();
	Write->SetFloatStat(Half, 50.f);
	Write->SetFloatStat(Full, 100.f);
	bool bDone = false;
	Achievements->WriteAchievements(*Me, Write, FOnAchievementsWrittenDelegate::CreateLambda([&](const FUniqueNetId&, bool bOk) { bDone = bOk; }));
	TestTrue(TEXT("Achievements are written"), WaitFor([&] { return bDone; }));
	bDone = false;
	Achievements->QueryAchievements(*Me, FOnQueryAchievementsCompleteDelegate::CreateLambda([&](const FUniqueNetId&, const bool bOk) { bDone = bOk; }));
	TestTrue(TEXT("Achievements are read"), WaitFor([&] { return bDone; }));
	FOnlineAchievement Achievement;
	TestEqual(TEXT("Unlocked"), Achievements->GetCachedAchievement(*Me, Full, Achievement), EOnlineCachedResult::Success);
	TestEqual(TEXT("All of it"), Achievement.Progress, 100.0);
	TestEqual(TEXT("Half is not unlocked"), Achievements->GetCachedAchievement(*Me, Half, Achievement), EOnlineCachedResult::NotFound);

	const IOnlineStatsPtr Stats = Online->GetStatsInterface();
	FOnlineStatsUserUpdatedStats Update(Me);
	Update.Stats.Add(Stat, FOnlineStatUpdate(7, FOnlineStatUpdate::EOnlineStatModificationType::Set));
	bDone = false;
	Stats->UpdateStats(Me, { Update }, FOnlineStatsUpdateStatsComplete::CreateLambda([&](const FOnlineError& Error) { bDone = Error.WasSuccessful(); }));
	TestTrue(TEXT("Stats are written"), WaitFor([&] { return bDone; }));
	double Value = 0;
	bDone = false;
	Stats->QueryStats(Me, { Me }, { Stat }, FOnlineStatsQueryUsersStatsComplete::CreateLambda([&](const FOnlineError&, const TArray<TSharedRef<const FOnlineStatsUserStats>>& Users)
	{
		const FOnlineStatValue* Found = Users.Num() == 1 ? Users[0]->Stats.Find(Stat) : nullptr;
		bDone = Found != nullptr && LexTryParseString(Value, *Found->ToString());
	}));
	TestTrue(TEXT("Stats are read"), WaitFor([&] { return bDone; }));
	TestEqual(TEXT("The stat"), Value, 7.0);

	const IOnlineLeaderboardsPtr Leaderboards = Online->GetLeaderboardsInterface();
	FOnlineLeaderboardWrite Score;
	Score.LeaderboardNames.Add(Board);
	Score.RatedStat = TEXT("Time");
	// More than a double can hold exactly.
	constexpr int64 Large = 9007199254740993;
	Score.Properties.Add(Score.RatedStat, FVariantData(Large));
	TestTrue(TEXT("A score is sent"), Leaderboards->WriteLeaderboards(TestSession, *Me, Score));
	FOnlineLeaderboardReadRef Read = MakeShared<FOnlineLeaderboardRead>();
	Read->LeaderboardName = Board;
	Read->SortedColumn = TEXT("Time");
	const auto Ended = [&] { return Read->ReadState == EOnlineAsyncTaskState::Done || Read->ReadState == EOnlineAsyncTaskState::Failed; };
	const auto MyScore = [&]
	{
		int64 Number = 0;
		const FOnlineStatsRow* Row = Read->FindPlayerRecord(*Me);
		const FVariantData* Column = Row != nullptr ? Row->Columns.Find(Read->SortedColumn) : nullptr;
		if (Column != nullptr)
		{
			Column->GetValue(Number);
		}
		return Number;
	};
	TestTrue(TEXT("Read around a rank"), Leaderboards->ReadLeaderboardsAroundRank(1, 5, Read) && WaitFor(Ended));
	TestTrue(TEXT("The score is whole"), MyScore() == Large);
	TestTrue(TEXT("Read around me"), Leaderboards->ReadLeaderboardsAroundUser(Me, 5, Read) && WaitFor(Ended));
	TestTrue(TEXT("Around me"), MyScore() == Large);
	TestTrue(TEXT("Read by player"), Leaderboards->ReadLeaderboards({ Me }, Read) && WaitFor(Ended));
	TestTrue(TEXT("Only who was asked for"), Read->Rows.Num() == 1 && MyScore() == Large);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOnlineBeaconBoxCloudTest, "BeaconBox.Online.UserCloud", Flags)

bool FOnlineBeaconBoxCloudTest::RunTest(const FString&)
{
	IOnlineSubsystem* Online = SignedIn(*this);
	if (Online == nullptr)
	{
		return false;
	}
	const IOnlineUserCloudPtr Cloud = Online->GetUserCloudInterface();
	const FUniqueNetIdRef Me = Online->GetIdentityInterface()->GetUniquePlayerId(0).ToSharedRef();
	const FString File = TEXT("online/ghost.bin");
	TArray<uint8> Data = { 0, 1, 2, 255 };
	int32 Good = 0;
	FDelegateHandle Written = Cloud->AddOnWriteUserFileCompleteDelegate_Handle(FOnWriteUserFileCompleteDelegate::CreateLambda([&](bool bOk, const FUniqueNetId&, const FString&) { Good += bOk; }));
	FDelegateHandle WasRead = Cloud->AddOnReadUserFileCompleteDelegate_Handle(FOnReadUserFileCompleteDelegate::CreateLambda([&](bool bOk, const FUniqueNetId&, const FString&) { Good += bOk; }));
	FDelegateHandle Listed = Cloud->AddOnEnumerateUserFilesCompleteDelegate_Handle(FOnEnumerateUserFilesCompleteDelegate::CreateLambda([&](bool bOk, const FUniqueNetId&) { Good += bOk; }));
	FDelegateHandle Deleted = Cloud->AddOnDeleteUserFileCompleteDelegate_Handle(FOnDeleteUserFileCompleteDelegate::CreateLambda([&](bool bOk, const FUniqueNetId&, const FString&) { Good += bOk; }));

	Cloud->WriteUserFile(*Me, File, Data);
	TestTrue(TEXT("Written"), WaitFor([&] { return Good == 1; }));
	Cloud->ClearFiles(*Me);
	TArray<uint8> Back;
	TestFalse(TEXT("Cleared from memory"), Cloud->GetFileContents(*Me, File, Back));
	Cloud->ReadUserFile(*Me, File);
	TestTrue(TEXT("Read"), WaitFor([&] { return Good == 2; }));
	TestTrue(TEXT("The same"), Cloud->GetFileContents(*Me, File, Back) && Back == Data);
	Cloud->EnumerateUserFiles(*Me);
	TestTrue(TEXT("Listed"), WaitFor([&] { return Good == 3; }));
	TArray<FCloudFileHeader> Files;
	Cloud->GetUserFileList(*Me, Files);
	TestTrue(TEXT("In the list"), Files.ContainsByPredicate([&](const FCloudFileHeader& Header) { return Header.FileName == File && Header.FileSize == Data.Num(); }));
	Cloud->DeleteUserFile(*Me, File, true, true);
	TestTrue(TEXT("Deleted"), WaitFor([&] { return Good == 4; }));

	Cloud->ClearOnWriteUserFileCompleteDelegate_Handle(Written);
	Cloud->ClearOnReadUserFileCompleteDelegate_Handle(WasRead);
	Cloud->ClearOnEnumerateUserFilesCompleteDelegate_Handle(Listed);
	Cloud->ClearOnDeleteUserFileCompleteDelegate_Handle(Deleted);
	return true;
}

#endif
