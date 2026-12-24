// Copyright BeaconBox.

// Every request of UBeaconBoxSubsystem, answered by the library's mock mode:
// the tests run with BEACONBOX_SDK_MOCK=1 and a folder in BEACONBOX_CLOUD_DIR.

#include "BeaconBoxServer.h"
#include "BeaconBoxSubsystem.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformProcess.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags RequestsTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;
	constexpr double TimeoutSeconds = 10;

	/** Lets frames pass until bDone, which a delegate sets. */
	bool WaitFor(const bool& bDone)
	{
		const double Until = FPlatformTime::Seconds() + TimeoutSeconds;
		while (!bDone && FPlatformTime::Seconds() < Until)
		{
			FTSTicker::GetCoreTicker().Tick(0.01f);
			FPlatformProcess::Sleep(0.001f);
		}
		return bDone;
	}

	UBeaconBoxSubsystem* Mocked(FAutomationTestBase& Test)
	{
		UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
		const bool bMocked = BeaconBox != nullptr && BeaconBox->IsAvailable();
		Test.TestTrue(TEXT("The library answers; BEACONBOX_SDK_MOCK=1 is set"), bMocked);
		return bMocked ? BeaconBox : nullptr;
	}

	/** Sends a request that only says whether it worked. */
	FBeaconBoxResult Ask(TFunctionRef<void(FBeaconBoxDone)> Send)
	{
		bool bDone = false;
		FBeaconBoxResult Result{ EBeaconBoxError::Timeout, TEXT("no answer") };
		Send(FBeaconBoxDone::CreateLambda([&](const FBeaconBoxResult& Answer) { Result = Answer; bDone = true; }));
		WaitFor(bDone);
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxPlayerRequestsTest, "BeaconBox.Requests.PlayerAndFriends", RequestsTestFlags)

bool FBeaconBoxPlayerRequestsTest::RunTest(const FString&)
{
	UBeaconBoxSubsystem* BeaconBox = Mocked(*this);
	if (BeaconBox == nullptr)
	{
		return false;
	}
	bool bDone = false;
	BeaconBox->GetUser(FBeaconBoxUserRead::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxUser& User)
	{
		TestTrue(TEXT("User"), Result.IsOk());
		TestEqual(TEXT("Gamer tag"), User.GamerTag, FString(TEXT("MockPlayer")));
		bDone = true;
	}));
	TestFalse(TEXT("The answer never comes at once"), bDone);
	TestTrue(TEXT("The user arrives"), WaitFor(bDone));

	bDone = false;
	BeaconBox->ListFriends(FBeaconBoxFriendsRead::CreateLambda([&](const FBeaconBoxResult&, const TArray<FBeaconBoxFriend>& Friends)
	{
		if (TestEqual(TEXT("Friends"), Friends.Num(), 3))
		{
			TestEqual(TEXT("Status"), Friends[0].Status, EBeaconBoxFriendStatus::InThisGame);
			TestEqual(TEXT("Status text"), Friends[0].RichPresence, FString(TEXT("Harbor, round 2")));
		}
		bDone = true;
	}));
	TestTrue(TEXT("The friends arrive"), WaitFor(bDone));

	TestTrue(TEXT("Presence"), Ask([&](FBeaconBoxDone Done) { BeaconBox->SetRichPresence(TEXT("Cloudbreak, 2nd of 6"), Done); }).IsOk());
	TestTrue(TEXT("No presence"), Ask([&](FBeaconBoxDone Done) { BeaconBox->ClearRichPresence(Done); }).IsOk());
	TestTrue(TEXT("Joinable"), Ask([&](FBeaconBoxDone Done) { BeaconBox->SetJoinable(TEXT("127.0.0.1:7777"), 1, 8, false, false, Done); }).IsOk());
	TestTrue(TEXT("Hosting"), Ask([&](FBeaconBoxDone Done) { BeaconBox->HostGame(7777, 7778, 1, 8, false, true, Done); }).IsOk());
	TestFalse(TEXT("Hosting needs a port"), Ask([&](FBeaconBoxDone Done) { BeaconBox->HostGame(0, 7778, 1, 8, false, false, Done); }).IsOk());
	TestTrue(TEXT("Not joinable"), Ask([&](FBeaconBoxDone Done) { BeaconBox->ClearJoinable(Done); }).IsOk());
	TestTrue(TEXT("Invite"), Ask([&](FBeaconBoxDone Done) { BeaconBox->InviteFriend(TEXT("0000000000000000000000000A"), Done); }).IsOk());

	const FBeaconBoxResult Bad = Ask([&](FBeaconBoxDone Done) { BeaconBox->InviteFriend(TEXT("not an ID"), Done); });
	TestEqual(TEXT("A failed call answers, too"), Bad.Error, EBeaconBoxError::InvalidValue);
	TestFalse(TEXT("It says why"), Bad.Message.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxLobbyRequestsTest, "BeaconBox.Requests.Lobbies", RequestsTestFlags)

