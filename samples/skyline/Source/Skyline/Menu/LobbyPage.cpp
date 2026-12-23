// Copyright Remne Technologies AB.

#include "Menu/LobbyPage.h"

#include "BeaconBox/Lobby.h"
#include "BeaconBox/ServerList.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "Race/RaceSeries.h"
#include "UI/Parts.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float RowText = 26;
	constexpr float TeamWidth = 120;
	constexpr float ReadyWidth = 170;
	/** The colors of the teams' runners. */
	const FLinearColor TeamColors[] = { ULook::Accent, FLinearColor(1, 0.8f, 0.1f) };

	FText CourseName(const FString& Id)
	{
		const FCourse* Course = Courses::All().FindByPredicate([&Id](const FCourse& Each) { return Each.Id == Id; });
		return FText::FromString(Course != nullptr ? Course->Name.ToUpper() : Id.ToUpper());
	}

	FText PrivacyText(EBeaconBoxLobbyPrivacy Privacy)
	{
		switch (Privacy)
		{
		case EBeaconBoxLobbyPrivacy::Public:
			return LOCTEXT("Public", "ANYONE CAN JOIN");
		case EBeaconBoxLobbyPrivacy::Invited:
			return LOCTEXT("Invited", "INVITED PLAYERS ONLY");
		default:
			return LOCTEXT("FriendsOnly", "FRIENDS CAN JOIN");
		}
	}
}

void SLobbyPage::Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook)
{
	Look = &InLook;
	Lobby = Game.GetSubsystem<ULobby>();
	Servers = Game.GetSubsystem<UServerList>();
	ChildSlot[ SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(Rows, SVerticalBox) ] ];
	LobbyChanged = Lobby->OnChanged.AddSP(this, &SLobbyPage::Show);
	ServersChanged = Servers->OnChanged.AddSP(this, &SLobbyPage::Show);
	Show();
	if (Lobby->IsIn())
	{
		Servers->Refresh();
	}
	else
	{
		Lobby->Find();
	}
}

SLobbyPage::~SLobbyPage()
{
	if (Lobby.IsValid())
	{
		Lobby->OnChanged.Remove(LobbyChanged);
	}
	if (Servers.IsValid())
	{
		Servers->OnChanged.Remove(ServersChanged);
	}
}

void SLobbyPage::Show()
{
	Rows->ClearChildren();
	if (Lobby->IsIn())
	{
		ShowLobby();
	}
	else
	{
		ShowFound();
	}
	if (!Lobby->GetNews().IsEmpty())
	{
		Rows->AddSlot().AutoHeight().Padding(0, 20, 0, 0)[ Parts::Line(*Look, Lobby->GetNews(), RowText, ULook::Accent) ];
	}
}

void SLobbyPage::ShowFound()
{
	Rows->AddSlot().AutoHeight()[ MakeButton(LOCTEXT("Create", "CREATE A LOBBY"), [this] { Lobby->Create(); }) ];
	Rows->AddSlot().AutoHeight().Padding(0, 8, 0, 24)
	[
		Parts::Note(*Look, LOCTEXT("About", "Race a series of three to five races with friends, alone or in two teams. They join from your profile in BeaconBox, or you invite them there."))
	];
	Rows->AddSlot().AutoHeight()
	[
		MakeRow({ Parts::Line(*Look, LOCTEXT("OpenLobbies", "OPEN LOBBIES"), RowText, ULook::Quiet), MakeButton(LOCTEXT("Refresh", "REFRESH"), [this] { Lobby->Find(); }) })
	];
	for (const FBeaconBoxLobby& Found : Lobby->GetFound())
	{
		const FBeaconBoxLobbyMember* Owner = Found.FindMember(Found.OwnerId);
		const FText Text = FText::Format(LOCTEXT("FoundLobby", "{0}   {1}   {2}/{3}"),
			FText::FromString(Owner != nullptr ? Owner->GamerTag.ToUpper() : FString()),
			CourseName(Found.Settings.FindRef(TEXT("course"))), Found.Members.Num(), Found.MaxMembers);
		const FString LobbyId = Found.LobbyId;
		Rows->AddSlot().AutoHeight()[ MakeButton(Text, [this, LobbyId] { Lobby->Join(LobbyId); }) ];
	}
	if (Lobby->GetFound().IsEmpty())
	{
		Rows->AddSlot().AutoHeight()[ Parts::Note(*Look, LOCTEXT("NoLobbies", "No open lobby. Create one, or join a friend's from BeaconBox.")) ];
	}
}

