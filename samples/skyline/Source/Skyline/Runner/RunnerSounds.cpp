// Copyright Remne Technologies AB.

#include "Runner/RunnerSounds.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Race/RaceState.h"
#include "Runner/Runner.h"
#include "Runner/RunnerMovement.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Heard fully within the first distance, and no more after the second one on top, in cm. */
	constexpr float NearDistance = 900;
	constexpr float FadeDistance = 4500;
	/** Loops change their volume at this speed. */
	constexpr float LoopSpeed = 9;

	constexpr float WheelLoud = 0.3f;
	constexpr float SlideLoud = 0.4f;
	constexpr float WindLoud = 0.8f;
	/** Going up faster than this, in cm/s, it has jumped and not rolled over an edge. */
	constexpr double JumpSpeed = 250;
	/** A landing at this speed is as loud as it gets. */
	constexpr double LandSpeed = 1800;

	USoundBase* Find(const TCHAR* Name)
	{
		const ConstructorHelpers::FObjectFinder<USoundBase> Sound(*FString::Printf(TEXT("/Game/Sounds/%s.%s"), Name, Name));
		return Sound.Object;
	}
}

URunnerSounds::URunnerSounds()
{
	WheelSound = Find(TEXT("S_Wheel"));
	SlideSound = Find(TEXT("S_Slide"));
	WindSound = Find(TEXT("S_Wind"));
	DashSound = Find(TEXT("S_Dash"));
	JumpSound = Find(TEXT("S_Jump"));
	LandSound = Find(TEXT("S_Land"));
	FallSound = Find(TEXT("S_Fall"));
	BoostSound = Find(TEXT("S_Boost"));
	StumbleSound = Find(TEXT("S_Zap"));
	Distance = CreateDefaultSubobject<USoundAttenuation>(TEXT("Distance"));
	Distance->Attenuation.AttenuationShapeExtents.X = NearDistance;
	Distance->Attenuation.FalloffDistance = FadeDistance;
}

void URunnerSounds::Turn(FLoop& Loop, USoundBase* Sound, const ARunner& Runner, float Volume, float Pitch, float DeltaSeconds)
{
	if (!Loop.Sound.IsValid())
	{
		Loop.Sound = UGameplayStatics::SpawnSoundAttached(Sound, Runner.GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 0.001f, 1, 0, Distance);
	}
	if (UAudioComponent* Playing = Loop.Sound.Get())
	{
		Loop.Volume = FMath::FInterpTo(Loop.Volume, Volume, DeltaSeconds, LoopSpeed);
		Playing->SetVolumeMultiplier(FMath::Max(Loop.Volume, 0.001f));
		Playing->SetPitchMultiplier(Pitch);
	}
}

void URunnerSounds::Once(USoundBase* Sound, const ARunner& Runner, float Volume) const
{
	UGameplayStatics::SpawnSoundAttached(Sound, Runner.GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, Volume, 1, 0, Distance);
}

void URunnerSounds::Play(const ARunner& Runner, bool bDashing, float DeltaSeconds)
{
	const URunnerMovement& Movement = *Runner.GetRunnerMovement();
	const float Speed = FMath::Clamp(static_cast<float>(Runner.GetVelocity().Size() / Movement.DashSpeed), 0.f, 1.f);
	const double UpSpeed = Runner.GetVelocity().Z;
	const bool bOnGround = Movement.IsMovingOnGround();
	const bool bOnWall = Movement.IsWallRunning();

	const float Rolling = bOnGround || bOnWall ? FMath::Clamp(Speed * 4, 0.f, 1.f) : 0.15f;
	Turn(Wheel, WheelSound, Runner, WheelLoud * Rolling, 0.6f + 1.3f * Speed, DeltaSeconds);
	Turn(Slide, SlideSound, Runner, bOnWall ? SlideLoud : 0, 0.8f + 0.4f * Speed, DeltaSeconds);
	if (Runner.IsLocallyControlled())
	{
		Turn(Wind, WindSound, Runner, WindLoud * Speed * Speed + 0.05f, 0.8f + 0.6f * Speed, DeltaSeconds);
		const ARunnerState* State = Runner.GetPlayerState<ARunnerState>();
		const int32 Falls = State != nullptr ? State->Falls : 0;
		if (Falls > LastFalls)
		{
			Once(FallSound, Runner, 0.7f);
		}
		LastFalls = Falls;
		// Only the player's own game knows these.
		if (Movement.IsBoosting() && !bWasBoosting)
		{
			Once(BoostSound, Runner, 0.8f);
		}
		if (Movement.IsStumbling() && !bWasStumbling)
		{
			Once(StumbleSound, Runner, 0.8f);
		}
		bWasBoosting = Movement.IsBoosting();
		bWasStumbling = Movement.IsStumbling();
	}

	if (bDashing && !bWasDashing)
	{
		Once(DashSound, Runner, 0.9f);
	}
	if ((bWasOnGround || bWasOnWall) && !bOnGround && !bOnWall && UpSpeed > JumpSpeed)
	{
		Once(JumpSound, Runner, 0.5f);
	}
	if (bOnGround && !bWasOnGround)
	{
		Once(LandSound, Runner, static_cast<float>(FMath::Clamp(-LastUpSpeed / LandSpeed, 0.15, 1.0)));
	}
	bWasDashing = bDashing;
	bWasOnGround = bOnGround;
	bWasOnWall = bOnWall;
	LastUpSpeed = UpSpeed;
}
