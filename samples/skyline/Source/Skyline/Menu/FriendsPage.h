// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class UFriends;
class UGameInstance;
class ULook;
class UOpenRace;
struct FBeaconBoxFriend;

/** The friends and what they do, with a button to invite them. */
class SFriendsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SFriendsPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook);
	virtual ~SFriendsPage() override;

private:
	void Show();
	TSharedRef<SWidget> MakeRow(const FBeaconBoxFriend& Friend);

	TWeakObjectPtr<UFriends> Friends;
	TWeakObjectPtr<UOpenRace> OpenRace;
	const ULook* Look = nullptr;
	TSharedPtr<SScrollBox> Rows;
	FDelegateHandle Changed;
};
