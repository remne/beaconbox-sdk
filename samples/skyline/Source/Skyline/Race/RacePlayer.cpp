// Copyright Remne Technologies AB.

#include "Race/RacePlayer.h"

#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"
#include "Menu/PauseScreen.h"
#include "Race/RaceCamera.h"

ARacePlayer::ARacePlayer()
{
	PlayerCameraManagerClass = ARaceCamera::StaticClass();
}

void ARacePlayer::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ARacePlayer::OpenMenu);
	InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ARacePlayer::OpenMenu);
	// In the editor, Escape ends the game.
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ARacePlayer::OpenMenu);
}

void ARacePlayer::EndPlay(const EEndPlayReason::Type Reason)
{
	CloseMenu();
	Super::EndPlay(Reason);
}

void ARacePlayer::OpenMenu()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Menu.IsValid() || Viewport == nullptr)
	{
		return;
	}
	const TSharedRef<SPauseScreen> Made = SNew(SPauseScreen, *this).OnClosed_UObject(this, &ARacePlayer::CloseMenu);
	Menu = Made;
	Viewport->AddViewportWidgetContent(Made);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Made->GetFocusWidget());
	SetInputMode(Mode);
	SetShowMouseCursor(true);
	if (AHUD* Hud = GetHUD())
	{
		Hud->bShowHUD = false;
	}
	// Keys that are down now would stay down.
	FlushPressedKeys();
	if (GetNetMode() == NM_Standalone)
	{
		SetPause(true);
	}
}

void ARacePlayer::CloseMenu()
{
	if (!Menu.IsValid())
	{
		return;
	}
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
	}
	Menu.Reset();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	if (AHUD* Hud = GetHUD())
	{
		Hud->bShowHUD = true;
	}
	if (GetNetMode() == NM_Standalone)
	{
		SetPause(false);
	}
}
