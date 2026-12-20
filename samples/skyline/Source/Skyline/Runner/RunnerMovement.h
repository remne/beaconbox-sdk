// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "RunnerMovement.generated.h"

class ALoop;

/** What changes over time. It is saved with each move, so that the client can replay the move. */
struct FRunnerTimers
{
	float DashLeft = 0;
	float DashWait = 0;
	float WallLeft = 0;
	/** Time until the runner sticks to a wall again. */
	float WallWait = 0;
	float BoostLeft = 0;
	float StumbleLeft = 0;
	/** Time until the next laser can hit. */
	float StumbleWait = 0;
	/** Time until a loop takes the runner again. */
	float LoopWait = 0;
	FVector DashDirection = FVector::ForwardVector;
};

/**
 * Running, dashing, wall-running, wall-jumping, and what the course does to a
 * runner. The client predicts all of it and the server has the last word, as
 * with Unreal's own movement.
 */
UCLASS()
class SKYLINE_API URunnerMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	URunnerMovement();

	UPROPERTY(EditAnywhere, Category = "Dash", meta = (Units = "cm/s"))
	float DashSpeed = 3200;
	UPROPERTY(EditAnywhere, Category = "Dash", meta = (Units = "s"))
	float DashTime = 0.22f;
	UPROPERTY(EditAnywhere, Category = "Dash", meta = (Units = "s"))
	float DashCooldown = 1.2f;

	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "cm/s"))
	float WallRunSpeed = 1700;
	/** Slower runners do not stick. */
	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "cm/s"))
	float WallMinSpeed = 600;
	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "s"))
	float WallTime = 1.6f;
	UPROPERTY(EditAnywhere, Category = "Wall")
	float WallGravityScale = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "cm"))
	float WallReach = 60;
	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "cm/s"))
	float WallJumpAway = 900;
	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "cm/s"))
	float WallJumpUp = 1050;
	UPROPERTY(EditAnywhere, Category = "Wall", meta = (Units = "s"))
	float WallPause = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Course", meta = (Units = "cm/s"))
	float BoostSpeed = 2600;
	UPROPERTY(EditAnywhere, Category = "Course", meta = (Units = "s"))
	float BoostTime = 1.1f;
	/** After a hit by a laser. */
	UPROPERTY(EditAnywhere, Category = "Course", meta = (Units = "cm/s"))
	float StumbleSpeed = 420;
	UPROPERTY(EditAnywhere, Category = "Course", meta = (Units = "s"))
	float StumbleTime = 0.8f;
	UPROPERTY(EditAnywhere, Category = "Course", meta = (Units = "cm/s"))
	float LoopSpeed = 2300;
	/** To the left and right on the track of a loop. */
	UPROPERTY(EditAnywhere, Category = "Course", meta = (Units = "cm/s"))
	float LoopSideSpeed = 450;

	/** Dashes with the next move, if the last dash is long enough ago. */
	UFUNCTION(BlueprintCallable, Category = "Dash")
	void Dash() { bWantsDash = true; }

	bool IsDashing() const { return Timers.DashLeft > 0; }
	bool IsWallRunning() const;
	bool IsLooping() const;
	bool IsBoosting() const { return Timers.BoostLeft > 0; }
	bool IsStumbling() const { return Timers.StumbleLeft > 0; }
	/** From 0, just dashed, to 1, ready. */
	float DashCharge() const { return 1 - FMath::Clamp(Timers.DashWait / DashCooldown, 0.f, 1.f); }
	/** Along the ground, or along the track of a loop. */
	double GetRollSpeed() const { return IsLooping() ? Velocity.Size() : Velocity.Size2D(); }
	/** -1 with a wall to the left, 1 to the right, otherwise 0. */
	float WallSide() const;
	/** Forgets dashes and walls, for a new start. */
	void ResetTimers();

	virtual float GetMaxSpeed() const override;
	virtual float GetGravityZ() const override;
	virtual bool CanAttemptJump() const override;
	virtual bool DoJump(bool bReplayingMoves, float DeltaTime) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

protected:
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual void PhysFalling(float DeltaTime, int32 Iterations) override;
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

private:
	friend class FRunnerMove;

	bool FindWall(FHitResult& Wall) const;
	void StartWallRun();
	void LeaveWall();
	void MoveOnWall(float DeltaTime, int32 Iterations);

	/** Lasers, pads and loops where the runner is. */
	void FeelCourse();
	void StartLoop(const ALoop& Loop);
	void MoveOnLoop(float DeltaTime, int32 Iterations);

	FRunnerTimers Timers;
	bool bWantsDash = false;
};
