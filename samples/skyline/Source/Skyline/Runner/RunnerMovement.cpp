// Copyright Remne Technologies AB.

#include "Runner/RunnerMovement.h"

#include "Components/CapsuleComponent.h"
#include "Course/Obstacles.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"

namespace
{
	/** The custom movement modes. */
	constexpr uint8 WallRunMode = 1;
	constexpr uint8 LoopMode = 2;
	/** A wall's normal points sideways; this much up or down is fine. */
	constexpr double WallSteepness = 0.25;
	constexpr float WallProbeRadius = 20;
	/** Pushes the runner softly against the wall, so that it stays there around bends. */
	constexpr double WallGrip = 150;
	/** A wall-run starts with some lift, however the runner arrives, so that it stays nearly level. */
	constexpr double WallLiftLeast = 200;
	constexpr double WallLiftMost = 350;
	/** A loop begins and ends this far from its lowest point, in radians, so that the two can be told apart. */
	constexpr double LoopMargin = 0.02;
	/** How fast a runner beside the track is led onto it. */
	constexpr double LoopFunnelSpeed = 5;
	constexpr float LoopPause = 1;
	/** How much speed is left after a laser. */
	constexpr double StumbleKeeps = 0.25;
	/** Nobody is hit twice by the same arm. */
	constexpr float StumblePause = 1.2f;
}

/** A move with the runner's own input and timers. */
class FRunnerMove : public FSavedMove_Character
{
public:
	virtual void Clear() override
	{
		FSavedMove_Character::Clear();
		bDash = false;
		Timers = FRunnerTimers();
	}

	virtual uint8 GetCompressedFlags() const override
	{
		return FSavedMove_Character::GetCompressedFlags() | (bDash ? FLAG_Custom_0 : 0);
	}

	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override
	{
		const FRunnerMove& Other = static_cast<const FRunnerMove&>(*NewMove);
		const auto IsPlain = [](const FRunnerMove& Move) { return !Move.bDash && Move.Timers.DashLeft <= 0 && Move.Timers.WallLeft <= 0 && Move.Timers.BoostLeft <= 0 && Move.Timers.StumbleLeft <= 0; };
		return IsPlain(*this) && IsPlain(Other) && FSavedMove_Character::CanCombineWith(NewMove, Character, MaxDelta);
	}

	virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override
	{
		FSavedMove_Character::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);
		const URunnerMovement* Movement = CastChecked<URunnerMovement>(Character->GetCharacterMovement());
		bDash = Movement->bWantsDash;
		Timers = Movement->Timers;
	}

	virtual void PrepMoveFor(ACharacter* Character) override
	{
		FSavedMove_Character::PrepMoveFor(Character);
		CastChecked<URunnerMovement>(Character->GetCharacterMovement())->Timers = Timers;
	}

private:
	bool bDash = false;
	FRunnerTimers Timers;
};

class FRunnerPrediction : public FNetworkPredictionData_Client_Character
{
public:
	using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;
	virtual FSavedMovePtr AllocateNewMove() override { return MakeShared<FRunnerMove>(); }
};

URunnerMovement::URunnerMovement()
{
	MaxWalkSpeed = 1400;
	MaxAcceleration = 5200;
	BrakingDecelerationWalking = 3000;
	GroundFriction = 6;
	JumpZVelocity = 1150;
	GravityScale = 2.6f;
	AirControl = 0.65f;
	FallingLateralFriction = 0.2f;
	MaxStepHeight = 50;
	bOrientRotationToMovement = true;
	RotationRate = FRotator(0, 900, 0);
	SetWalkableFloorAngle(50);
}

FNetworkPredictionData_Client* URunnerMovement::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		const_cast<URunnerMovement*>(this)->ClientPredictionData = new FRunnerPrediction(*this);
	}
	return ClientPredictionData;
}

void URunnerMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsDash = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
}

void URunnerMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	Timers.DashLeft = FMath::Max(0.f, Timers.DashLeft - DeltaSeconds);
	Timers.DashWait = FMath::Max(0.f, Timers.DashWait - DeltaSeconds);
	Timers.WallWait = FMath::Max(0.f, Timers.WallWait - DeltaSeconds);
	Timers.BoostLeft = FMath::Max(0.f, Timers.BoostLeft - DeltaSeconds);
	Timers.StumbleLeft = FMath::Max(0.f, Timers.StumbleLeft - DeltaSeconds);
	Timers.StumbleWait = FMath::Max(0.f, Timers.StumbleWait - DeltaSeconds);
	Timers.LoopWait = FMath::Max(0.f, Timers.LoopWait - DeltaSeconds);
	if (bWantsDash && Timers.DashWait <= 0 && MovementMode != MOVE_None && !IsLooping())
	{
		if (IsWallRunning())
		{
			LeaveWall();
		}
		const FVector Wanted = Acceleration.GetSafeNormal2D();
		Timers.DashDirection = Wanted.IsNearlyZero() ? CharacterOwner->GetActorForwardVector().GetSafeNormal2D() : Wanted;
		Timers.DashLeft = DashTime;
		Timers.DashWait = DashCooldown;
		// A dash in the air catches the fall.
		Velocity.Z = FMath::Max(Velocity.Z, 0.0);
	}
	bWantsDash = false;
	// A move that is replayed felt the course before. What it felt is in its timers.
	if (!CharacterOwner->bClientUpdating)
	{
		FeelCourse();
	}
}

