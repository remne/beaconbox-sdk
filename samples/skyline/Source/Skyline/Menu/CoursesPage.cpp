// Copyright Remne Technologies AB.

#include "Menu/CoursesPage.h"

#include "BeaconBox/GhostSaves.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Menu/MenuMode.h"
#include "UI/Parts.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float NameText = 44;
	constexpr float TabText = 28;
}

void SCoursesPage::Construct(const FArguments& Arguments, APlayerController& InPlayer, const ULook& InLook)
{
	Player = &InPlayer;
	Look = &InLook;
	Ghosts = InPlayer.GetGameInstance()->GetSubsystem<UGhostSaves>();
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (const FCourse& Course : Courses::All())
	{
		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 44)[ MakeCourse(Course) ];
	}
	Rows->AddSlot().AutoHeight()
	[
		Parts::Note(*Look, LOCTEXT("HostNote", "HOST races with your friends: they join you through BeaconBox. Forward UDP ports 7777 and 7778 in your router to this computer."))
	];
	ChildSlot[ Rows ];
}

TSharedRef<SWidget> SCoursesPage::MakeCourse(const FCourse& Course)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)
			[
				SNew(SMenuButton, *Look).Height(NameText).Text(FText::FromString(Course.Name.ToUpper()))
				.OnPressed_Lambda([this, &Course]
				{
					if (Player.IsValid())
					{
						AMenuMode::StartRace(*Player, Course);
					}
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Parts::Line(*Look, TAttribute<FText>::CreateLambda([this, &Course] { return GetBest(Course); }), TabText, ULook::Quiet)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(32, 0, 0, 0)
			[
				SNew(SMenuButton, *Look).Height(TabText).Text(LOCTEXT("Host", "HOST"))
				.OnPressed_Lambda([this, &Course]
				{
					if (Player.IsValid())
					{
						AMenuMode::HostRace(*Player, Course);
					}
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(16, 4, 0, 0)[ Parts::Note(*Look, Course.About) ];
}

FText SCoursesPage::GetBest(const FCourse& Course) const
{
	const TArray<FSavedGhost> Saved = Ghosts.IsValid() ? Ghosts->GetSaved(Course) : TArray<FSavedGhost>();
	return Saved.IsEmpty()
		? LOCTEXT("NoBest", "NOT FINISHED YET")
		: FText::Format(LOCTEXT("Best", "BEST {0}"), FText::FromString(Parts::TimeText(Saved[0].FinishTime)));
}

void SCourseTabs::Construct(const FArguments& Arguments, const ULook& Look)
{
	OnChosen = Arguments._OnChosen;
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	const TArray<FCourse>& All = Courses::All();
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		Row->AddSlot().AutoWidth().Padding(0, 0, 24, 0)
		[
			SNew(SMenuButton, Look).Height(TabText).Text(FText::FromString(All[Index].Name.ToUpper()))
			.IsChosen_Lambda([this, Index] { return Chosen == Index; })
			.OnPressed_Lambda([this, Index, &All]
			{
				Chosen = Index;
				OnChosen.ExecuteIfBound(All[Index]);
			})
		];
	}
	ChildSlot[ Row ];
}

#undef LOCTEXT_NAMESPACE
