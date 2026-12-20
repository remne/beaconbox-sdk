// Copyright Remne Technologies AB.

#pragma once

#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Robot.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

/** Where a robot is and how it holds itself, at one moment. */
struct FRobotPose
{
	FVector Location = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	FQuat Wheel = FQuat::Identity;
	FQuat Head = FQuat::Identity;

	static FRobotPose Between(const FRobotPose& A, const FRobotPose& B, float Share);
};

/** How a robot looks: a wheel, a body, a head and their light. The axle is in its middle. */
UCLASS()
class SKYLINE_API URobot : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Of the wheel, in cm. */
	static constexpr float Radius = 34;

	URobot();

	void SetColor(const FLinearColor& Color);
	/** Makes it a robot of light, which one sees through. */
	void MakeGhost(const FLinearColor& Color);
	/** The light behind it flares up in a dash. */
	void SetDashing(bool bDashing);
	/** In radians. */
	void SetWheel(float Angle);
	void SetHead(const FRotator& Turn);

	FRobotPose GetPose() const;
	void SetPose(const FRobotPose& Pose);

private:
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GhostMaterial;
};

/** A robot that nobody steers. It shows what was recorded. */
UCLASS(NotPlaceable)
class SKYLINE_API ARobotDouble : public AActor
{
	GENERATED_BODY()

public:
	ARobotDouble();

	URobot& GetRobot() const { return *Robot; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Robot")
	TObjectPtr<URobot> Robot;
};
