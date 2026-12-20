// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/Actor.h"
#include "Checkpoint.generated.h"

class ARunner;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundBase;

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

	/** A pulse of light. */
	void Pulse(const FLinearColor& Color);

	virtual void Tick(float DeltaSeconds) override;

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
	/** Lights up the ground and the air around the gate in a pulse. */
	UPROPERTY(VisibleAnywhere, Category = "Race")
	TObjectPtr<UPointLightComponent> Flash;
	/** The light along the frame. It has its own material from the first pulse on. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Neon;

	UPROPERTY()
	TObjectPtr<USoundBase> Chime;

	/** The neon without a pulse. */
	FLinearColor NeonColor;
	float NeonStrength = 0;
	FLinearColor PulseColor;
	/** Seconds since the pulse began. */
	float PulseAge = 0;

	/** A pulse of light for a runner who passes the gate in its turn. */
	void Celebrate(const ARunner& Runner);
	/** From 0, as always, to 1, the top of the pulse. */
	void ShowPulse(float Power);
};
