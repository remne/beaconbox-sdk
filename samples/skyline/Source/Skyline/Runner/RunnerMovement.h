// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "RunnerMovement.generated.h"

/** What changes over time. It is saved with each move, so that the client can replay the move. */
struct FRunnerTimers
{
	float DashLeft = 0;
	float DashWait = 0;
	float WallLeft = 0;
	/** Time until the runner sticks to a wall again. */
	float WallWait = 0;
	FVector DashDirection = FVector::ForwardVector;
};

/**
 * Running, dashing, wall-running and wall-jumping. The client predicts all of
 * it and the server has the last word, as with Unreal's own movement.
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

	/** Dashes with the next move, if the last dash is long enough ago. */
	UFUNCTION(BlueprintCallable, Category = "Dash")
	void Dash() { bWantsDash = true; }

	bool IsDashing() const { return Timers.DashLeft > 0; }
	bool IsWallRunning() const;
	/** From 0, just dashed, to 1, ready. */
	float DashCharge() const { return 1 - FMath::Clamp(Timers.DashWait / DashCooldown, 0.f, 1.f); }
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

	FRunnerTimers Timers;
	bool bWantsDash = false;
};
