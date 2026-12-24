// Copyright BeaconBox.

#include "BeaconBoxJson.h"
#include "BeaconBoxLogin.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags JsonTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxServersJsonTest, "BeaconBox.Json.ReadsServers", JsonTestFlags)

bool FBeaconBoxServersJsonTest::RunTest(const FString&)
{
	int32 Total = 0;
	const TArray<FBeaconBoxServerEntry> Servers = BeaconBoxJson::ReadServers(*BeaconBoxJson::Parse(TEXT(
		"{\"servers\":[{\"server_id\":\"01\",\"name\":\"EU #1\",\"address\":\"::1\",\"game_port\":7777,\"tags\":[\"fast\"],"
		"\"players\":3,\"max_players\":8,\"password_protected\":true,\"ping_ms\":24},{\"name\":\"Silent\",\"address\":\"host\",\"game_port\":1}],\"total\":7}")), Total);

	if (!TestEqual(TEXT("Servers"), Servers.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("Total"), Total, 7);
	TestEqual(TEXT("Connect"), Servers[0].Connect(), FString(TEXT("[::1]:7777")));
	TestEqual(TEXT("Ping"), Servers[0].Ping, 24);
	TestTrue(TEXT("Password"), Servers[0].bPasswordProtected);
	TestEqual(TEXT("Tags"), Servers[0].Tags, TArray<FString>{ TEXT("fast") });
	TestEqual(TEXT("No ping"), Servers[1].Ping, -1);
	TestEqual(TEXT("Connect by name"), Servers[1].Connect(), FString(TEXT("host:1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxScoresJsonTest, "BeaconBox.Json.KeepsLargeScores", JsonTestFlags)

bool FBeaconBoxScoresJsonTest::RunTest(const FString&)
{
	// One more than a double can tell apart.
	const FBeaconBoxPlaces Places = BeaconBoxJson::ReadPlaces(*BeaconBoxJson::Parse(
		TEXT("{\"places\":[{\"rank\":1,\"gamer_tag\":\"Ada\",\"score\":9007199254740993}],\"total\":1,\"mine\":null}")));
	if (!TestEqual(TEXT("Places"), Places.Places.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("Score"), Places.Places[0].Score, static_cast<int64>(9007199254740993));
	TestEqual(TEXT("No own place"), Places.Mine.Rank, 0);

	FBeaconBoxReport Report;
	Report.Scores.Add(TEXT("best"), 9007199254740993);
	TestTrue(TEXT("Written whole"), BeaconBoxJson::Write(Report).Contains(TEXT("9007199254740993")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxProgressJsonTest, "BeaconBox.Json.ReadsProgress", JsonTestFlags)

bool FBeaconBoxProgressJsonTest::RunTest(const FString&)
{
	const FBeaconBoxProgress Progress = BeaconBoxJson::ReadProgress(*BeaconBoxJson::Parse(TEXT(
		"{\"achievements\":[{\"api_name\":\"a\",\"secret\":false,\"unlocked_at\":\"2026-12-20T10:11:12.123456Z\",\"progress\":null,\"goal\":null,\"global_percent\":12.5},"
		"{\"api_name\":\"b\",\"secret\":true,\"unlocked_at\":null,\"progress\":2,\"goal\":5}],"
		"\"stats\":[{\"api_name\":\"wins\",\"value\":3.5}],\"leaderboards\":[{\"api_name\":\"best\",\"name\":\"Best\",\"format\":\"milliseconds\"}]}")));
	if (!TestEqual(TEXT("Achievements"), Progress.Achievements.Num(), 2) || !TestEqual(TEXT("Leaderboards"), Progress.Leaderboards.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("Unlocked"), Progress.Achievements[0].bUnlocked);
	TestEqual(TEXT("When"), Progress.Achievements[0].UnlockedAt.ToString(TEXT("%Y-%m-%d %H:%M:%S")), FString(TEXT("2026-12-20 10:11:12")));
	TestFalse(TEXT("Locked"), Progress.Achievements[1].bUnlocked);
	TestEqual(TEXT("Goal"), Progress.Achievements[1].Goal, 5.0);
	TestEqual(TEXT("Stat"), Progress.Stats.FindRef(TEXT("wins")), 3.5);
	TestEqual(TEXT("Format"), Progress.Leaderboards[0].Format, EBeaconBoxScoreFormat::Milliseconds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxServerInfoJsonTest, "BeaconBox.Json.KeepsThePasswordOnTheServer", JsonTestFlags)

bool FBeaconBoxServerInfoJsonTest::RunTest(const FString&)
{
	FBeaconBoxServerInfo Info;
	Info.Name = TEXT("A \"quoted\" name");
	Info.Password = TEXT("open sesame");
	const FString Written = BeaconBoxJson::Write(Info, true);

	TestFalse(TEXT("No password"), Written.Contains(TEXT("sesame")));
	TestTrue(TEXT("Only that there is one"), Written.Contains(TEXT("\"password_protected\":true")));
	TestEqual(TEXT("Name"), BeaconBoxJson::Text(*BeaconBoxJson::Parse(Written), TEXT("name")), Info.Name);
	TestFalse(TEXT("An update has no port"), BeaconBoxJson::Write(Info, false).Contains(TEXT("game_port")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxLoginUrlTest, "BeaconBox.Login.CarriesTicketAndPassword", JsonTestFlags)

bool FBeaconBoxLoginUrlTest::RunTest(const FString&)
{
	const FString Password = TEXT("Bl\u00e5 ?=& #1");
	const FString Url = BeaconBoxLogin::Url(TEXT("127.0.0.1:7777"), TEXT("eyJ.a-b_c.d"), Password);
	const FString Options = Url.RightChop(Url.Find(TEXT("?")));

	TestTrue(TEXT("Address"), Url.StartsWith(TEXT("127.0.0.1:7777?")));
	TestEqual(TEXT("Ticket"), BeaconBoxLogin::Ticket(Options), FString(TEXT("eyJ.a-b_c.d")));
	TestTrue(TEXT("Password"), BeaconBoxLogin::Password(Options).Equals(Password, ESearchCase::CaseSensitive));
	TestEqual(TEXT("No password"), BeaconBoxLogin::Password(TEXT("?BeaconBoxTicket=a")), FString());
	TestEqual(TEXT("Not hex digits"), BeaconBoxLogin::Password(TEXT("?BeaconBoxPassword=zz")), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeaconBoxLoginUnverifiedTest, "BeaconBox.Login.WithoutATicketOnTheLan", JsonTestFlags)

bool FBeaconBoxLoginUnverifiedTest::RunTest(const FString&)
{
	const FString Url = BeaconBoxLogin::UnverifiedUrl(TEXT("192.168.1.20:7777"), TEXT("01JUSER"), TEXT("Kästrel ?x"), TEXT("pw"));
	const FString Options = Url.RightChop(Url.Find(TEXT("?")));

	TestEqual(TEXT("No ticket"), BeaconBoxLogin::Ticket(Options), FString());
	TestEqual(TEXT("User"), BeaconBoxLogin::UserId(Options), FString(TEXT("01JUSER")));
	TestTrue(TEXT("Name"), BeaconBoxLogin::GamerTag(Options).Equals(TEXT("Kästrel ?x"), ESearchCase::CaseSensitive));
	TestEqual(TEXT("Password"), BeaconBoxLogin::Password(Options), FString(TEXT("pw")));
	TestEqual(TEXT("Known by the user"), BeaconBoxLogin::Key(Options), FString(TEXT("unverified:01JUSER")));
	TestEqual(TEXT("A ticket wins"), BeaconBoxLogin::Key(Options + TEXT("?BeaconBoxTicket=t")), FString(TEXT("t")));
	TestEqual(TEXT("Nobody"), BeaconBoxLogin::Key(TEXT("?Name=x")), FString());

	TestEqual(TEXT("v4 with port"), BeaconBoxLogin::Ip(TEXT("192.168.1.30:61000")), FString(TEXT("192.168.1.30")));
	TestEqual(TEXT("v4"), BeaconBoxLogin::Ip(TEXT("10.0.0.2")), FString(TEXT("10.0.0.2")));
	TestEqual(TEXT("v6"), BeaconBoxLogin::Ip(TEXT("fe80::1")), FString(TEXT("fe80::1")));
	TestEqual(TEXT("v6 with port"), BeaconBoxLogin::Ip(TEXT("[fd00::5]:7777")), FString(TEXT("fd00::5")));
	return true;
}

#endif
