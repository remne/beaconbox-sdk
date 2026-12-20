// Copyright Remne Technologies AB.

#include "Menu/SettingsPage.h"

#include "Engine/World.h"
#include "Menu/GameSettings.h"
#include "UI/Parts.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float NameWidth = 300;
	constexpr float ChoiceText = 30;
}

void SSettingsPage::Construct(const FArguments& Arguments, const UWorld& InWorld, const ULook& InLook)
{
	World = &InWorld;
	Look = &InLook;

	TArray<FChoice> Qualities;
	const FText Names[] = { LOCTEXT("Low", "LOW"), LOCTEXT("Medium", "MEDIUM"), LOCTEXT("High", "HIGH"), LOCTEXT("Epic", "EPIC") };
	for (int32 Level = 0; Level < UE_ARRAY_COUNT(Names); ++Level)
	{
		Qualities.Add({
			Names[Level],
			[Level] { return UGameSettings::Get().GetOverallScalabilityLevel() == Level; },
			[Level] { UGameSettings::Get().SetQuality(Level); } });
	}

	TArray<FChoice> Volumes;
	for (const int32 Volume : { 0, 25, 50, 75, 100 })
	{
		Volumes.Add({
			Volume == 0 ? LOCTEXT("Silent", "OFF") : FText::AsNumber(Volume),
			[Volume] { return UGameSettings::Get().GetVolume() == Volume; },
			[this, Volume]
			{
				if (World.IsValid())
				{
					UGameSettings::Get().SetVolume(*World, Volume);
				}
			} });
	}

	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	Rows->AddSlot().AutoHeight()[ MakeRow(LOCTEXT("Quality", "GRAPHICS"), Qualities) ];
	// The editor has a window of its own.
	if (!GIsEditor)
	{
		TArray<FChoice> Screens;
		for (const bool bFull : { true, false })
		{
			Screens.Add({
				bFull ? LOCTEXT("FullScreen", "FULL SCREEN") : LOCTEXT("Window", "WINDOW"),
				[bFull] { return UGameSettings::Get().IsFullScreen() == bFull; },
				[bFull] { UGameSettings::Get().SetFullScreen(bFull); } });
		}
		Rows->AddSlot().AutoHeight()[ MakeRow(LOCTEXT("Screen", "SCREEN"), Screens) ];
	}
	Rows->AddSlot().AutoHeight()[ MakeRow(LOCTEXT("Sound", "SOUND"), Volumes) ];
	Rows->AddSlot().AutoHeight().Padding(0, 24, 0, 0)
	[
		Parts::Note(*Look, LOCTEXT("Hint", "If the race does not run smoothly, choose a lower graphics level."))
	];
	ChildSlot[ Rows ];
}

TSharedRef<SWidget> SSettingsPage::MakeRow(const FText& Name, const TArray<FChoice>& Choices)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(NameWidth)[ Parts::Line(*Look, Name, ChoiceText, ULook::Quiet) ] ];
	for (const FChoice& Choice : Choices)
	{
		Row->AddSlot().AutoWidth().Padding(0, 10, 16, 10)
		[
			SNew(SMenuButton, *Look).Height(ChoiceText).Text(Choice.Text)
				.IsChosen_Lambda([IsChosen = Choice.IsChosen] { return IsChosen(); })
				.OnPressed_Lambda([Choose = Choice.Choose] { Choose(); })
		];
	}
	return Row;
}

#undef LOCTEXT_NAMESPACE
