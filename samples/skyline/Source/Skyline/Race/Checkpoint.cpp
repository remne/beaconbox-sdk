// Copyright Remne Technologies AB.

#include "Race/Checkpoint.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Race/RaceMode.h"
#include "Race/RaceState.h"
#include "Runner/Runner.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Half of the gate's depth, width and height, in cm. */
	const FVector GateExtent(120, 700, 500);
	/** The middle of its opening. */
	const FVector GateMiddle(0, 0, 330);
	constexpr float ChimeLoud = 0.6f;
	const FName NeonSlot(TEXT("Glow"));
	const FName ColorParameter(TEXT("Glow"));
	const FName StrengthParameter(TEXT("Strength"));

	/** The pulse comes up and fades in these times, in seconds. */
	constexpr float PulseRise = 0.07f;
	constexpr float PulseFade = 0.9f;
	/** The neon is this many times brighter at the top. */
	constexpr float NeonPeak = 9;
	/** The light at the top, in candela, and how far it reaches, in cm. */
	constexpr float FlashPeak = 450;
	constexpr float FlashReach = 3500;
	/** How much of it the air catches. */
	constexpr float FlashInAir = 6;
}

ACheckpoint::ACheckpoint()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Models/SM_Gate.SM_Gate"));
	static const ConstructorHelpers::FObjectFinder<USoundBase> ChimeSound(TEXT("/Game/Sounds/S_Gate.S_Gate"));
	Chime = ChimeSound.Object;
	// Only during a pulse.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Gate = CreateDefaultSubobject<UBoxComponent>(TEXT("Gate"));
	Gate->SetupAttachment(RootComponent);
	Gate->SetBoxExtent(GateExtent);
	Gate->SetRelativeLocation(FVector(0, 0, GateExtent.Z));
	Gate->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(RootComponent);
	Frame->SetStaticMesh(Model.Object);
	Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(RootComponent);
	Flash->SetRelativeLocation(GateMiddle);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(0);
	Flash->SetAttenuationRadius(FlashReach);
	Flash->SetVolumetricScatteringIntensity(FlashInAir);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

void ACheckpoint::NotifyActorBeginOverlap(AActor* Other)
{
	Super::NotifyActorBeginOverlap(Other);
	ARunner* Runner = Cast<ARunner>(Other);
	if (Runner != nullptr && GetNetMode() != NM_DedicatedServer)
	{
		Celebrate(*Runner);
	}
	// Only the server has a game mode, so only the server counts.
	ARaceMode* Race = GetWorld()->GetAuthGameMode<ARaceMode>();
	if (Runner != nullptr && Race != nullptr)
	{
		Race->RunnerPassed(*Runner, *this);
	}
}

void ACheckpoint::Celebrate(const ARunner& Runner)
{
	const ARaceState* Race = GetWorld()->GetGameState<ARaceState>();
	const ARunnerState* State = Runner.GetPlayerState<ARunnerState>();
	if (Race == nullptr || State == nullptr || Race->GetPhase() != ERacePhase::Racing || State->Checkpoint != Number - 1)
	{
		return;
	}
	Pulse(State->GetColor());
	if (Runner.IsLocallyControlled())
	{
		UGameplayStatics::PlaySound2D(this, Chime, ChimeLoud);
	}
}

void ACheckpoint::Pulse(const FLinearColor& Color)
{
	if (Neon == nullptr)
	{
		Neon = Frame->CreateAndSetMaterialInstanceDynamic(Frame->GetMaterialIndex(NeonSlot));
		if (Neon == nullptr)
		{
			return;
		}
		NeonColor = Neon->K2_GetVectorParameterValue(ColorParameter);
		NeonStrength = Neon->K2_GetScalarParameterValue(StrengthParameter);
	}
	PulseColor = Color;
	PulseAge = 0;
	Flash->SetLightColor(PulseColor);
	Flash->SetVisibility(true);
	SetActorTickEnabled(true);
}

void ACheckpoint::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PulseAge += DeltaSeconds;
	const float Left = FMath::Clamp(1 - (PulseAge - PulseRise) / PulseFade, 0.0f, 1.0f);
	ShowPulse(PulseAge < PulseRise ? PulseAge / PulseRise : Left * Left);
	if (Left <= 0)
	{
		Flash->SetVisibility(false);
		SetActorTickEnabled(false);
	}
}

void ACheckpoint::ShowPulse(float Power)
{
	Flash->SetIntensity(FlashPeak * Power);
	// The color stays longer than the brightness, so the gate does not blink back.
	Neon->SetVectorParameterValue(ColorParameter, FMath::Lerp(NeonColor, PulseColor, FMath::Sqrt(Power)));
	Neon->SetScalarParameterValue(StrengthParameter, NeonStrength * FMath::Lerp(1.0f, NeonPeak, Power));
}
