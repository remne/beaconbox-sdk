// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "BeaconBoxTypes.h"
#include "Race/Ghost.h"
#include "GhostSaves.generated.h"

class ARunnerState;

/** A ghost in the cloud. */
struct FSavedGhost
{
	/** Such as ghosts/cloudbreak/74700.ghost; the number is the time in milliseconds. */
	FString Path;
	double FinishTime = 0;
	FDateTime SavedAt = FDateTime(0);
};

/**
 * Cloud saves: the player's best runs, on every PC where the player signs in.
 * They work while BeaconBox is out of reach, too; the files go up later.
 */
UCLASS()
class SKYLINE_API UGhostSaves : public UPlayerFeature
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The saved runs, the best first. */
	const TArray<FSavedGhost>& GetSaved() const { return Saved; }
	/** The run to race against, or null. */
	const FGhost* GetRival() const { return Rival.IsSet() ? &Rival.GetValue() : nullptr; }
	/** The path of the rival, or empty. */
	const FString& GetRivalPath() const { return RivalPath; }
	/** Why the last call failed, or empty. */
	const FString& GetProblem() const { return Problem; }

	/** Looks what is in the cloud. */
	void Refresh();
	/** Loads a run to race against. An empty path races against nobody. */
	void Choose(const FString& Path);
	void Delete(const FString& Path);

	FSimpleMulticastDelegate OnChanged;

private:
	/** Saves the run if it is one of the best, and drops the slowest. */
	void Finished(ARunnerState& Runner);

	TArray<FSavedGhost> Saved;
	TOptional<FGhost> Rival;
	FString RivalPath;
	FString Problem;
	/** Until the player chooses, the rival is the best run. */
	bool bChosen = false;
};
