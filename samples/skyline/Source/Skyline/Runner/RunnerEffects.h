// Copyright Remne Technologies AB.

#pragma once

#include "Components/ActorComponent.h"
#include "RunnerEffects.generated.h"

class ARunner;
class UNiagaraComponent;
class UNiagaraSystem;

/**
 * The particles around a runner: the trail of a dash, sparks on a wall, and
 * for the player's own runner speed lines and wisps of cloud. It only looks at
 * how the runner moves, so it works for the runners of other players too.
 */
UCLASS()
class SKYLINE_API URunnerEffects : public UActorComponent
{
	GENERATED_BODY()

public:
	URunnerEffects();

	/** Once per frame, after the robot has its pose. */
	void Show(const ARunner& Runner, const FLinearColor& Color, USceneComponent& Robot, USceneComponent& View);

	/** Also for the runners of other players. */
	bool IsDashing() const { return bDashing; }

private:
	UNiagaraComponent* Attach(UNiagaraSystem* System, USceneComponent& Parent) const;
	void ShowDash(const ARunner& Runner, const FLinearColor& Color, USceneComponent& Robot);
	void ShowWall(const ARunner& Runner, const FLinearColor& Color, USceneComponent& Robot);
	void ShowSpeed(const ARunner& Runner, USceneComponent& View);

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> DashSystem;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> WallSystem;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> SpeedSystem;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> WispSystem;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> WallSparks;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> SpeedLines;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Wisps;

	bool bDashing = false;
};
