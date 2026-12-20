// Copyright Remne Technologies AB.

#include "Menu/FriendsPage.h"

#include "BeaconBox/Friends.h"
#include "BeaconBox/OpenRace.h"
#include "Engine/GameInstance.h"
#include "UI/Parts.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float RowText = 28;
	constexpr float NameWidth = 320;
	constexpr float InviteWidth = 190;

	FText StatusText(const FBeaconBoxFriend& Friend)
	{
		switch (Friend.Status)
		{
		case EBeaconBoxFriendStatus::InThisGame:
			return Friend.RichPresence.IsEmpty() ? LOCTEXT("InThisGame", "Plays Skyline") : FText::FromString(Friend.RichPresence);
		case EBeaconBoxFriendStatus::InAnotherGame:
			return LOCTEXT("InAnotherGame", "Plays another game");
		case EBeaconBoxFriendStatus::Online:
			return LOCTEXT("Online", "Online");
		case EBeaconBoxFriendStatus::Away:
			return LOCTEXT("Away", "Away");
		default:
			return LOCTEXT("Offline", "Offline");
		}
	}
}

void SFriendsPage::Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook)
{
	Look = &InLook;
	Friends = Game.GetSubsystem<UFriends>();
	OpenRace = Game.GetSubsystem<UOpenRace>();
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1)[ SAssignNew(Rows, SScrollBox) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 0)
		[
			Parts::Note(*Look, OpenRace->IsOpen() ? LOCTEXT("CanInvite", "They get the invitation in BeaconBox.") : LOCTEXT("CannotInvite", "To invite friends, join a server with a free place and let friends join."))
		]
	];
	Changed = Friends->OnChanged.AddSP(this, &SFriendsPage::Show);
	Friends->Refresh();
}

SFriendsPage::~SFriendsPage()
{
	if (Friends.IsValid())
	{
		Friends->OnChanged.Remove(Changed);
	}
}

TSharedRef<SWidget> SFriendsPage::MakeRow(const FBeaconBoxFriend& Friend)
{
	const bool bOnline = Friend.Status != EBeaconBoxFriendStatus::Offline;
	TSharedRef<SWidget> Invite = SNullWidget::NullWidget;
	if (Friends->WasInvited(Friend.UserId))
	{
		Invite = Parts::Line(*Look, LOCTEXT("Invited", "INVITED"), RowText, ULook::Quiet);
	}
	else if (bOnline && OpenRace->IsOpen())
	{
		Invite = SNew(SMenuButton, *Look).Height(RowText).Text(LOCTEXT("Invite", "INVITE"))
			.OnPressed_Lambda([this, UserId = Friend.UserId] { Friends->Invite(UserId); });
	}
	const FLinearColor& Color = Friend.Status == EBeaconBoxFriendStatus::InThisGame ? ULook::Accent : ULook::Quiet;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 10)
		[
			SNew(SBox).WidthOverride(NameWidth)[ Parts::Line(*Look, FText::FromString(Friend.GamerTag), RowText, bOnline ? ULook::Bright : ULook::Quiet) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[ Parts::Line(*Look, StatusText(Friend), RowText, Color) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(InviteWidth)[ Invite ] ];
}

void SFriendsPage::Show()
{
	Rows->ClearChildren();
	if (!Friends->GetProblem().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, FText::FromString(Friends->GetProblem())) ];
	}
	for (const FBeaconBoxFriend& Friend : Friends->GetFriends())
	{
		Rows->AddSlot()[ MakeRow(Friend) ];
	}
	if (Friends->GetFriends().IsEmpty() && Friends->GetProblem().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, LOCTEXT("NoFriends", "No friends yet. Add them in BeaconBox.")) ];
	}
}

#undef LOCTEXT_NAMESPACE
