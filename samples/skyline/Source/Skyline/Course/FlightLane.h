// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/Actor.h"
#include "FlightLane.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

/**
 * Vehicles that fly one after the other along X, for the eye only. At the end of
 * the lane they shrink away, and they grow at its beginning. Best hidden in a tower.
 */
UCLASS()
class SKYLINE_API AFlightLane : public AActor
{
	GENERATED_BODY()

public:
	AFlightLane();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane")
	TObjectPtr<UStaticMesh> Vehicle;
	/** Moves with each vehicle, such as a screen of light. Not needed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane")
	TObjectPtr<UStaticMesh> Addition;
	/** The material of everything that glows in the lane's color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane")
	TObjectPtr<UMaterialInterface> Light;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane", meta = (ClampMin = 1000, Units = "cm"))
	float Length = 60000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane", meta = (ClampMin = 1))
	int32 Vehicles = 12;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane", meta = (ClampMin = 0.1))
	float Size = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane", meta = (Units = "cm/s"))
	float Speed = 2500;
	/** How far a vehicle flies beside, above or below the middle of the lane. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane", meta = (Units = "cm"))
	float Spread = 300;
	/** Other numbers give other distances. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lane")
	int32 Seed = 1;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Lane")
	TObjectPtr<UInstancedStaticMeshComponent> Row;
	UPROPERTY(VisibleAnywhere, Category = "Lane")
	TObjectPtr<UInstancedStaticMeshComponent> Additions;
	/** Where each vehicle is at the start. */
	TArray<FVector> Places;

	void Place(double Way, bool bFirst);
};
