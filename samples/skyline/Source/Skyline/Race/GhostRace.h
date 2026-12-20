// Copyright Remne Technologies AB.

#pragma once

#include "Race/Ghost.h"
#include "Subsystems/WorldSubsystem.h"
#include "GhostRace.generated.h"

class ARaceState;
class ARobotDouble;
class ARunner;

/** Records the player's run, and shows a ghost to race against while the player is alone. */
UCLASS()
class SKYLINE_API UGhostRace : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The run so far. After the finish it is complete. */
	const FGhost& GetRecording() const { return Recording; }

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Record(const ARunner& Runner, double Time);
	void ShowRival(const ARaceState& Race, float DeltaTime);
	void HideRival();

	FGhost Recording;
	UPROPERTY(Transient)
	TObjectPtr<ARobotDouble> Rival;
	float RivalWheel = 0;
};
