// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class ARacePlayer;
class ULook;
class SVerticalBox;

/**
 * What an admin of the server may do: send runners away and go on to the
 * next course. Admins are listed with -Admins= on the server; a player who
 * hosts is one (FR-SDK-23).
 */
class SAdminPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAdminPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, ARacePlayer& InPlayer, const ULook& InLook);

private:
	void Show();

	TWeakObjectPtr<ARacePlayer> Player;
	const ULook* Look = nullptr;
	TSharedPtr<SVerticalBox> Rows;
};
