// Copyright Remne Technologies AB.

#include "Race/Checkpoint.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Race/RaceMode.h"
#include "Runner/Runner.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Half of the gate's depth, width and height, in cm. */
	const FVector GateExtent(120, 700, 500);
}

ACheckpoint::ACheckpoint()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Models/SM_Gate.SM_Gate"));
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
	// Only the server has a game mode, so only the server counts.
	ARaceMode* Race = GetWorld()->GetAuthGameMode<ARaceMode>();
	if (Runner != nullptr && Race != nullptr)
	{
		Race->RunnerPassed(*Runner, *this);
	}
}