float URunnerMovement::GetMaxSpeed() const
{
	return IsDashing() ? DashSpeed : IsStumbling() ? StumbleSpeed : IsBoosting() ? BoostSpeed : IsWallRunning() ? WallRunSpeed : Super::GetMaxSpeed();
}

void URunnerMovement::FeelCourse()
{
	if (UpdatedComponent == nullptr || MovementMode == MOVE_None || IsLooping())
	{
		return;
	}
	const UCapsuleComponent& Capsule = *CharacterOwner->GetCapsuleComponent();
	const FVector Middle = UpdatedComponent->GetComponentLocation();
	const FVector Foot = Middle - FVector(0, 0, Capsule.GetScaledCapsuleHalfHeight());
	// A dash goes through the light.
	if (Timers.StumbleWait <= 0 && !IsDashing())
	{
		for (TActorIterator<ALaserBar> Bar(GetWorld()); Bar; ++Bar)
		{
			if (Bar->Hits(Middle, Capsule.GetScaledCapsuleRadius(), Capsule.GetScaledCapsuleHalfHeight()))
			{
				Timers.StumbleLeft = StumbleTime;
				Timers.StumbleWait = StumblePause;
				Timers.BoostLeft = 0;
				Velocity.X *= StumbleKeeps;
				Velocity.Y *= StumbleKeeps;
				break;
			}
		}
	}
	if (IsMovingOnGround())
	{
		for (TActorIterator<ABoostPad> Pad(GetWorld()); Pad; ++Pad)
		{
			if (Pad->Carries(Foot))
			{
				Timers.BoostLeft = BoostTime;
				Timers.StumbleLeft = 0;
				Velocity = Pad->GetActorForwardVector() * BoostSpeed;
				break;
			}
		}
	}
	if (Timers.LoopWait <= 0)
	{
		for (TActorIterator<ALoop> Loop(GetWorld()); Loop; ++Loop)
		{
			if (Loop->Takes(Foot, Velocity))
			{
				StartLoop(**Loop);
				break;
			}
		}
	}
}

void URunnerMovement::StartLoop(const ALoop& Loop)
{
	Timers.DashLeft = 0;
	Timers.StumbleLeft = 0;
	SetMovementMode(MOVE_Custom, LoopMode);
	Velocity = Loop.GetActorForwardVector() * LoopSpeed;
}

bool URunnerMovement::IsLooping() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == LoopMode;
}

void URunnerMovement::MoveOnLoop(float DeltaTime, int32 Iterations)
{
	const FVector From = UpdatedComponent->GetComponentLocation();
	const ALoop* Loop = ALoop::Find(*GetWorld(), From);
	if (Loop == nullptr)
	{
		SetMovementMode(MOVE_Falling);
		StartNewPhysics(DeltaTime, Iterations);
		return;
	}
	const double Last = UE_DOUBLE_TWO_PI - LoopMargin;
	const double Angle = FMath::Min(FMath::Max(Loop->AngleAt(From), LoopMargin) + LoopSpeed * DeltaTime / Loop->Radius, Last);

	const double Most = Loop->Width / 2 - CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const double Steer = FVector::DotProduct(Acceleration.GetSafeNormal2D(), Loop->GetActorRightVector());
	double Side = Loop->SideAt(From) + Steer * LoopSideSpeed * DeltaTime;
	Side = FMath::FInterpTo(Side, FMath::Clamp(Side, -Most, Most), static_cast<double>(DeltaTime), LoopFunnelSpeed);

	// The capsule stays upright. Its middle is as far over the track as over a floor.
	const double Up = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + MIN_FLOOR_DIST;
	MoveUpdatedComponent(Loop->PlaceAt(Angle, Side, Up) - From, Loop->GetActorQuat(), false);
	Velocity = Loop->WayAt(Angle) * LoopSpeed;
	if (Angle >= Last)
	{
		Timers.BoostLeft = BoostTime;
		Timers.LoopWait = LoopPause;
		Velocity = Loop->GetActorForwardVector() * BoostSpeed;
		SetMovementMode(MOVE_Falling);
	}
}

float URunnerMovement::GetGravityZ() const
{
	return IsDashing() ? 0 : Super::GetGravityZ();
}

void URunnerMovement::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (IsDashing())
	{
		const double Up = Velocity.Z;
		Velocity = Timers.DashDirection * DashSpeed;
		Velocity.Z = Up;
		return;
	}
	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
}

