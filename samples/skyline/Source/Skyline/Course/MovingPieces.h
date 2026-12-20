// Copyright Remne Technologies AB.

#pragma once

#include "Course/CoursePieces.h"
#include "MovingPieces.generated.h"

class UMaterialInstanceDynamic;

/** A platform that glides to and fro. It carries those who stand on it. */
UCLASS()
class SKYLINE_API AMovingPlatform : public APlatform
{
	GENERATED_BODY()

public:
	AMovingPlatform();

	/** From the middle to the farthest place, along the platform's own axes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (Units = "cm"))
	FVector Reach = FVector(0, 500, 0);
	/** For one way there and back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 1, Units = "s"))
	float Period = 6;
	/** How much of a period it is ahead at the start, from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course")
	float Phase = 0;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	FVector Home = FVector::ZeroVector;
};

/** A wall that is there only part of the time. It blinks before it goes, and a shade shows where it will be. */
UCLASS()
class SKYLINE_API ASwitchWall : public ARunWall
{
	GENERATED_BODY()

public:
	ASwitchWall();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 1, Units = "s"))
	float Period = 4;
	/** The share of the period in which it is there. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 0, ClampMax = 1))
	float OnShare = 0.6f;
	/** How much of a period it is ahead at the start, from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course")
	float Phase = 0;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void Build() override;
	virtual void BeginPlay() override;

private:
	void Show(bool bThere, bool bBright);

	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UStaticMeshComponent> Shade;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ShadeMaterial;
	/** The light of the wall, which goes out with it. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lights;
	float LightStrength = 0;
	bool bIsThere = true;
	bool bIsBright = true;
};
