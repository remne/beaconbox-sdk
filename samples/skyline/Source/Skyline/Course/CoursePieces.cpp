// Copyright Remne Technologies AB.

#include "Course/CoursePieces.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** The size of the models, in cm. */
	constexpr float PieceLength = 400;
	constexpr float PlatformThick = 120;
	constexpr float WallThick = 60;
	constexpr float WallHeight = 800;
	constexpr float EngineSpacing = 1300;
	constexpr float EngineWidth = 270;
	const FName LightSlot(TEXT("Glow"));

	/** How many models fill a length; they stretch a little to fit. */
	int32 PiecesFor(float Length)
	{
		return FMath::Max(1, FMath::RoundToInt32(Length / PieceLength));
	}
}

ACoursePiece::ACoursePiece()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
	Solid = CreateDefaultSubobject<UBoxComponent>(TEXT("Solid"));
	Solid->SetupAttachment(RootComponent);
	Solid->SetMobility(EComponentMobility::Static);
	Solid->SetCollisionProfileName(TEXT("BlockAll"));
}

UInstancedStaticMeshComponent* ACoursePiece::AddModels(const TCHAR* Name, UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Component->SetupAttachment(RootComponent);
	Component->SetMobility(EComponentMobility::Static);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetStaticMesh(Mesh);
	Models.Add(Component);
	return Component;
}

void ACoursePiece::MakeMovable()
{
	RootComponent->SetMobility(EComponentMobility::Movable);
	Solid->SetMobility(EComponentMobility::Movable);
	for (UInstancedStaticMeshComponent* Component : Models)
	{
		Component->SetMobility(EComponentMobility::Movable);
	}
}

void ACoursePiece::SetSolid(const FVector& Middle, const FVector& Size)
{
	Solid->SetRelativeLocation(Middle);
	Solid->SetBoxExtent(Size / 2);
}

void ACoursePiece::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UInstancedStaticMeshComponent* Component : Models)
	{
		Component->ClearInstances();
		const int32 Slot = Component->GetMaterialIndex(LightSlot);
		if (Light != nullptr && Slot != INDEX_NONE)
		{
			Component->SetMaterial(Slot, Light);
		}
	}
	Build();
}

APlatform::APlatform()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Tile(TEXT("/Game/Models/SM_Tile.SM_Tile"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Edge(TEXT("/Game/Models/SM_Edge.SM_Edge"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Corner(TEXT("/Game/Models/SM_Corner.SM_Corner"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Engine(TEXT("/Game/Models/SM_Engine.SM_Engine"));
	Tiles = AddModels(TEXT("Tiles"), Tile.Object);
	Edges = AddModels(TEXT("Edges"), Edge.Object);
	Corners = AddModels(TEXT("Corners"), Corner.Object);
	Engines = AddModels(TEXT("Engines"), Engine.Object);
}

void APlatform::Build()
{
	SetSolid(FVector(Length / 2, 0, -PlatformThick / 2), FVector(Length, Width, PlatformThick));

	const int32 Along = PiecesFor(Length);
	const int32 Across = PiecesFor(Width);
	const FVector Step(Length / Along, Width / Across, 0);
	const FVector Scale(Step.X / PieceLength, Step.Y / PieceLength, 1);
	for (int32 X = 0; X < Along; ++X)
	{
		for (int32 Y = 0; Y < Across; ++Y)
		{
			// Every other one the other way around, so that the plates don't repeat.
			const double Turn = (X * 7 + Y * 3) % 4 < 2 ? 0 : 180;
			Tiles->AddInstance(FTransform(FRotator(0, Turn, 0), FVector((X + 0.5) * Step.X, (Y + 0.5) * Step.Y - Width / 2, 0), Scale));
		}
	}

	// The model of an edge points to -Y, that of a corner to +X and -Y.
	for (int32 X = 0; X < Along; ++X)
	{
		const double Place = (X + 0.5) * Step.X;
		Edges->AddInstance(FTransform(FRotator(0, 0, 0), FVector(Place, -Width / 2, 0), FVector(Scale.X, 1, 1)));
		Edges->AddInstance(FTransform(FRotator(0, 180, 0), FVector(Place, Width / 2, 0), FVector(Scale.X, 1, 1)));
	}
	for (int32 Y = 0; Y < Across; ++Y)
	{
		const double Place = (Y + 0.5) * Step.Y - Width / 2;
		Edges->AddInstance(FTransform(FRotator(0, 90, 0), FVector(Length, Place, 0), FVector(Scale.Y, 1, 1)));
		Edges->AddInstance(FTransform(FRotator(0, -90, 0), FVector(0, Place, 0), FVector(Scale.Y, 1, 1)));
	}
	Corners->AddInstance(FTransform(FRotator(0, 0, 0), FVector(Length, -Width / 2, 0)));
	Corners->AddInstance(FTransform(FRotator(0, 90, 0), FVector(Length, Width / 2, 0)));
	Corners->AddInstance(FTransform(FRotator(0, 180, 0), FVector(0, Width / 2, 0)));
	Corners->AddInstance(FTransform(FRotator(0, 270, 0), FVector(0, -Width / 2, 0)));

	const int32 EngineCount = FMath::Max(1, FMath::RoundToInt32(Length / EngineSpacing));
	const double Size = FMath::Clamp(Width / EngineWidth / 2.2, 0.8, 2.0);
	for (int32 Index = 0; Index < EngineCount; ++Index)
	{
		Engines->AddInstance(FTransform(FRotator::ZeroRotator, FVector((Index + 0.5) * Length / EngineCount, 0, -PlatformThick + 8), FVector(Size)));
	}
}

ARunWall::ARunWall()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Panel(TEXT("/Game/Models/SM_Wall.SM_Wall"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> End(TEXT("/Game/Models/SM_WallEnd.SM_WallEnd"));
	Panels = AddModels(TEXT("Panels"), Panel.Object);
	Ends = AddModels(TEXT("Ends"), End.Object);
}

void ARunWall::Build()
{
	SetSolid(FVector(Length / 2, 0, WallHeight / 2), FVector(Length, WallThick, WallHeight));
	const int32 Count = PiecesFor(Length);
	const double Step = Length / Count;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Panels->AddInstance(FTransform(FRotator::ZeroRotator, FVector((Index + 0.5) * Step, 0, 0), FVector(Step / PieceLength, 1, 1)));
	}
	Ends->AddInstance(FTransform(FVector(0, 0, 0)));
	Ends->AddInstance(FTransform(FVector(Length, 0, 0)));
}
