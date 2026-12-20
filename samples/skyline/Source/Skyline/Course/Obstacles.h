// Copyright Remne Technologies AB.

#pragma once

#include "Course/CoursePieces.h"
#include "Obstacles.generated.h"

/** Two arms of laser light that turn around a post. They slow down whoever they hit. Jump over them or dash through. */
UCLASS()
class SKYLINE_API ALaserBar : public AActor
{
	GENERATED_BODY()

public:
	ALaserBar();

	/** Of one arm, from the middle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 100, Units = "cm"))
	float Reach = 750;
	/** In degrees a second. Below 0 it turns the other way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course")
	float TurnSpeed = 80;
	/** At the start of the race, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course")
	float StartAngle = 0;

	/** Whether the light is on an upright capsule now. */
	bool Hits(const FVector& Middle, float Radius, float HalfHeight) const;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	double GetAngle() const;

	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UStaticMeshComponent> Post;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UBoxComponent> PostSolid;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UStaticMeshComponent> Beam;
};

/** Pushes whoever rolls over it, along its X. */
UCLASS()
class SKYLINE_API ABoostPad : public AActor
{
	GENERATED_BODY()

public:
	ABoostPad();

	/** Whether a runner with its foot here is on the pad. */
	bool Carries(const FVector& Foot) const;

private:
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UStaticMeshComponent> Pad;
};

/**
 * A track that turns over once. A robot sticks to it and leaves it a little to the
 * side and with a boost. The actor is on the ground, between the way in and the way out.
 */
UCLASS()
class SKYLINE_API ALoop : public ACoursePiece
{
	GENERATED_BODY()

public:
	ALoop();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 400, Units = "cm"))
	float Radius = 900;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 200, Units = "cm"))
	float Width = 480;
	/** From the middle of the way in to the middle of the way out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (Units = "cm"))
	float Shift = 620;

	/** Whether somebody here, who moves like this, rolls into it. */
	bool Takes(const FVector& Foot, const FVector& Velocity) const;
	/** How far around somebody on the track is, from 0 to two pi. */
	double AngleAt(const FVector& Location) const;
	/** How far to the right of the middle of the track somebody is. */
	double SideAt(const FVector& Location) const;
	/** A point over the track. Up is towards the middle of the loop. */
	FVector PlaceAt(double Angle, double Side, double Up) const;
	/** Where the track leads to. */
	FVector WayAt(double Angle) const;
	/** The middle of the whole loop. */
	FVector GetMiddle() const;

	/** The loop that somebody here rides on, or null. */
	static const ALoop* Find(const UWorld& World, const FVector& Location);

protected:
	virtual void Build() override;

private:
	double ShiftAt(double Angle) const;

	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Tiles;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Edges;
	/** They glow on the track and show which way it goes. */
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Arrows;
};
