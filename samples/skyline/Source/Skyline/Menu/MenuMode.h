// Copyright Remne Technologies AB.

#pragma once

#include "Camera/PlayerCameraManager.h"
#include "Course/CoursePath.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "MenuMode.generated.h"

class SWidget;
struct FCourse;

/** The menu, with the course behind it. */
UCLASS()
class SKYLINE_API AMenuMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMenuMode();

	/** Leaves the race, or a server, for the menu. */
	static void Open(const UObject& Context);
	/** Starts a race alone. */
	static void StartRace(const UObject& Context, const FCourse& Course);
	/** Hosts a race: friends join the player's game through BeaconBox. */
	static void HostRace(const UObject& Context, const FCourse& Course);
};

/** Somebody in the menu: has the mouse and no robot. */
UCLASS()
class SKYLINE_API AMenuPlayer : public APlayerController
{
	GENERATED_BODY()

public:
	AMenuPlayer();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TSharedPtr<SWidget> Screen;
};

/** Flies slowly along the course, over and over. */
UCLASS()
class SKYLINE_API AMenuCamera : public APlayerCameraManager
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;

private:
	FCoursePath Path;
	double Distance = 0;
};
