// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UGameInstance;
class ULobby;
class ULook;
class UServerList;
struct FBeaconBoxLobby;
struct FBeaconBoxLobbyMember;

/** Lobbies: open one, join one, and in one get ready for a series of races. */
class SLobbyPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLobbyPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook);
	virtual ~SLobbyPage() override;

private:
	void Show();
	/** Outside a lobby: the open lobbies. */
	void ShowFound();
	void ShowLobby();
	TSharedRef<SWidget> MakeMember(const FBeaconBoxLobbyMember& Member);
	TSharedRef<SWidget> MakeButton(const TAttribute<FText>& Text, TFunction<void()> Pressed, const TAttribute<bool>& IsChosen = false, bool bSwitch = false);
	/** Several buttons side by side. */
	TSharedRef<SWidget> MakeRow(const TArray<TSharedRef<SWidget>>& Buttons);

	TWeakObjectPtr<ULobby> Lobby;
	TWeakObjectPtr<UServerList> Servers;
	const ULook* Look = nullptr;
	TSharedPtr<SVerticalBox> Rows;
	FDelegateHandle LobbyChanged;
	FDelegateHandle ServersChanged;
};
