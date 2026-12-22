// Copyright Remne Technologies AB.

#include "Menu/MenuMode.h"

#include "Course/Courses.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Menu/GameSettings.h"
#include "Menu/MenuScreen.h"

namespace
{
	/** In cm/s and cm. */
	constexpr double FlySpeed = 900;
	constexpr double FlyHeight = 900;
	constexpr double FlySide = 700;
	constexpr double FlyAhead = 5000;
	constexpr float FlyView = 80;
}

AMenuMode::AMenuMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AMenuPlayer::StaticClass();
}

void AMenuMode::Open(const UObject& Context)
{
	// The names after game= are in DefaultEngine.ini.
	UGameplayStatics::OpenLevel(&Context, Courses::All()[0].Map, true, TEXT("game=Menu"));
}

void AMenuMode::StartRace(const UObject& Context, const FCourse& Course)
{
	UGameplayStatics::OpenLevel(&Context, Course.Map, true, TEXT("game=Race"));
}

void AMenuMode::HostRace(const UObject& Context, const FCourse& Course)
{
	// A listen server: ABeaconBoxGameMode makes it joinable for friends.
	UGameplayStatics::OpenLevel(&Context, Course.Map, true, TEXT("game=Race?listen"));
}

AMenuPlayer::AMenuPlayer()
{
	PlayerCameraManagerClass = AMenuCamera::StaticClass();
	bShowMouseCursor = true;
}

void AMenuPlayer::BeginPlay()
{
	Super::BeginPlay();
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport == nullptr || !IsLocalController())
	{
		return;
	}
	UGameSettings::Get().Start(*GetWorld());
	const TSharedRef<SMenuScreen> Made = SNew(SMenuScreen, *this);
	Screen = Made;
	Viewport->AddViewportWidgetContent(Made);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Made->GetFocusWidget());
	SetInputMode(Mode);
}

void AMenuPlayer::EndPlay(const EEndPlayReason::Type Reason)
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Screen.IsValid() && Viewport != nullptr)
	{
		Viewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
		SetInputMode(FInputModeGameOnly());
	}
	Screen.Reset();
	Super::EndPlay(Reason);
}

void AMenuCamera::BeginPlay()
{
	Super::BeginPlay();
	Path.Find(*GetWorld());
}

void AMenuCamera::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
	Super::UpdateViewTargetInternal(OutVT, DeltaTime);
	if (Path.GetLength() <= FlyAhead)
	{
		return;
	}
	Distance = FMath::Fmod(Distance + FlySpeed * DeltaTime, Path.GetLength() - FlyAhead);
	const FVector Here = Path.At(Distance);
	const FVector Ahead = Path.At(Distance + FlyAhead);
	const FVector Side = FVector::CrossProduct(FVector::UpVector, (Ahead - Here).GetSafeNormal2D());
	OutVT.POV.Location = Here + Side * FlySide + FVector(0, 0, FlyHeight);
	OutVT.POV.Rotation = (Ahead - OutVT.POV.Location).Rotation();
	OutVT.POV.FOV = FlyView;
}