bool FBeaconBoxLobbyRequestsTest::RunTest(const FString&)
{
	UBeaconBoxSubsystem* BeaconBox = Mocked(*this);
	if (BeaconBox == nullptr)
	{
		return false;
	}
	FBeaconBoxLobby Lobby;
	TestFalse(TEXT("In no lobby yet"), BeaconBox->GetLobby(Lobby));

	bool bDone = false;
	BeaconBox->CreateLobby(4, EBeaconBoxLobbyPrivacy::Public, { { TEXT("teamSize"), TEXT("2") } },
		FBeaconBoxLobbyRead::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxLobby& Created)
	{
		TestTrue(TEXT("Created"), Result.IsOk());
		TestEqual(TEXT("Places"), Created.MaxMembers, 4);
		TestEqual(TEXT("The game's own key"), Created.Settings.FindRef(TEXT("teamSize")), FString(TEXT("2")));
		bDone = true;
	}));
	TestTrue(TEXT("The lobby arrives"), WaitFor(bDone));
	// The events follow the answer.
	FTSTicker::GetCoreTicker().Tick(0.01f);
	TestTrue(TEXT("Entered"), BeaconBox->GetLobby(Lobby) && Lobby.Privacy == EBeaconBoxLobbyPrivacy::Public);
	TestTrue(TEXT("The creator owns it"), BeaconBox->IsLobbyOwner());

	bDone = false;
	BeaconBox->SetMemberValues({ { TEXT("team"), TEXT("red") } }, FBeaconBoxLobbyRead::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxLobby& Changed)
	{
		const FBeaconBoxLobbyMember* Me = Changed.FindMember(BeaconBox->GetUserId());
		TestTrue(TEXT("Values"), Result.IsOk() && Me != nullptr && Me->Values.FindRef(TEXT("team")) == TEXT("red"));
		bDone = true;
	}));
	TestTrue(TEXT("The values arrive"), WaitFor(bDone));

	bDone = false;
	BeaconBox->HostLobbyMatch(7777, 7778, false, FBeaconBoxLobbyRead::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxLobby& Started)
	{
		TestTrue(TEXT("A hosted match starts"), Result.IsOk() && Started.bInMatch);
		bDone = true;
	}));
	TestTrue(TEXT("The match arrives"), WaitFor(bDone));
	TestTrue(TEXT("And ends"), Ask([&](FBeaconBoxDone Done)
	{
		BeaconBox->EndLobbyMatch(FBeaconBoxLobbyRead::CreateLambda([Done](const FBeaconBoxResult& Result, const FBeaconBoxLobby&) { Done.ExecuteIfBound(Result); }));
	}).IsOk());

	bDone = false;
	FBeaconBoxLobbySearch Search;
	Search.Settings.Add(TEXT("mode"), TEXT("Rush"));
	FString Found;
	BeaconBox->ListLobbies(Search, FBeaconBoxLobbiesRead::CreateLambda([&](const FBeaconBoxResult& Result, const TArray<FBeaconBoxLobby>& Lobbies, int32 Total)
	{
		TestTrue(TEXT("Found by settings"), Result.IsOk() && Total == 1 && Lobbies.Num() == 1);
		Found = Lobbies.Num() == 1 ? Lobbies[0].LobbyId : FString();
		bDone = true;
	}));
	TestTrue(TEXT("The lobbies arrive"), WaitFor(bDone));

	bDone = false;
	BeaconBox->JoinLobby(Found, FBeaconBoxLobbyRead::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxLobby& Joined)
	{
		TestTrue(TEXT("Joined a friend's lobby"), Result.IsOk() && Joined.Members.Num() == 2);
		bDone = true;
	}));
	TestTrue(TEXT("The join arrives"), WaitFor(bDone));
	FTSTicker::GetCoreTicker().Tick(0.01f);
	TestFalse(TEXT("Someone else owns it"), BeaconBox->IsLobbyOwner());

	TestTrue(TEXT("Left"), Ask([&](FBeaconBoxDone Done) { BeaconBox->LeaveLobby(Done); }).IsOk());
	FTSTicker::GetCoreTicker().Tick(0.01f);
	TestFalse(TEXT("In no lobby again"), BeaconBox->GetLobby(Lobby));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxServerRequestsTest, "BeaconBox.Requests.ServersAndTickets", RequestsTestFlags)

