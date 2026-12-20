// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/Character.h"
#include "Runner.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class URobot;
class URunnerEffects;
class URunnerMovement;
class URunnerSounds;
class USpringArmComponent;
struct FInputActionValue;

/**
 * The player's robot on one wheel. URunnerMovement moves it; this class has
 * the input, the look and the camera.
 */
UCLASS()
class SKYLINE_API ARunner : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ARunner(const FObjectInitializer& Initializer);

	URunnerMovement* GetRunnerMovement() const;
	URobot& GetRobot() const { return *Robot; }

	/** Puts the runner somewhere, standing still. Server only. */
	void PlaceAt(const FTransform& Place);

	/** How far it rolled since the last call, in cm. Only for the player at this PC. */
	double TakeDistance();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Landed(const FHitResult& Hit) override;

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
	void CreateKeys();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Dash();
	/** Jumps, or skips what the camera shows instead of the race. */
	UFUNCTION()
	void JumpOrSkip();

	UFUNCTION(Client, Reliable)
	void ClientPlaced(FRotator Facing);

	/** Gives the lights the player's color, once it is known. */
	void ShowColor();
	/** Leans, tilts and spins the robot with its movement. */
	void PoseRobot(float DeltaSeconds);
	/** Turns it with the track of a loop. False if it is in none. */
	bool PoseInLoop(float DeltaSeconds);
	/** Pulls back and widens with speed, leans on walls, dips on landing. */
	void MoveCamera(float DeltaSeconds);

	/** Leans and tilts with everything that is seen. */
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<URobot> Robot;
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<URunnerEffects> Effects;
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<URunnerSounds> Sounds;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraArm;
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Keys;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DashAction;

	double Distance = 0;
	FVector LastVelocity = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::Transparent;
	float WheelAngle = 0;
	float HeadTurn = 0;
	float Lean = 0;
	float Tilt = 0;
	/** How deep the camera dips after a landing, and how fast that changes. */
	float Dip = 0;
	float DipSpeed = 0;
};
