// Copyright Remne Technologies AB.

#include "Course/FlightLane.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Math/RandomStream.h"
#include "Race/RaceState.h"

namespace
{
	const FName LaneLightSlot(TEXT("Glow"));
	/** A vehicle is at most this share of its room away from the middle of it. */
	constexpr float MostShift = 0.35f;
	/** A vehicle has its full size this far from the ends of the lane, in cm. */
	constexpr double GrowLength = 2500;
	constexpr double SmallestShare = 0.01;
}

AFlightLane::AFlightLane()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	const auto Add = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Made = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Made->SetupAttachment(RootComponent);
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made->SetCastShadow(false);
		Made->bAffectDistanceFieldLighting = false;
		// Only for the eye: they light nothing and are not in reflections that are traced.
		Made->bAffectDynamicIndirectLighting = false;
		Made->SetVisibleInRayTracing(false);
		return Made;
	};
	Row = Add(TEXT("Row"));
	Additions = Add(TEXT("Additions"));
}

void AFlightLane::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Row->SetStaticMesh(Vehicle);
	Additions->SetStaticMesh(Addition);
	Row->ClearInstances();
	Additions->ClearInstances();
	const int32 Slot = Row->GetMaterialIndex(LaneLightSlot);
	if (Light != nullptr && Slot != INDEX_NONE)
	{
		Row->SetMaterial(Slot, Light);
	}

	Place(0, true);
}

void AFlightLane::Place(double Way, bool bFirst)
{
	if (bFirst)
	{
		FRandomStream Chance(Seed);
		Places.Reset();
		const float Room = Length / Vehicles;
		for (int32 Index = 0; Index < Vehicles; ++Index)
		{
			// A lone vehicle starts in the middle, so that it can be timed to pass a place.
			const float Shift = Vehicles > 1 ? Chance.FRandRange(-MostShift, MostShift) : 0;
			const float Along = (Index + 0.5f + Shift) * Room;
			Places.Add(FVector(Along, Chance.FRandRange(-Spread, Spread), Chance.FRandRange(-Spread, Spread) / 2));
		}
	}
	TArray<FTransform> Now;
	for (const FVector& From : Places)
	{
		double Along = FMath::Fmod(From.X + Way, static_cast<double>(Length));
		// Before the start the time is below 0.
		Along += Along < 0 ? Length : 0;
		const double ToEnd = FMath::Min(Along, Length - Along);
		const double Share = FMath::Clamp(ToEnd / GrowLength, SmallestShare, 1.0);
		Now.Add(FTransform(FQuat::Identity, FVector(Along, From.Y, From.Z), FVector(Size * Share)));
	}
	for (UInstancedStaticMeshComponent* Component : { Row.Get(), Additions.Get() })
	{
		if (Component->GetStaticMesh() == nullptr)
		{
			continue;
		}
		if (bFirst)
		{
			Component->AddInstances(Now, false);
		}
		else
		{
			Component->BatchUpdateInstancesTransforms(0, Now, false, true);
		}
	}
}

void AFlightLane::BeginPlay()
{
	Super::BeginPlay();
	if (Places.IsEmpty())
	{
		Row->ClearInstances();
		Additions->ClearInstances();
		Place(0, true);
	}
	// Nobody looks on a dedicated server.
	SetActorTickEnabled(GetNetMode() != NM_DedicatedServer);
}

void AFlightLane::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// By the race clock, so that a vehicle passes the same place at the same moment of every race.
	Place(ARaceState::GetCourseTime(*GetWorld()) * Speed, false);
}
