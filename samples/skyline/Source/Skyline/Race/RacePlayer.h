// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/PlayerController.h"
#include "RacePlayer.generated.h"

class ARunnerState;
class SWidget;

/** A player, with the camera of the race and the pause menu. */
UCLASS()
class SKYLINE_API ARacePlayer : public APlayerController
{
	GENERATED_BODY()

public:
	ARacePlayer();

	/** For admins: the server sends the runner away. */
	UFUNCTION(Server, Reliable)
	void ServerKick(ARunnerState* Runner);

	/** For admins: everybody goes on to the next course. */
	UFUNCTION(Server, Reliable)
	void ServerNextCourse();

protected:
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** A race alone waits meanwhile. */
	void OpenMenu();
	void CloseMenu();

	TSharedPtr<SWidget> Menu;
};