bool FBeaconBoxServerRequestsTest::RunTest(const FString&)
{
	UBeaconBoxSubsystem* BeaconBox = Mocked(*this);
	if (BeaconBox == nullptr)
	{
		return false;
	}
	FBeaconBoxServerQuery Query;
	Query.bNotFull = true;
	Query.bNoPassword = true;
	bool bDone = false;
	BeaconBox->ListServers(Query, FBeaconBoxServersRead::CreateLambda([&](const FBeaconBoxResult& Result, const TArray<FBeaconBoxServerEntry>& Servers, int32 Total)
	{
		TestTrue(TEXT("List"), Result.IsOk());
		TestEqual(TEXT("The filters apply"), Total, 2);
		TestTrue(TEXT("First server"), Servers.Num() == 2 && Servers[0].Connect() == TEXT("127.0.0.1:7777"));
		TestTrue(TEXT("Official"), Servers.Num() == 2 && Servers[0].Operator == EBeaconBoxServerOperator::Official);
		bDone = true;
	}));
	TestTrue(TEXT("The servers arrive"), WaitFor(bDone));

	bDone = false;
	Query.Operator = EBeaconBoxServerOperator::Community;
	BeaconBox->ListServers(Query, FBeaconBoxServersRead::CreateLambda([&](const FBeaconBoxResult& Result, const TArray<FBeaconBoxServerEntry>& Servers, int32 Total)
	{
		TestTrue(TEXT("The mock runs no community servers"), Result.IsOk() && Total == 0);
		bDone = true;
	}));
	TestTrue(TEXT("The community list arrives"), WaitFor(bDone));

	bDone = false;
	BeaconBox->GetTicket(FString(), FBeaconBoxTicketReady::CreateLambda([&](const FBeaconBoxResult& Result, const FString& Ticket)
	{
		TestTrue(TEXT("Ticket"), Result.IsOk() && !Ticket.IsEmpty());
		bDone = true;
	}));
	TestTrue(TEXT("The ticket arrives"), WaitFor(bDone));

	bDone = false;
	BeaconBox->VerifyTicket(TEXT("mock"), FBeaconBoxTicketVerified::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxPlayer& Player)
	{
		TestTrue(TEXT("A good ticket"), Result.IsOk());
		TestEqual(TEXT("Its player"), Player.GamerTag, FString(TEXT("MockPlayer")));
		bDone = true;
	}));
	TestTrue(TEXT("The check arrives"), WaitFor(bDone));
	bDone = false;
	BeaconBox->VerifyTicket(TEXT("forged"), FBeaconBoxTicketVerified::CreateLambda([&](const FBeaconBoxResult& Result, const FBeaconBoxPlayer&)
	{
		TestFalse(TEXT("A forged ticket"), Result.IsOk());
		bDone = true;
	}));
	TestTrue(TEXT("The refusal arrives"), WaitFor(bDone));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxProgressRequestsTest, "BeaconBox.Requests.ProgressAndLeaderboards", RequestsTestFlags)

