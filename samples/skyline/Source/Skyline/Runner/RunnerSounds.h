// Copyright Remne Technologies AB.

#pragma once

#include "Components/ActorComponent.h"
#include "RunnerSounds.generated.h"

class ARunner;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;

/**
 * What a runner sounds like: its wheel, a slide along a wall, jumps, landings
 * and dashes, and the wind for its own player. Like URunnerEffects it only
 * looks at how the runner moves.
 */
UCLASS()
class SKYLINE_API URunnerSounds : public UActorComponent
{
	GENERATED_BODY()

public:
	URunnerSounds();

	/** Once per frame. */
	void Play(const ARunner& Runner, bool bDashing, float DeltaSeconds);

private:
	/** A sound that always runs and is mostly silent. */
	struct FLoop
	{
		TWeakObjectPtr<UAudioComponent> Sound;
		float Volume = 0;
	};

	void Turn(FLoop& Loop, USoundBase* Sound, const ARunner& Runner, float Volume, float Pitch, float DeltaSeconds);
	void Once(USoundBase* Sound, const ARunner& Runner, float Volume = 1) const;

	UPROPERTY()
	TObjectPtr<USoundBase> WheelSound;
	UPROPERTY()
	TObjectPtr<USoundBase> SlideSound;
	UPROPERTY()
	TObjectPtr<USoundBase> WindSound;
	UPROPERTY()
	TObjectPtr<USoundBase> DashSound;
	UPROPERTY()
	TObjectPtr<USoundBase> JumpSound;
	UPROPERTY()
	TObjectPtr<USoundBase> LandSound;
	UPROPERTY()
	TObjectPtr<USoundBase> FallSound;
	UPROPERTY()
	TObjectPtr<USoundBase> BoostSound;
	UPROPERTY()
	TObjectPtr<USoundBase> StumbleSound;
	/** How far away it is heard. */
	UPROPERTY()
	TObjectPtr<USoundAttenuation> Distance;

	FLoop Wheel;
	FLoop Slide;
	FLoop Wind;
	bool bWasDashing = false;
	bool bWasOnGround = true;
	bool bWasOnWall = false;
	bool bWasBoosting = false;
	bool bWasStumbling = false;
	double LastUpSpeed = 0;
	int32 LastFalls = 0;
};
