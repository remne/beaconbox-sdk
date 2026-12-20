// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "RaceSounds.generated.h"

class UAudioComponent;
class USoundBase;

/** The music, the countdown and the finish, for the player at this PC. */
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
	virtual void OnWorldBeginPlay(UWorld& World) override;

private:
	UPROPERTY()
	TObjectPtr<USoundBase> MusicSound;
	UPROPERTY()
	TObjectPtr<USoundBase> CountSound;
	UPROPERTY()
	TObjectPtr<USoundBase> GoSound;
	UPROPERTY()
	TObjectPtr<USoundBase> FinishSound;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;
	float MusicPitch = 1;
	/** The number of the countdown heard last, 0 for GO. */
	int32 Counted = 0;
	bool bWasFinished = false;
};