bool FBeaconBoxProgressRequestsTest::RunTest(const FString&)
{
	UBeaconBoxSubsystem* BeaconBox = Mocked(*this);
	if (BeaconBox == nullptr)
	{
		return false;
	}
	// New names for each run: the mock remembers what it was told.
	const FString Run = FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower().Left(8);
	const FString Achievement = TEXT("no-fall-") + Run;
	const FString Second = TEXT("fast-") + Run;
	const FString Stat = TEXT("distance-") + Run;
	const FString Board = TEXT("cloudbreak-") + Run;

	bool bDone = false;
	FBeaconBoxReported Reported;
	const auto Store = [&](const FBeaconBoxResult& Result, const FBeaconBoxReported& Answer)
	{
		TestTrue(TEXT("Report"), Result.IsOk());
		Reported = Answer;
		bDone = true;
	};
	BeaconBox->UnlockAchievement(Achievement, FBeaconBoxReportDone::CreateLambda(Store));
	TestTrue(TEXT("Unlock answered"), WaitFor(bDone));
	TestEqual(TEXT("Unlocked"), Reported.Unlocked, TArray<FString>{ Achievement });

	bDone = false;
	BeaconBox->ReportStat(Stat, 12.5, FBeaconBoxReportDone::CreateLambda(Store));
	TestTrue(TEXT("Stat answered"), WaitFor(bDone));
	TestEqual(TEXT("Stat"), Reported.Stats.FindRef(Stat), 12.5);

	bDone = false;
	BeaconBox->SubmitScore(Board, 90, FBeaconBoxReportDone::CreateLambda(Store));
	TestTrue(TEXT("Score answered"), WaitFor(bDone));

	bDone = false;
	FBeaconBoxReport Report;
	Report.Stats.Add(Stat, 20);
	Report.Unlock.Add(Second);
	Report.Scores.Add(Board, 100);
	BeaconBox->ReportProgress(Report, FBeaconBoxReportDone::CreateLambda(Store));
	TestTrue(TEXT("Report answered"), WaitFor(bDone));
	TestEqual(TEXT("All at once"), Reported.Unlocked, TArray<FString>{ Second });

	bDone = false;
	BeaconBox->GetProgress(FBeaconBoxProgressRead::CreateLambda([&](const FBeaconBoxResult&, const FBeaconBoxProgress& Progress)
	{
		TestTrue(TEXT("Achievement kept"), Progress.Achievements.ContainsByPredicate([&](const FBeaconBoxAchievement& Item) { return Item.ApiName == Achievement && Item.bUnlocked; }));
		TestEqual(TEXT("Stat kept"), Progress.Stats.FindRef(Stat), 20.0);
		bDone = true;
	}));
	TestTrue(TEXT("The progress arrives"), WaitFor(bDone));

	bDone = false;
	BeaconBox->GetLeaderboard(Board, EBeaconBoxLeaderboardRange::AroundMe, 0, FBeaconBoxPlacesRead::CreateLambda([&](const FBeaconBoxResult&, const FBeaconBoxPlaces& Places)
	{
		TestEqual(TEXT("Places"), Places.Places.Num(), 3);
		TestEqual(TEXT("Own rank"), Places.Mine.Rank, 2);
		TestEqual(TEXT("Own score"), Places.Mine.Score, static_cast<int64>(100));
		bDone = true;
	}));
	TestTrue(TEXT("The leaderboard arrives"), WaitFor(bDone));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxCloudRequestsTest, "BeaconBox.Requests.CloudSaves", RequestsTestFlags)

