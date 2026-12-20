// Copyright Remne Technologies AB.

#include "Race/RaceSounds.h"

#include "Components/AudioComponent.h"
#include "Course/Courses.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Race/RaceCamera.h"
#include "Race/RaceState.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float MusicLoud = 0.35f;
	/** The music slows down with the replay of the finish. */
	constexpr float ReplayPitch = 0.6f;
	constexpr float PitchSpeed = 5;
	const FString MenuMusic(TEXT("S_MusicMenu"));

	USoundBase* Find(const TCHAR* Name)
	{
		const ConstructorHelpers::FObjectFinder<USoundBase> Sound(*FString::Printf(TEXT("/Game/Sounds/%s.%s"), Name, Name));
		return Sound.Object;
	}
}

URaceSounds::URaceSounds()
{
	MusicSounds.Add(MenuMusic, Find(*MenuMusic));
	for (const FCourse& Course : Courses::All())
	{
		MusicSounds.Add(Course.Music, Find(*Course.Music));
	}
	CountSound = Find(TEXT("S_Count"));
	GoSound = Find(TEXT("S_Go"));
	FinishSound = Find(TEXT("S_Finish"));
}

bool URaceSounds::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool URaceSounds::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

TStatId URaceSounds::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URaceSounds, STATGROUP_Tickables);
}

void URaceSounds::StartMusic(const UWorld& World)
{
	bMusicStarted = true;
	// The menu runs in a course level too, but without a race.
	const FString& Name = World.GetGameState<ARaceState>() != nullptr ? Courses::Of(World).Music : MenuMusic;
	if (const TObjectPtr<USoundBase>* Sound = MusicSounds.Find(Name))
	{
		Music = UGameplayStatics::SpawnSound2D(&World, *Sound, MusicLoud);
	}
}

void URaceSounds::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	if (!bMusicStarted && World->GetGameState() != nullptr && World->GetNetMode() != NM_DedicatedServer)
	{
		StartMusic(*World);
	}
	const APlayerController* Player = World->GetFirstPlayerController();
	const ARaceState* Race = World->GetGameState<ARaceState>();
	const ARunnerState* Me = Player != nullptr ? Player->GetPlayerState<ARunnerState>() : nullptr;
	if (Race == nullptr || Me == nullptr || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (Music != nullptr)
	{
		const ARaceCamera* Camera = Cast<ARaceCamera>(Player->PlayerCameraManager);
		MusicPitch = FMath::FInterpTo(MusicPitch, Camera != nullptr && Camera->IsReplaying() ? ReplayPitch : 1, DeltaTime, PitchSpeed);
		Music->SetPitchMultiplier(MusicPitch);
	}

	if (Race->GetPhase() == ERacePhase::Countdown)
	{
		const int32 Number = FMath::CeilToInt32(Race->GetPhaseEnd() - Race->GetServerWorldTimeSeconds());
		if (Number > 0 && Number != Counted)
		{
			Counted = Number;
			UGameplayStatics::PlaySound2D(World, CountSound, 0.7f);
		}
	}
	else if (Race->GetPhase() == ERacePhase::Racing && Counted > 0)
	{
		Counted = 0;
		UGameplayStatics::PlaySound2D(World, GoSound, 0.8f);
	}

	if (Me->HasFinished() && !bWasFinished)
	{
		UGameplayStatics::PlaySound2D(World, FinishSound, 0.8f);
	}
	bWasFinished = Me->HasFinished();
}
