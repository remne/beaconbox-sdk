// Copyright Remne Technologies AB.

#include "Menu/ServersPage.h"

#include "BeaconBox/Joining.h"
#include "BeaconBox/ServerList.h"
#include "Engine/GameInstance.h"
#include "UI/Parts.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float RowText = 26;
	constexpr float SearchWidth = 150;
	constexpr float StateWidth = 220;
	constexpr float PlayersWidth = 110;
	constexpr float PingWidth = 130;

	TSharedRef<SWidget> Column(const ULook& Look, const FText& Text, float Width, const FSlateColor& Color)
	{
		return SNew(SBox).WidthOverride(Width).HAlign(HAlign_Right)[ Parts::Line(Look, Text, RowText, Color) ];
	}
}

void SServersPage::Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook)
{
	Look = &InLook;
	List = Game.GetSubsystem<UServerList>();
	Joining = Game.GetSubsystem<UJoining>();
	TextStyle = Parts::TextBoxStyle(InLook);
	FBeaconBoxServerQuery& Query = List->Query;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(SearchWidth)
				[
					SNew(SEditableTextBox).Style(&TextStyle)
					.Text(FText::FromString(Query.Name))
					.HintText(LOCTEXT("Search", "Search"))
					.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
					{
						if (List.IsValid() && List->Query.Name != Text.ToString())
						{
							List->Query.Name = Text.ToString();
							List->Refresh();
						}
					})
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)[ MakeFilter(LOCTEXT("NotFull", "NOT FULL"), &Query.bNotFull) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeFilter(LOCTEXT("NotEmpty", "NOT EMPTY"), &Query.bNotEmpty) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)[ MakeFilter(LOCTEXT("NoPassword", "NO PASSWORD"), &Query.bNoPassword) ]
			+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right)
			[
				SNew(SMenuButton, *Look).Height(RowText).Text(LOCTEXT("Refresh", "REFRESH"))
				.OnPressed_Lambda([this] { List->Refresh(); })
			]
		]
		+ SVerticalBox::Slot().FillHeight(1)[ SAssignNew(Rows, SScrollBox) ]
	];
	Changed = List->OnChanged.AddSP(this, &SServersPage::Show);
	List->Refresh();
}

SServersPage::~SServersPage()
{
	if (List.IsValid())
	{
		List->OnChanged.Remove(Changed);
	}
}

TSharedRef<SWidget> SServersPage::MakeFilter(const FText& Text, bool* bValue)
{
	// The value lives in the list, which lives as long as the game.
	return SNew(SMenuButton, *Look).Height(RowText).Text(Text).IsSwitch(true)
		.IsChosen_Lambda([bValue] { return *bValue; })
		.OnPressed_Lambda([this, bValue]
		{
			*bValue = !*bValue;
			List->Refresh();
		});
}

TSharedRef<SWidget> SServersPage::MakeRow(const FBeaconBoxServerEntry& Server)
{
	FText State = Server.bPasswordProtected ? LOCTEXT("Password", "PASSWORD") : FText::FromString(Server.Map.ToUpper());
	if (Server.Operator == EBeaconBoxServerOperator::Community)
	{
		State = LOCTEXT("Community", "COMMUNITY");
	}
	if (Server.Friends > 0)
	{
		State = FText::Format(LOCTEXT("Friends", "{0} {0}|plural(one=FRIEND,other=FRIENDS)"), Server.Friends);
	}
	const FText Players = FText::Format(LOCTEXT("Players", "{0}/{1}"), Server.Players, Server.MaxPlayers);
	const FText Ping = Server.Ping < 0 ? LOCTEXT("NoPing", "-") : FText::Format(LOCTEXT("Ping", "{0} MS"), Server.Ping);
	return SNew(SMenuButton, *Look).Height(RowText)
		.OnPressed_Lambda([this, Server] { Joining->Join(Server); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)[ Parts::Line(*Look, FText::FromString(Server.Name), RowText) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Column(*Look, State, StateWidth, Server.Friends > 0 ? ULook::Accent : ULook::Quiet) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Column(*Look, Players, PlayersWidth, ULook::Bright) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Column(*Look, Ping, PingWidth, ULook::Quiet) ]
		];
}

void SServersPage::Show()
{
	Rows->ClearChildren();
	if (!List->GetProblem().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, FText::FromString(List->GetProblem())) ];
		return;
	}
	for (const FBeaconBoxServerEntry& Server : List->GetServers())
	{
		Rows->AddSlot()[ MakeRow(Server) ];
	}
	if (List->GetServers().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, List->IsLoading() ? LOCTEXT("Loading", "Looking for servers") : LOCTEXT("NoServers", "No server matches. Race alone, or change the filters.")) ];
	}
}

#undef LOCTEXT_NAMESPACE
