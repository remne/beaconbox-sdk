// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/Actor.h"
#include "Checkpoint.generated.h"

class ARunner;
class UBoxComponent;
class UNiagaraSystem;

/**
 * A gate on the course. The one with the highest number is the finish.
 * Runners come back here after a fall, so it stands on solid ground.
 */
UCLASS()
class SKYLINE_API ACheckpoint : public AActor
{
	GENERATED_BODY()

public:
	ACheckpoint();

	/** From 1, along the course. */
	UPROPERTY(EditAnywhere, Category = "Race", meta = (ClampMin = 1))
	int32 Number = 1;

protected:
	virtual void NotifyActorBeginOverlap(AActor* Other) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Race")
	TObjectPtr<UBoxComponent> Gate;
	UPROPERTY(VisibleAnywhere, Category = "Race")
	TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> Burst;

	/** Sparks for a runner who passes the gate in its turn. */
	void Celebrate(const ARunner& Runner) const;
};
