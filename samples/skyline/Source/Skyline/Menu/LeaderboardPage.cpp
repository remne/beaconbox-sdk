// Copyright Remne Technologies AB.

#include "Menu/LeaderboardPage.h"

#include "BeaconBox/Leaderboard.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "Menu/CoursesPage.h"
#include "UI/Parts.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float TabText = 28;
	constexpr float RankWidth = 100;
	constexpr double MillisecondsPerSecond = 1000;
}

void SLeaderboardPage::Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook)
{
	Look = &InLook;
	Board = Game.GetSubsystem<ULeaderboard>();
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ SNew(SCourseTabs, *Look).OnChosen(this, &SLeaderboardPage::ShowCourse) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ MakeRangeButton(LOCTEXT("Top", "TOP"), EBeaconBoxLeaderboardRange::Top) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(24, 0)[ MakeRangeButton(LOCTEXT("Around", "AROUND ME"), EBeaconBoxLeaderboardRange::AroundMe) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeRangeButton(LOCTEXT("FriendsRange", "FRIENDS"), EBeaconBoxLeaderboardRange::Friends) ]
			+ SHorizontalBox::Slot().FillWidth(1)[ SNullWidget::NullWidget ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakePageButton(LOCTEXT("Back", "BACK"), -1) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakePageButton(LOCTEXT("More", "MORE"), 1) ]
		]
		+ SVerticalBox::Slot().FillHeight(1)[ SAssignNew(Rows, SScrollBox) ]
	];
	Changed = Board->OnChanged.AddSP(this, &SLeaderboardPage::Show);
	ShowCourse(Courses::All()[0]);
}

void SLeaderboardPage::ShowCourse(const FCourse& Course)
{
	Board->Show(Course, EBeaconBoxLeaderboardRange::Top);
}

SLeaderboardPage::~SLeaderboardPage()
{
	if (Board.IsValid())
	{
		Board->OnChanged.Remove(Changed);
	}
}

TSharedRef<SWidget> SLeaderboardPage::MakeRangeButton(const FText& Text, EBeaconBoxLeaderboardRange Range)
{
	return SNew(SMenuButton, *Look).Height(TabText).Text(Text)
		.IsChosen_Lambda([this, Range] { return Board.IsValid() && Board->GetRange() == Range; })
		.OnPressed_Lambda([this, Range] { Board->Show(Board->GetCourse(), Range); });
}

TSharedRef<SWidget> SLeaderboardPage::MakePageButton(const FText& Text, int32 Step)
{
	const TSharedRef<SMenuButton> Button = SNew(SMenuButton, *Look).Height(TabText).Text(Text)
		.OnPressed_Lambda([this, Step] { Board->Show(Board->GetCourse(), Board->GetRange(), Board->GetPage() + Step); });
	Button->SetVisibility(TAttribute<EVisibility>::CreateLambda([this, Step]
	{
		const bool bThere = Board.IsValid() && (Step > 0 ? Board->HasNextPage() : Board->GetPage() > 0);
		return bThere ? EVisibility::Visible : EVisibility::Collapsed;
	}));
	return Button;
}

TSharedRef<SWidget> SLeaderboardPage::MakeRow(const FBeaconBoxPlace& Place)
{
	const bool bMine = Place.UserId == Board->GetPlaces().Mine.UserId;
	const FLinearColor& Color = bMine ? ULook::Accent : ULook::Bright;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 8)[ SNew(SBox).WidthOverride(RankWidth)[ Parts::Heading(*Look, FText::AsNumber(Place.Rank), 32) ] ]
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[ Parts::Line(*Look, FText::FromString(Place.GamerTag), 30, Color) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Parts::Heading(*Look, FText::FromString(Parts::TimeText(Place.Score / MillisecondsPerSecond)), 32) ];
}

void SLeaderboardPage::Show()
{
	Rows->ClearChildren();
	if (!Board->GetProblem().IsEmpty())
	{
		Rows->AddSlot()[ Parts::Note(*Look, FText::FromString(Board->GetProblem())) ];
		return;
	}
	const FBeaconBoxPlaces& Places = Board->GetPlaces();
	for (const FBeaconBoxPlace& Place : Places.Places)
	{
		Rows->AddSlot()[ MakeRow(Place) ];
	}
	const bool bSeen = Places.Places.ContainsByPredicate([&Places](const FBeaconBoxPlace& Place) { return Place.UserId == Places.Mine.UserId; });
	if (Places.Mine.Rank == 0)
	{
		Rows->AddSlot().Padding(0, 16)[ Parts::Note(*Look, LOCTEXT("NoTime", "Finish a race to get a place here.")) ];
	}
	else if (!bSeen)
	{
		Rows->AddSlot().Padding(0, 24, 0, 0)[ MakeRow(Places.Mine) ];
	}
}

#undef LOCTEXT_NAMESPACE
