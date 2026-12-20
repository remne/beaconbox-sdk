// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ServerList.generated.h"

/** The servers of the game, with ping and filters. */
UCLASS()
class SKYLINE_API UServerList : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** What to look for. Call Refresh after a change. */
	FBeaconBoxServerQuery Query;

	/** Asks BeaconBox for the list and measures the pings again. */
	void Refresh();

	const TArray<FBeaconBoxServerEntry>& GetServers() const { return Servers; }
	bool IsLoading() const { return bLoading; }
	/** Why there is no list, or empty. */
	const FString& GetProblem() const { return Problem; }

	FSimpleMulticastDelegate OnChanged;

private:
	TArray<FBeaconBoxServerEntry> Servers;
	FString Problem;
	bool bLoading = false;
	/** Counts the requests: only the answer to the last one matters. */
	int32 Asked = 0;
};
