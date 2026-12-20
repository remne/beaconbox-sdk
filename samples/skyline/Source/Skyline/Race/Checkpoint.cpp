// Copyright Remne Technologies AB.

#include "Race/Checkpoint.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Race/RaceMode.h"
#include "Race/RaceState.h"
#include "Runner/Runner.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Half of the gate's depth, width and height, in cm. */
	const FVector GateExtent(120, 700, 500);
	/** The middle of its opening. */
	const FVector GateMiddle(0, 0, 330);
}

ACheckpoint::ACheckpoint()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Models/SM_Gate.SM_Gate"));
	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> BurstSystem(TEXT("/Game/Effects/NS_GateBurst.NS_GateBurst"));
	Burst = BurstSystem.Object;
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

void ACheckpoint::Celebrate(const ARunner& Runner) const
{
	const ARaceState* Race = GetWorld()->GetGameState<ARaceState>();
	const ARunnerState* State = Runner.GetPlayerState<ARunnerState>();
	if (Race == nullptr || State == nullptr || Race->GetPhase() != ERacePhase::Racing || State->Checkpoint != Number - 1)
	{
		return;
	}
	if (UNiagaraComponent* Sparks = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Burst, GetActorTransform().TransformPosition(GateMiddle), GetActorRotation()))
	{
		Sparks->SetVariableLinearColor(TEXT("User.Color"), State->GetColor());
	}
}
