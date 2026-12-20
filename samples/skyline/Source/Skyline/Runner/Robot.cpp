// Copyright Remne Technologies AB.

#include "Runner/Robot.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Of the neck's end over the axle. */
	constexpr float NeckHeight = 80.5f;
	constexpr float GlowIdle = 5;
	constexpr float GlowDash = 60;
	constexpr float GlowReach = 600;
	const FName GlowName(TEXT("Glow"));

	UStaticMeshComponent* AddPart(URobot* Robot, const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Part = Robot->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Robot);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetStaticMesh(Mesh);
		return Part;
	}
}

FRobotPose FRobotPose::Between(const FRobotPose& A, const FRobotPose& B, float Share)
{
	return {
		FMath::Lerp(A.Location, B.Location, Share),
		FQuat::Slerp(A.Rotation, B.Rotation, Share),
		FQuat::Slerp(A.Wheel, B.Wheel, Share),
		FQuat::Slerp(A.Head, B.Head, Share)
	};
}

URobot::URobot()
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> WheelMesh(TEXT("/Game/Models/SM_RunnerWheel.SM_RunnerWheel"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/Models/SM_RunnerBody.SM_RunnerBody"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> HeadMesh(TEXT("/Game/Models/SM_RunnerHead.SM_RunnerHead"));
	Wheel = AddPart(this, TEXT("Wheel"), WheelMesh.Object);
	Body = AddPart(this, TEXT("Body"), BodyMesh.Object);
	Head = AddPart(this, TEXT("Head"), HeadMesh.Object);
	Head->SetRelativeLocation(FVector(0, 0, NeckHeight));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghost(TEXT("/Game/Materials/M_Ghost.M_Ghost"));
	GhostMaterial = Ghost.Object;
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Glow->SetupAttachment(this);
	Glow->SetRelativeLocation(FVector(-40, 0, 10));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(GlowIdle);
	Glow->SetAttenuationRadius(GlowReach);
	Glow->SetCastShadows(false);
}

void URobot::SetColor(const FLinearColor& Color)
{
	Glow->SetLightColor(Color);
	for (UStaticMeshComponent* Part : { Wheel.Get(), Body.Get(), Head.Get() })
	{
		if (UMaterialInstanceDynamic* Light = Part->CreateAndSetMaterialInstanceDynamic(Part->GetMaterialIndex(GlowName)))
		{
			Light->SetVectorParameterValue(GlowName, Color);
		}
	}
}

void URobot::MakeGhost(const FLinearColor& Color)
{
	Glow->SetVisibility(false);
	for (UStaticMeshComponent* Part : { Wheel.Get(), Body.Get(), Head.Get() })
	{
		// Nanite cannot draw what one sees through.
		Part->SetForceDisableNanite(true);
		Part->SetCastShadow(false);
		for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
		{
			if (UMaterialInstanceDynamic* Light = Part->CreateDynamicMaterialInstance(Slot, GhostMaterial))
			{
				Light->SetVectorParameterValue(GlowName, Color);
			}
		}
	}
}

void URobot::SetDashing(bool bDashing)
{
	Glow->SetIntensity(bDashing ? GlowDash : GlowIdle);
}

void URobot::SetWheel(float Angle)
{
	Wheel->SetRelativeRotation(FQuat(FVector::YAxisVector, Angle));
}

void URobot::SetHead(const FRotator& Turn)
{
	Head->SetRelativeRotation(Turn);
}

FRobotPose URobot::GetPose() const
{
	return { GetComponentLocation(), GetComponentQuat(), Wheel->GetRelativeRotation().Quaternion(), Head->GetRelativeRotation().Quaternion() };
}

void URobot::SetPose(const FRobotPose& Pose)
{
	SetWorldLocationAndRotation(Pose.Location, Pose.Rotation);
	Wheel->SetRelativeRotation(Pose.Wheel);
	Head->SetRelativeRotation(Pose.Head);
}

ARobotDouble::ARobotDouble()
{
	Robot = CreateDefaultSubobject<URobot>(TEXT("Robot"));
	RootComponent = Robot;
}
