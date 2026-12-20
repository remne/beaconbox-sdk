// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class APlayerController;
class UGhostSaves;
class ULook;
struct FCourse;

/** The courses, to race alone. */
class SCoursesPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCoursesPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, APlayerController& InPlayer, const ULook& InLook);

private:
	TSharedRef<SWidget> MakeCourse(const FCourse& Course);
	/** The player's best time, or that there is none. */
	FText GetBest(const FCourse& Course) const;

	TWeakObjectPtr<APlayerController> Player;
	TWeakObjectPtr<UGhostSaves> Ghosts;
	const ULook* Look = nullptr;
};

/** Buttons for the courses side by side, to choose whose times or ghosts a page shows. */
class SCourseTabs : public SCompoundWidget
{
public:
	DECLARE_DELEGATE_OneParam(FChosen, const FCourse&);

	SLATE_BEGIN_ARGS(SCourseTabs) {}
		SLATE_EVENT(FChosen, OnChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const ULook& Look);

private:
	FChosen OnChosen;
	int32 Chosen = 0;
};
