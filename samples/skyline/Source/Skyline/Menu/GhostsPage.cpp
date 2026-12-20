// Copyright Remne Technologies AB.

#include "Menu/GhostsPage.h"

#include "BeaconBox/GhostSaves.h"
#include "Engine/GameInstance.h"
#include "UI/Parts.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float RowText = 30;
	constexpr float TimeWidth = 240;
}

void SGhostsPage::Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook)
{
	Look = &InLook;
	Ghosts = Game.GetSubsystem<UGhostSaves>();
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1)[ SAssignNew(Rows, SScrollBox) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 0)
		[
			Parts::Note(*Look, LOCTEXT("About", "Your best runs, from all your PCs. Choose the one that rolls along when you race alone."))
		]
	];
	Changed = Ghosts->OnChanged.AddSP(this, &SGhostsPage::Show);
	Show();
	Ghosts->Refresh();
}

SGhostsPage::~SGhostsPage()
{
	if (Ghosts.IsValid())
	{
		Ghosts->OnChanged.Remove(Changed);
	}
}

TSharedRef<SWidget> SGhostsPage::MakeRow(const FSavedGhost& Ghost)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1)
		[
			SNew(SMenuButton, *Look).Height(RowText)
			.IsChosen_Lambda([this, Path = Ghost.Path] { return Ghosts.IsValid() && Ghosts->GetRivalPath() == Path; })
			.OnPressed_Lambda([this, Path = Ghost.Path] { Ghosts->Choose(Path); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(TimeWidth)[ Parts::Heading(*Look, FText::FromString(Parts::TimeText(Ghost.FinishTime)), RowText) ] ]
				+ SHorizontalBox::Slot().FillWidth(1)[ Parts::Line(*Look, FText::AsDate(Ghost.SavedAt, EDateTimeStyle::Medium), RowText, ULook::Quiet) ]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SMenuButton, *Look).Height(RowText).Text(LOCTEXT("Delete", "DELETE"))
			.OnPressed_Lambda([this, Path = Ghost.Path] { Ghosts->Delete(Path); })
		];
}

void SGhostsPage::Show()
{
	Rows->ClearChildren();
	if (!Ghosts->GetProblem().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, FText::FromString(Ghosts->GetProblem())) ];
	}
	if (Ghosts->GetSaved().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, LOCTEXT("NoGhosts", "None yet. Finish a race, and your run is saved here.")) ];
		return;
	}
	for (const FSavedGhost& Ghost : Ghosts->GetSaved())
	{
		Rows->AddSlot()[ MakeRow(Ghost) ];
	}
	Rows->AddSlot()
	[
		SNew(SMenuButton, *Look).Height(RowText).Text(LOCTEXT("Nobody", "NO GHOST"))
		.IsChosen_Lambda([this] { return Ghosts.IsValid() && Ghosts->GetRivalPath().IsEmpty(); })
		.OnPressed_Lambda([this] { Ghosts->Choose(FString()); })
	];
}

#undef LOCTEXT_NAMESPACE
