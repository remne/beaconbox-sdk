// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "BeaconBoxTypes.h"
#include "Career.generated.h"

class ARunnerState;

/**
 * Achievements and stats. The names are those of progression.json, which is
 * imported in the Publishing Studio.
 *
 * The player's own game reports what only concerns the player. Somebody could
 * cheat there, so races won against others come from the server; see
 * URaceServer.
 */
UCLASS()
class SKYLINE_API UCareer : public UPlayerFeature
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Asks BeaconBox what the player has reached. */
	void Refresh();
	const FBeaconBoxProgress& GetProgress() const { return Progress; }
	/** Why there is nothing to show, or empty. */
	const FString& GetProblem() const { return Problem; }

	FSimpleMulticastDelegate OnChanged;

private:
	void Fell(ARunnerState& Runner);
	void Finished(ARunnerState& Runner);
	/** Whether this is the player at this PC. */
	bool IsMe(const ARunnerState& Runner) const;

	/** Writes to the log what came of a report. */
	static void Reported(const FBeaconBoxResult& Result, const FBeaconBoxReported& Answer);

	FBeaconBoxProgress Progress;
	FString Problem;
};
