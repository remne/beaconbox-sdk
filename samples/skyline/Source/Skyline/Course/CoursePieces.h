// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/Actor.h"
#include "CoursePieces.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;

/**
 * A part of a course that puts itself together from models when its size
 * changes. What a runner touches is one plain box, so no seam can trip it.
 */
UCLASS(Abstract)
class SKYLINE_API ACoursePiece : public AActor
{
	GENERATED_BODY()

public:
	ACoursePiece();

	/** Along X, from where the runners arrive. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 200, Units = "cm"))
	float Length = 1000;

	/** The material of everything that glows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course")
	TObjectPtr<UMaterialInterface> Light;

	/** Beside the way that cameras fly along, such as a shortcut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course")
	bool bBesideTheWay = false;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void Build() {}
	/** For pieces that move or change. Only in a constructor. */
	void MakeMovable();
	UBoxComponent& GetSolid() const { return *Solid; }
	const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& GetModels() const { return Models; }

	UInstancedStaticMeshComponent* AddModels(const TCHAR* Name, UStaticMesh* Mesh);
	/** The box to touch, from its middle and its full size. */
	void SetSolid(const FVector& Middle, const FVector& Size);

private:
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UBoxComponent> Solid;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Models;
};

/** Something to run on. Its top is at the height of the actor. */
UCLASS()
class SKYLINE_API APlatform : public ACoursePiece
{
	GENERATED_BODY()

public:
	APlatform();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Course", meta = (ClampMin = 200, Units = "cm"))
	float Width = 800;

protected:
	virtual void Build() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Tiles;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Edges;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Corners;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Engines;
};

/** A wall to run along, on both of its sides. Its foot is at the height of the actor. */
UCLASS()
class SKYLINE_API ARunWall : public ACoursePiece
{
	GENERATED_BODY()

public:
	ARunWall();

protected:
	virtual void Build() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Panels;
	UPROPERTY(VisibleAnywhere, Category = "Course")
	TObjectPtr<UInstancedStaticMeshComponent> Ends;
};
