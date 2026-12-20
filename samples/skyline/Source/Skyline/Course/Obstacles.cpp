// Copyright Remne Technologies AB.

#include "Course/Obstacles.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Race/RaceState.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** The light of a laser bar over the ground, and the model's length, in cm. */
	constexpr double BeamHeight = 55;
	constexpr double BeamThick = 14;
	constexpr double BeamLength = 100;
	const FVector PostExtent(45, 45, 60);

	/** Half the size of a boost pad, and how high above it a runner may be. */
	const FVector PadExtent(200, 170, 40);

	/** The pieces that a loop is made of, and their own size in cm. */
	constexpr int32 LoopPieces = 40;
	constexpr double LoopPieceSize = 400;
	/** Every third piece has an arrow. It is short, because the track bends under it. */
	constexpr int32 LoopArrowEach = 3;
	const FVector LoopArrowScale(0.4, 0.8, 1);
	/** At each end. The platform below takes their place. */
	constexpr int32 LoopLeftOut = 1;
	/** A runner is taken up to this far behind the lowest point. */
	constexpr double LoopMouth = 220;
	/** A runner may be further to the side than the track is wide. It is led in. */
	constexpr double LoopFunnel = 420;
	/** A runner who jumps is taken up to this height. */
	constexpr double LoopFootMost = 150;
	constexpr double LoopSlowest = 250;
}

ALaserBar::ALaserBar()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> PostModel(TEXT("/Game/Models/SM_LaserPost.SM_LaserPost"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> BeamModel(TEXT("/Game/Models/SM_LaserBeam.SM_LaserBeam"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Post = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Post"));
	Post->SetupAttachment(RootComponent);
	Post->SetStaticMesh(PostModel.Object);
	Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PostSolid = CreateDefaultSubobject<UBoxComponent>(TEXT("PostSolid"));
	PostSolid->SetupAttachment(RootComponent);
	PostSolid->SetBoxExtent(PostExtent);
	PostSolid->SetRelativeLocation(FVector(0, 0, PostExtent.Z));
	PostSolid->SetCollisionProfileName(TEXT("BlockAll"));
	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(RootComponent);
	Beam->SetStaticMesh(BeamModel.Object);
	Beam->SetRelativeLocation(FVector(0, 0, BeamHeight));
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
}

void ALaserBar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Beam->SetRelativeScale3D(FVector(2 * Reach / BeamLength, 1, 1));
	Beam->SetRelativeRotation(FRotator(0, StartAngle, 0));
}

double ALaserBar::GetAngle() const
{
	return FRotator::NormalizeAxis(StartAngle + TurnSpeed * ARaceState::GetCourseTime(*GetWorld()));
}

void ALaserBar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Beam->SetRelativeRotation(FRotator(0, GetAngle(), 0));
}

bool ALaserBar::Hits(const FVector& Middle, float Radius, float HalfHeight) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Middle);
	if (Local.Z - HalfHeight > BeamHeight + BeamThick / 2 || Local.Z + HalfHeight < BeamHeight - BeamThick / 2)
	{
		return false;
	}
	const FVector Turned = FRotator(0, -GetAngle(), 0).RotateVector(Local);
	return FMath::Abs(Turned.X) < Reach + Radius && FMath::Abs(Turned.Y) < Radius + BeamThick / 2;
}

ABoostPad::ABoostPad()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Models/SM_BoostPad.SM_BoostPad"));
	Pad = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pad"));
	RootComponent = Pad;
	Pad->SetStaticMesh(Model.Object);
	Pad->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

bool ABoostPad::Carries(const FVector& Foot) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Foot);
	return FMath::Abs(Local.X) < PadExtent.X && FMath::Abs(Local.Y) < PadExtent.Y && FMath::Abs(Local.Z) < PadExtent.Z;
}

