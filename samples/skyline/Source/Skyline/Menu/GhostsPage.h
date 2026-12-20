// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class UGameInstance;
class UGhostSaves;
class ULook;
struct FCourse;
struct FSavedGhost;

/** The saved runs: which one to race against, and which one to delete. */
class SGhostsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGhostsPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook);
	virtual ~SGhostsPage() override;

private:
	void Show();
	void ShowCourse(const FCourse& NewCourse);
	TSharedRef<SWidget> MakeRow(const FSavedGhost& Ghost);

	TWeakObjectPtr<UGhostSaves> Ghosts;
	const FCourse* Course = nullptr;
	const ULook* Look = nullptr;
	TSharedPtr<SScrollBox> Rows;
	FDelegateHandle Changed;
};
