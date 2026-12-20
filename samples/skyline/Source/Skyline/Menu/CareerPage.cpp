// Copyright Remne Technologies AB.

#include "Menu/CareerPage.h"

#include "BeaconBox/Career.h"
#include "Engine/GameInstance.h"
#include "UI/Parts.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float BarWidth = 260;
	constexpr float BarHeight = 8;
}

void SCareerPage::Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook)
{
	Look = &InLook;
	Career = Game.GetSubsystem<UCareer>();
	ChildSlot[ SAssignNew(Rows, SScrollBox) ];
	Changed = Career->OnChanged.AddSP(this, &SCareerPage::Show);
	Career->Refresh();
}

SCareerPage::~SCareerPage()
{
	if (Career.IsValid())
	{
		Career->OnChanged.Remove(Changed);
	}
}

TSharedRef<SWidget> SCareerPage::MakeStats()
{
	const TMap<FString, double>& Stats = Career->GetProgress().Stats;
	const TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	const auto Add = [this, &Stats, &Box](const TCHAR* Name, const FText& Label)
	{
		Box->AddSlot().FillWidth(1)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Parts::Heading(*Look, FText::AsNumber(FMath::RoundToInt64(Stats.FindRef(Name))), 44) ]
			+ SVerticalBox::Slot().AutoHeight()[ Parts::Line(*Look, Label, 20, ULook::Quiet) ]
		];
	};
	Add(TEXT("races"), LOCTEXT("Races", "RACES"));
	Add(TEXT("wins"), LOCTEXT("Wins", "WON"));
	Add(TEXT("distance"), LOCTEXT("Distance", "METERS"));
	Add(TEXT("falls"), LOCTEXT("Falls", "FALLS"));
	return Box;
}

TSharedRef<SWidget> SCareerPage::MakeRow(const FBeaconBoxAchievement& Achievement)
{
	const FText Name = Achievement.bSecret ? LOCTEXT("Secret", "Secret") : FText::FromString(Achievement.Name.IsEmpty() ? Achievement.ApiName : Achievement.Name);
	const FText Description = Achievement.bSecret ? LOCTEXT("SecretText", "Find out how to get it.") : FText::FromString(Achievement.Description);
	TSharedRef<SWidget> State = SNullWidget::NullWidget;
	if (Achievement.bUnlocked)
	{
		State = Parts::Line(*Look, LOCTEXT("Unlocked", "UNLOCKED"), 24, ULook::Accent);
	}
	else if (Achievement.Goal > 1)
	{
		const float Share = static_cast<float>(FMath::Clamp(Achievement.Progress / Achievement.Goal, 0.0, 1.0));
		State = SNew(SBox).WidthOverride(BarWidth).HeightOverride(BarHeight)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SBorder).BorderImage(Parts::WhiteBrush()).BorderBackgroundColor(FSlateColor(ULook::Empty)) ]
			+ SOverlay::Slot().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(BarWidth * Share)[ SNew(SBorder).BorderImage(Parts::WhiteBrush()).BorderBackgroundColor(FSlateColor(ULook::Accent)) ]
			]
		];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 10)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Parts::Line(*Look, Name, 30, Achievement.bUnlocked ? ULook::Bright : ULook::Quiet) ]
			+ SVerticalBox::Slot().AutoHeight()[ Parts::Line(*Look, Description, 22, ULook::Quiet) ]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ State ];
}

void SCareerPage::Show()
{
	Rows->ClearChildren();
	if (!Career->GetProblem().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, FText::FromString(Career->GetProblem())) ];
		return;
	}
	Rows->AddSlot().Padding(0, 0, 0, 24)[ MakeStats() ];
	for (const FBeaconBoxAchievement& Achievement : Career->GetProgress().Achievements)
	{
		Rows->AddSlot()[ MakeRow(Achievement) ];
	}
}

#undef LOCTEXT_NAMESPACE