ALoop::ALoop()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Tile(TEXT("/Game/Models/SM_Tile.SM_Tile"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Edge(TEXT("/Game/Models/SM_Edge.SM_Edge"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Arrow(TEXT("/Game/Models/SM_BoostPad.SM_BoostPad"));
	Tiles = AddModels(TEXT("Tiles"), Tile.Object);
	Edges = AddModels(TEXT("Edges"), Edge.Object);
	Arrows = AddModels(TEXT("Arrows"), Arrow.Object);
	// It stands on a platform, which is on the way already.
	bBesideTheWay = true;
	// URunnerMovement holds the runner on the track.
	GetSolid().SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALoop::Build()
{
	const double Step = UE_DOUBLE_TWO_PI / LoopPieces;
	// So long that the corners of the pieces meet.
	const double Long = 2 * Radius * FMath::Tan(Step / 2) / LoopPieceSize;
	const FTransform& Here = GetActorTransform();
	for (int32 Index = LoopLeftOut; Index < LoopPieces - LoopLeftOut; ++Index)
	{
		const double Angle = (Index + 0.5) * Step;
		const FVector Along(FMath::Cos(Angle), 0, FMath::Sin(Angle));
		const FVector Inwards(-FMath::Sin(Angle), 0, FMath::Cos(Angle));
		const FQuat Turn = FRotationMatrix::MakeFromXZ(Along, Inwards).ToQuat();
		const auto Put = [&](UInstancedStaticMeshComponent& Component, double Side, const FQuat& Own, const FVector& Scale)
		{
			Component.AddInstance(FTransform(Turn * Own, Here.InverseTransformPositionNoScale(PlaceAt(Angle, Side, 0)), Scale));
		};
		// The model of an edge points to -Y.
		Put(*Tiles, 0, FQuat::Identity, FVector(Long, Width / LoopPieceSize, 0.4));
		Put(*Edges, -Width / 2, FQuat::Identity, FVector(Long, 1, 0.6));
		Put(*Edges, Width / 2, FQuat(FVector::UpVector, UE_DOUBLE_PI), FVector(Long, 1, 0.6));
		if (Index % LoopArrowEach == 1)
		{
			Put(*Arrows, 0, FQuat::Identity, LoopArrowScale);
		}
	}
}

double ALoop::ShiftAt(double Angle) const
{
	return Shift * (FMath::SmoothStep(0.0, UE_DOUBLE_TWO_PI, Angle) - 0.5);
}

FVector ALoop::PlaceAt(double Angle, double Side, double Up) const
{
	const double Inner = Radius - Up;
	return GetActorTransform().TransformPositionNoScale(FVector(Inner * FMath::Sin(Angle), ShiftAt(Angle) + Side, Radius - Inner * FMath::Cos(Angle)));
}

FVector ALoop::WayAt(double Angle) const
{
	return GetActorTransform().TransformVectorNoScale(FVector(FMath::Cos(Angle), 0, FMath::Sin(Angle)));
}

FVector ALoop::GetMiddle() const
{
	return GetActorLocation() + FVector(0, 0, Radius);
}

double ALoop::AngleAt(const FVector& Location) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Location);
	const double Angle = FMath::Atan2(Local.X, Radius - Local.Z);
	return Angle < 0 ? Angle + UE_DOUBLE_TWO_PI : Angle;
}

double ALoop::SideAt(const FVector& Location) const
{
	return GetActorTransform().InverseTransformPositionNoScale(Location).Y - ShiftAt(AngleAt(Location));
}

bool ALoop::Takes(const FVector& Foot, const FVector& Velocity) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Foot);
	return Local.X > 0 && Local.X < LoopMouth && FMath::Abs(Local.Z) < LoopFootMost
		&& FMath::Abs(Local.Y - ShiftAt(0)) < Width / 2 + LoopFunnel
		&& FVector::DotProduct(Velocity, GetActorForwardVector()) > LoopSlowest;
}

const ALoop* ALoop::Find(const UWorld& World, const FVector& Location)
{
	for (TActorIterator<ALoop> Loop(&World); Loop; ++Loop)
	{
		if (FVector::DistSquared(Loop->GetMiddle(), Location) < FMath::Square(2.0 * Loop->Radius))
		{
			return *Loop;
		}
	}
	return nullptr;
}