bool FBeaconBoxCloudRequestsTest::RunTest(const FString&)
{
	UBeaconBoxSubsystem* BeaconBox = Mocked(*this);
	if (BeaconBox == nullptr)
	{
		return false;
	}
	const FString Path = TEXT("ghosts/test.bin");
	// With a zero byte: saves are not text.
	const TArray<uint8> Written{ 1, 0, 255 };
	TestTrue(TEXT("Write"), Ask([&](FBeaconBoxDone Done) { BeaconBox->CloudWrite(Path, Written, Done); }).IsOk());

	bool bDone = false;
	FBeaconBoxResult Result;
	TArray<uint8> Read;
	const auto Store = [&](const FBeaconBoxResult& Answer, const TArray<uint8>& Data) { Result = Answer; Read = Data; bDone = true; };
	BeaconBox->CloudRead(Path, FBeaconBoxCloudRead::CreateLambda(Store));
	TestTrue(TEXT("Read answered"), WaitFor(bDone));
	TestEqual(TEXT("The same bytes"), Read, Written);

	bDone = false;
	BeaconBox->CloudList(FBeaconBoxCloudListed::CreateLambda([&](const FBeaconBoxResult&, const TArray<FBeaconBoxCloudFile>& Files)
	{
		const FBeaconBoxCloudFile* File = Files.FindByPredicate([&](const FBeaconBoxCloudFile& Item) { return Item.Path == Path; });
		TestTrue(TEXT("Listed"), File != nullptr && File->Size == Written.Num());
		TestTrue(TEXT("Just now"), File != nullptr && FMath::Abs((FDateTime::UtcNow() - File->ModifiedAt).GetTotalMinutes()) < 5);
		bDone = true;
	}));
	TestTrue(TEXT("The list arrives"), WaitFor(bDone));

	TestTrue(TEXT("Delete"), Ask([&](FBeaconBoxDone Done) { BeaconBox->CloudDelete(Path, Done); }).IsOk());
	bDone = false;
	BeaconBox->CloudRead(Path, FBeaconBoxCloudRead::CreateLambda(Store));
	TestTrue(TEXT("Second read answered"), WaitFor(bDone));
	TestEqual(TEXT("Gone"), Result.Error, EBeaconBoxError::NotFound);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxServerWithoutKeyTest, "BeaconBox.Server.NeedsAKey", RequestsTestFlags)

bool FBeaconBoxServerWithoutKeyTest::RunTest(const FString&)
{
	UBeaconBoxServer* Server = UBeaconBoxServer::Get();
	if (!TestNotNull(TEXT("Server"), Server))
	{
		return false;
	}
	FBeaconBoxServerInfo Info;
	Info.Name = TEXT("Test");
	Info.Region = TEXT("local");
	Info.Map = TEXT("Cloudbreak");
	Info.Mode = TEXT("Race");
	Info.GamePort = 7777;
	Info.QueryPort = 7778;
	const FBeaconBoxResult Result = Server->Start(Info);
	TestFalse(TEXT("Refused"), Result.IsOk());
	TestFalse(TEXT("It says why"), Result.Message.IsEmpty());
	TestFalse(TEXT("Not running"), Server->IsRunning());

	FString Refusal;
	Server->CheckLogin(TEXT("?BeaconBoxTicket=a"), FBeaconBoxLoginChecked::CreateLambda([&](const FString& Answer) { Refusal = Answer; }));
	TestFalse(TEXT("Nobody gets in"), Refusal.IsEmpty());
	return true;
}

#endif
