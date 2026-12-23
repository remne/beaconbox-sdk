// Copyright Remne Technologies AB.

#include "Menu/PauseScreen.h"

#include "BeaconBox/Lobby.h"
#include "BeaconBox/OpenRace.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Menu/AdminPage.h"
#include "Menu/FriendsPage.h"
#include "Menu/MenuMode.h"
#include "Menu/SettingsPage.h"
#include "Race/RacePlayer.h"
#include "Race/RaceState.h"
#include "UI/Look.h"

#define LOCTEXT_NAMESPACE "Skyline"

void SPauseScreen::Construct(const FArguments& Arguments, APlayerController& InPlayer)
{
	Player = &InPlayer;
	OnClosed = Arguments._OnClosed;
	const UGameInstance& Game = *InPlayer.GetGameInstance();
	const bool bAlone = InPlayer.GetNetMode() == NM_Standalone;
	Build(ULook::Get(InPlayer), LOCTEXT("Pause", "PAUSE"), bAlone ? LOCTEXT("Waits", "THE RACE WAITS") : LOCTEXT("GoesOn", "THE RACE GOES ON"));
	AddButton(LOCTEXT("Continue", "CONTINUE"), [this] { OnClosed.ExecuteIfBound(); });
	if (!bAlone)
	{
		AddPage(LOCTEXT("FriendsPage", "FRIENDS"), [this, &Game] { return SNew(SFriendsPage, Game, *Look); });
		UOpenRace* OpenRace = Game.GetSubsystem<UOpenRace>();
		AddButton(
			TAttribute<FText>::CreateLambda([OpenRace] { return OpenRace->DoFriendsJoin() ? LOCTEXT("JoinOn", "FRIENDS CAN JOIN") : LOCTEXT("JoinOff", "FRIENDS CANNOT JOIN"); }),
			[OpenRace] { OpenRace->SetFriendsJoin(!OpenRace->DoFriendsJoin()); });
		const ARunnerState* Me = InPlayer.GetPlayerState<ARunnerState>();
		ARacePlayer* Racer = Cast<ARacePlayer>(&InPlayer);
		if (Me != nullptr && Me->bAdmin && Racer != nullptr)
		{
			AddPage(LOCTEXT("Admin", "ADMIN"), [this, Racer] { return SNew(SAdminPage, *Racer, *Look); });
		}
	}
	AddPage(LOCTEXT("Settings", "SETTINGS"), [this, &InPlayer] { return SNew(SSettingsPage, *InPlayer.GetWorld(), *Look); });
	AddButton(LOCTEXT("Leave", "LEAVE"), [this]
	{
		if (Player.IsValid())
		{
			// The owner of a lobby takes everyone back to it.
			if (ULobby* Lobby = Player->GetGameInstance()->GetSubsystem<ULobby>())
			{
				Lobby->EndMatch();
			}
			AMenuMode::Open(*Player);
		}
	});
}

FReply SPauseScreen::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Key)
{
	if (Key.GetKey() == EKeys::Escape || Key.GetKey() == EKeys::Gamepad_Special_Right || Key.GetKey() == EKeys::Gamepad_FaceButton_Right)
	{
		OnClosed.ExecuteIfBound();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

#undef LOCTEXT_NAMESPACE
