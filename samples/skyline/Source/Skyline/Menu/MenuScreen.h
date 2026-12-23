// Copyright Remne Technologies AB.

#pragma once

#include "Brushes/SlateRoundedBoxBrush.h"
#include "UI/Screen.h"

class AMenuPlayer;
class UProfile;

/** The main menu. */
class SMenuScreen : public SScreen
{
public:
	SLATE_BEGIN_ARGS(SMenuScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, AMenuPlayer& InPlayer);
	virtual ~SMenuScreen() override;

private:
	static FText LobbyTitle();
	/** The player's picture and name. */
	TSharedRef<SWidget> MakeProfile();
	void ShowProfile();

	TWeakObjectPtr<AMenuPlayer> Player;
	TWeakObjectPtr<UProfile> Profile;
	TWeakObjectPtr<class ULobby> Lobby;
	FDelegateHandle LobbyEntered;
	TSharedPtr<SBox> Picture;
	FSlateRoundedBoxBrush PictureBrush{ FLinearColor::White, 0.f };
	FDelegateHandle ProfileChanged;
};
