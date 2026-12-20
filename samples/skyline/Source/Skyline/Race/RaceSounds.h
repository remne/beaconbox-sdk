// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "RaceSounds.generated.h"

class UAudioComponent;
class USoundBase;

/** The music of the menu or the course, the countdown and the finish, for the player at this PC. */
UCLASS()
class SKYLINE_API URaceSounds : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	URaceSounds();

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	/** Of the menu and of each course, by name. */
	UPROPERTY()
	TMap<FString, TObjectPtr<USoundBase>> MusicSounds;
	UPROPERTY()
	TObjectPtr<USoundBase> CountSound;
	UPROPERTY()
	TObjectPtr<USoundBase> GoSound;
	UPROPERTY()
	TObjectPtr<USoundBase> FinishSound;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;
	float MusicPitch = 1;
	bool bMusicStarted = false;

	/** Once the game state is there, which tells the menu from a race. */
	void StartMusic(const UWorld& World);
	/** The number of the countdown heard last, 0 for GO. */
	int32 Counted = 0;
	bool bWasFinished = false;
};
