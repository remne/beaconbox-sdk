// Copyright Remne Technologies AB.

#include "Menu/AdminPage.h"

#include "Engine/World.h"
#include "Race/RacePlayer.h"
#include "Race/RaceState.h"
#include "UI/Parts.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float RowText = 28;
}

void SAdminPage::Construct(const FArguments& Arguments, ARacePlayer& InPlayer, const ULook& InLook)
{
	Player = &InPlayer;
	Look = &InLook;
	ChildSlot[ SAssignNew(Rows, SVerticalBox) ];
	Show();
}

void SAdminPage::Show()
{
	Rows->ClearChildren();
	if (!Player.IsValid())
	{
		return;
	}
	Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 28)
	[
		SNew(SMenuButton, *Look).Height(RowText).Text(LOCTEXT("NextCourse", "NEXT COURSE"))
		.OnPressed_Lambda([this] { if (Player.IsValid()) { Player->ServerNextCourse(); } })
	];
	const ARaceState* Race = Player->GetWorld()->GetGameState<ARaceState>();
	for (ARunnerState* Runner : Race != nullptr ? Race->GetRanking() : TArray<ARunnerState*>())
	{
		if (Runner == Player->PlayerState)
		{
			continue;
		}
		const TWeakObjectPtr<ARunnerState> Weak(Runner);
		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[
			SNew(SMenuButton, *Look).Height(RowText)
			.Text(FText::Format(LOCTEXT("Kick", "SEND {0} AWAY"), FText::FromString(Runner->GetPlayerName().ToUpper())))
			.OnPressed_Lambda([this, Weak]
			{
				if (Player.IsValid() && Weak.IsValid())
				{
					Player->ServerKick(Weak.Get());
					Show();
				}
			})
		];
	}
	Rows->AddSlot().AutoHeight().Padding(0, 20, 0, 0)
	[
		Parts::Note(*Look, LOCTEXT("AdminNote", "The next course brings everybody along. A runner sent away can join again."))
	];
}

#undef LOCTEXT_NAMESPACE