bool URunnerMovement::IsWallRunning() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == WallRunMode;
}

bool URunnerMovement::FindWall(FHitResult& Wall) const
{
	if (UpdatedComponent == nullptr || CharacterOwner == nullptr)
	{
		return false;
	}
	const FVector Along = Velocity.GetSafeNormal2D();
	const FVector Right(-Along.Y, Along.X, 0);
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const float Reach = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius() + WallReach;
	const FCollisionShape Probe = FCollisionShape::MakeSphere(WallProbeRadius);
	const FCollisionQueryParams Ignored(SCENE_QUERY_STAT(RunnerWall), false, CharacterOwner);
	for (const double Side : { 1.0, -1.0 })
	{
		if (GetWorld()->SweepSingleByObjectType(Wall, Start, Start + Right * Side * Reach, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Probe, Ignored)
			&& FMath::Abs(Wall.ImpactNormal.Z) < WallSteepness)
		{
			return true;
		}
	}
	return false;
}

float URunnerMovement::WallSide() const
{
	FHitResult Wall;
	if (!IsWallRunning() || !FindWall(Wall))
	{
		return 0;
	}
	return FVector::DotProduct(Wall.ImpactNormal, CharacterOwner->GetActorRightVector()) > 0 ? -1 : 1;
}

void URunnerMovement::StartWallRun()
{
	Timers.WallLeft = WallTime;
	Velocity.Z = FMath::Clamp(Velocity.Z, WallLiftLeast, WallLiftMost);
	SetMovementMode(MOVE_Custom, WallRunMode);
	// A wall gives the jump back.
	CharacterOwner->JumpCurrentCount = 0;
}

void URunnerMovement::LeaveWall()
{
	Timers.WallLeft = 0;
	Timers.WallWait = WallPause;
	SetMovementMode(MOVE_Falling);
}

void URunnerMovement::PhysFalling(float DeltaTime, int32 Iterations)
{
	Super::PhysFalling(DeltaTime, Iterations);
	FHitResult Wall;
	if (MovementMode == MOVE_Falling && !IsDashing() && Timers.WallWait <= 0 && !Acceleration.IsNearlyZero()
		&& Velocity.SizeSquared2D() > FMath::Square(WallMinSpeed) && FindWall(Wall))
	{
		StartWallRun();
	}
}

void URunnerMovement::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME)
	{
		return;
	}
	if (IsWallRunning())
	{
		MoveOnWall(DeltaTime, Iterations);
	}
	else if (IsLooping())
	{
		MoveOnLoop(DeltaTime, Iterations);
	}
}

void URunnerMovement::MoveOnWall(float DeltaTime, int32 Iterations)
{
	Timers.WallLeft -= DeltaTime;
	FHitResult Wall;
	if (Timers.WallLeft <= 0 || Acceleration.IsNearlyZero() || !FindWall(Wall))
	{
		LeaveWall();
		StartNewPhysics(DeltaTime, Iterations);
		return;
	}
	const FVector Normal = Wall.ImpactNormal.GetSafeNormal2D();
	const FVector Along = FVector::VectorPlaneProject(Velocity.GetSafeNormal2D(), Normal).GetSafeNormal2D();
	const double Up = Velocity.Z + GetGravityZ() * WallGravityScale * DeltaTime;
	Velocity = Along * FMath::FInterpTo(Velocity.Size2D(), static_cast<double>(WallRunSpeed), static_cast<double>(DeltaTime), 6.0);
	Velocity.Z = Up;

	FHitResult Hit;
	const FQuat Facing = FQuat::Slerp(UpdatedComponent->GetComponentQuat(), Along.ToOrientationQuat(), FMath::Min(1.f, DeltaTime * 12));
	const FVector Step = (Velocity - Normal * WallGrip) * DeltaTime;
	SafeMoveUpdatedComponent(Step, Facing, true, Hit);
	if (Hit.IsValidBlockingHit())
	{
		if (IsWalkable(Hit))
		{
			Timers.WallLeft = 0;
			ProcessLanded(Hit, 0, Iterations);
			return;
		}
		SlideAlongSurface(Step, 1 - Hit.Time, Hit.Normal, Hit, true);
	}
}

bool URunnerMovement::CanAttemptJump() const
{
	return Super::CanAttemptJump() || IsWallRunning();
}

bool URunnerMovement::DoJump(bool bReplayingMoves, float DeltaTime)
{
	FHitResult Wall;
	if (!IsWallRunning() || !FindWall(Wall))
	{
		return Super::DoJump(bReplayingMoves, DeltaTime);
	}
	const FVector Normal = Wall.ImpactNormal.GetSafeNormal2D();
	Velocity = FVector::VectorPlaneProject(Velocity, Normal) + Normal * WallJumpAway;
	Velocity.Z = WallJumpUp;
	LeaveWall();
	return true;
}

void URunnerMovement::ResetTimers()
{
	Timers = FRunnerTimers();
	bWantsDash = false;
}
