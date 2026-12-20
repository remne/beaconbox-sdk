// Copyright Remne Technologies AB.

#include "Menu/JoinNotice.h"

#include "BeaconBox/Joining.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/Parts.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float Width = 760;
}

void SJoinNotice::Construct(const FArguments& Arguments, UJoining& InJoining, const ULook& InLook)
{
	Joining = &InJoining;
	Look = &InLook;
	TextStyle = Parts::TextBoxStyle(InLook);
	Changed = InJoining.OnChanged.AddSP(this, &SJoinNotice::Show);
	Show();
}

SJoinNotice::~SJoinNotice()
{
	if (Joining.IsValid())
	{
		Joining->OnChanged.Remove(Changed);
	}
}

void SJoinNotice::Show()
{
	Password.Reset();
	const EJoinStep Step = Joining->GetStep();
	SetVisibility(Step == EJoinStep::None ? EVisibility::Collapsed : EVisibility::Visible);
	if (Step == EJoinStep::None)
	{
		ChildSlot[ SNullWidget::NullWidget ];
		return;
	}
	const FText Title = Step == EJoinStep::Going ? LOCTEXT("Going", "JOINING") : Step == EJoinStep::Password ? LOCTEXT("Locked", "PASSWORD") : LOCTEXT("Failed", "NO CONNECTION");
	const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Parts::Heading(*Look, Title) ];
	if (Step == EJoinStep::Failed)
	{
		Box->AddSlot().AutoHeight().Padding(0, 16)[ Parts::Note(*Look, FText::FromString(Joining->GetProblem())) ];
	}
	if (Step != EJoinStep::Going)
	{
		Box->AddSlot().AutoHeight().Padding(0, 20)
		[
			SAssignNew(Password, SEditableTextBox)
			.Style(&TextStyle)
			.IsPassword(true)
			.HintText(LOCTEXT("PasswordHint", "Password, if the server has one"))
			.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How)
			{
				if (How == ETextCommit::OnEnter)
				{
					Go();
				}
			})
		];
		Box->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SMenuButton, *Look).Height(32)
				.Text(Step == EJoinStep::Failed ? LOCTEXT("Again", "TRY AGAIN") : LOCTEXT("Join", "JOIN"))
				.OnPressed_Lambda([this] { Go(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(24, 0)
			[
				SNew(SMenuButton, *Look).Height(32).Text(LOCTEXT("Back", "BACK"))
				.OnPressed_Lambda([this] { Joining->GiveUp(); })
			]
		];
	}
	ChildSlot
	[
		SNew(SBorder).BorderImage(Parts::PanelBrush()).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(Width)
			[
				SNew(SBorder).BorderImage(Parts::PanelBrush()).Padding(48)[ Box ]
			]
		]
	];
	if (Password.IsValid())
	{
		FSlateApplication::Get().SetKeyboardFocus(Password);
	}
}

void SJoinNotice::Go()
{
	if (Joining.IsValid() && Password.IsValid())
	{
		Joining->JoinWith(Password->GetText().ToString());
	}
}

#undef LOCTEXT_NAMESPACE
