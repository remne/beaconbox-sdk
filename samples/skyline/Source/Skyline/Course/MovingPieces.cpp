// Copyright Remne Technologies AB.

#include "Course/MovingPieces.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Race/RaceState.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName WallLightSlot(TEXT("Glow"));
	const FName WallColorParameter(TEXT("Glow"));
	const FName WallStrengthParameter(TEXT("Strength"));
	/** The wall blinks this long before it goes, this many times a second. */
	constexpr double BlinkSeconds = 0.7;
	constexpr double BlinkRate = 7;
	/** The light that is left while the wall is away. */
	constexpr float DarkShare = 0.08f;
	/** The shade is thinner than the wall, so that it never shows through. */
	constexpr float ShadeThick = 10;
	constexpr float ShadeHeight = 800;
	constexpr float ShadeStrength = 0.6f;
	/** The size of the engine's cube. */
	constexpr float CubeSize = 100;
}

AMovingPlatform::AMovingPlatform()
{
	PrimaryActorTick.bCanEverTick = true;
	// Before the runners move, so that they stand where the platform is now.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	MakeMovable();
}

void AMovingPlatform::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorLocation();
}

void AMovingPlatform::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Angle = UE_DOUBLE_TWO_PI * (ARaceState::GetCourseTime(*GetWorld()) / Period + Phase);
	const FVector Way = GetActorRotation().RotateVector(Reach);
	SetActorLocation(Home + Way * FMath::Sin(Angle));
	// Who jumps off keeps this speed.
	GetSolid().ComponentVelocity = Way * FMath::Cos(Angle) * UE_DOUBLE_TWO_PI / Period;
}

ASwitchWall::ASwitchWall()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghost(TEXT("/Game/Materials/M_Ghost.M_Ghost"));
	ShadeMaterial = Ghost.Object;
	MakeMovable();
	Shade = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shade"));
	Shade->SetupAttachment(RootComponent);
	Shade->SetStaticMesh(Cube.Object);
	Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shade->SetCastShadow(false);
	Shade->SetVisibility(false);
}

void ASwitchWall::Build()
{
	Super::Build();
	Shade->SetRelativeLocation(FVector(Length / 2, 0, ShadeHeight / 2));
	Shade->SetRelativeScale3D(FVector(Length, ShadeThick, ShadeHeight) / CubeSize);
	Shade->SetMaterial(0, ShadeMaterial);
}

void ASwitchWall::BeginPlay()
{
	Super::BeginPlay();
	for (UInstancedStaticMeshComponent* Model : GetModels())
	{
		if (UMaterialInstanceDynamic* Made = Model->CreateAndSetMaterialInstanceDynamic(Model->GetMaterialIndex(WallLightSlot)))
		{
			LightStrength = Made->K2_GetScalarParameterValue(WallStrengthParameter);
			Lights.Add(Made);
		}
	}
	UMaterialInstanceDynamic* Veil = Shade->CreateAndSetMaterialInstanceDynamic(0);
	if (Veil != nullptr && Lights.Num() > 0)
	{
		Veil->SetVectorParameterValue(WallColorParameter, Lights[0]->K2_GetVectorParameterValue(WallColorParameter));
		Veil->SetScalarParameterValue(WallStrengthParameter, ShadeStrength);
	}
}

void ASwitchWall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Round = ARaceState::GetCourseTime(*GetWorld()) / Period + Phase;
	// The time is below 0 before the start.
	const double Left = (OnShare - (Round - FMath::FloorToDouble(Round))) * Period;
	const bool bDarkBlink = Left < BlinkSeconds && FMath::Frac(Left * BlinkRate) > 0.5;
	Show(Left > 0, Left > 0 && !bDarkBlink);
}

void ASwitchWall::Show(bool bThere, bool bBright)
{
	if (bThere != bIsThere)
	{
		bIsThere = bThere;
		GetSolid().SetCollisionEnabled(bThere ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		// The first model is the panels. The posts at the ends stay.
		GetModels()[0]->SetVisibility(bThere);
		Shade->SetVisibility(!bThere);
	}
	if (bBright != bIsBright)
	{
		bIsBright = bBright;
		for (UMaterialInstanceDynamic* Glow : Lights)
		{
			Glow->SetScalarParameterValue(WallStrengthParameter, LightStrength * (bBright ? 1 : DarkShare));
		}
	}
}
