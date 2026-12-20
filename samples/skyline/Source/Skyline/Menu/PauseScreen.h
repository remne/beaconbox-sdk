// Copyright Remne Technologies AB.

#pragma once

#include "UI/Screen.h"

class APlayerController;

/** The menu during a race. */
class SPauseScreen : public SScreen
{
public:
	SLATE_BEGIN_ARGS(SPauseScreen) {}
		SLATE_EVENT(FSimpleDelegate, OnClosed)
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, APlayerController& InPlayer);

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Key) override;

private:
	TWeakObjectPtr<APlayerController> Player;
	FSimpleDelegate OnClosed;
};