void SLobbyPage::ShowLobby()
{
	const FBeaconBoxLobby& Now = Lobby->Get();
	const bool bOwner = Lobby->IsOwner();
	const FText Series = FText::Format(LOCTEXT("Series", "{0} · {1} RACES · {2}"), CourseName(Lobby->GetCourse()), Lobby->GetRaces(),
		Lobby->HasTeams() ? LOCTEXT("Teams", "TWO TEAMS") : LOCTEXT("Alone", "EVERYONE FOR THEMSELVES"));
	Rows->AddSlot().AutoHeight()[ Parts::Line(*Look, Series, 34) ];
	Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 16)[ Parts::Line(*Look, PrivacyText(Now.Privacy), 22, ULook::Quiet) ];
	if (bOwner)
	{
		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 16)
		[
			MakeRow({
				MakeButton(LOCTEXT("Course", "COURSE"), [this] { Lobby->NextCourse(); }),
				MakeButton(LOCTEXT("Races", "RACES"), [this] { Lobby->NextRaces(); }),
				MakeButton(LOCTEXT("TeamsSwitch", "TEAMS"), [this] { Lobby->SwitchTeams(); }, Lobby->HasTeams(), true),
				MakeButton(LOCTEXT("Privacy", "WHO CAN JOIN"), [this] { Lobby->NextPrivacy(); }),
			})
		];
	}
	for (const FBeaconBoxLobbyMember& Member : Now.Members)
	{
		Rows->AddSlot().AutoHeight()[ MakeMember(Member) ];
	}
	const FBeaconBoxLobbyMember* Me = Lobby->Me();
	TArray<TSharedRef<SWidget>> Mine{ MakeButton(LOCTEXT("ReadySwitch", "READY"), [this] { Lobby->SwitchReady(); }, Me != nullptr && ULobby::IsReady(*Me), true) };
	if (Lobby->HasTeams())
	{
		Mine.Add(MakeButton(LOCTEXT("SwitchTeam", "SWITCH TEAM"), [this] { Lobby->SwitchTeam(); }));
	}
	Mine.Add(MakeButton(LOCTEXT("Leave", "LEAVE THE LOBBY"), [this] { Lobby->Leave(); }));
	Rows->AddSlot().AutoHeight().Padding(0, 16, 0, 16)[ MakeRow(Mine) ];

	if (Now.bInMatch)
	{
		Rows->AddSlot().AutoHeight()[ Parts::Note(*Look, LOCTEXT("InMatch", "The series is on.")) ];
		return;
	}
	if (!bOwner)
	{
		Rows->AddSlot().AutoHeight()[ Parts::Note(*Look, LOCTEXT("OwnerStarts", "When everyone is ready, the owner starts the series.")) ];
		return;
	}
	if (!Lobby->IsEveryoneReady())
	{
		Rows->AddSlot().AutoHeight()[ Parts::Note(*Look, LOCTEXT("Waiting", "Waiting for a second racer, and for everyone to be ready.")) ];
		return;
	}
	Rows->AddSlot().AutoHeight()[ MakeButton(LOCTEXT("StartHere", "START ON YOUR PC"), [this] { Lobby->StartHere(); }) ];
	Rows->AddSlot().AutoHeight().Padding(0, 4, 0, 12)
	[
		Parts::Note(*Look, LOCTEXT("StartHereAbout", "Your game is the server for the whole series. Friends reach it over the internet: forward the game's UDP ports to this PC."))
	];
	// On a server everyone races as usual; the series is for the owner's PC.
	for (const FBeaconBoxServerEntry& Server : Servers->GetServers())
	{
		if (!Server.bPasswordProtected && Server.Players + Now.Members.Num() <= Server.MaxPlayers)
		{
			Rows->AddSlot().AutoHeight()
			[
				MakeButton(FText::Format(LOCTEXT("StartOn", "START ON {0}"), FText::FromString(Server.Name.ToUpper())), [this, Server] { Lobby->StartOn(Server); })
			];
		}
	}
}

TSharedRef<SWidget> SLobbyPage::MakeMember(const FBeaconBoxLobbyMember& Member)
{
	const bool bOwnerRow = Member.UserId == Lobby->Get().OwnerId;
	const FText Name = bOwnerRow ? FText::Format(LOCTEXT("OwnerName", "{0}  (OWNER)"), FText::FromString(Member.GamerTag)) : FText::FromString(Member.GamerTag);
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[ Parts::Line(*Look, Name, RowText) ];
	if (Lobby->HasTeams())
	{
		const int32 Team = ULobby::TeamOf(Member);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(TeamWidth)[ Parts::Line(*Look, FText::FromString(URaceSeries::TeamName(Team)), RowText, TeamColors[Team]) ]
		];
	}
	const bool bReady = ULobby::IsReady(Member);
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
	[
		SNew(SBox).WidthOverride(ReadyWidth)
		[
			Parts::Line(*Look, bReady ? LOCTEXT("IsReady", "READY") : LOCTEXT("IsNotReady", "NOT READY"), RowText, bReady ? ULook::Accent : ULook::Quiet)
		]
	];
	if (Lobby->IsOwner() && !bOwnerRow)
	{
		const FString UserId = Member.UserId;
		Row->AddSlot().AutoWidth()[ MakeButton(LOCTEXT("Kick", "REMOVE"), [this, UserId] { Lobby->Kick(UserId); }) ];
	}
	return Row;
}

TSharedRef<SWidget> SLobbyPage::MakeButton(const TAttribute<FText>& Text, TFunction<void()> Pressed, const TAttribute<bool>& IsChosen, bool bSwitch)
{
	return SNew(SMenuButton, *Look).Height(RowText).Text(Text).IsChosen(IsChosen).IsSwitch(bSwitch)
		.OnPressed_Lambda([Pressed = MoveTemp(Pressed)] { Pressed(); });
}

TSharedRef<SWidget> SLobbyPage::MakeRow(const TArray<TSharedRef<SWidget>>& Buttons)
{
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const TSharedRef<SWidget>& Button : Buttons)
	{
		Row->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[ Button ];
	}
	return Row;
}

#undef LOCTEXT_NAMESPACE
