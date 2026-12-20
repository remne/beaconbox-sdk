// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "RaceServer.generated.h"

enum class ERacePhase : uint8;
struct FBeaconBoxServerInfo;

/**
 * The dedicated server's part of BeaconBox. ARaceMode derives from
 * ABeaconBoxGameMode, which registers the server, checks the players' tickets
 * and removes banned players. This class says what the server list shows.
 */
UCLASS()
class SKYLINE_API URaceServer : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Name, region and places from the command line: -ServerName="My server"
	 * -Region=eu-north -MaxPlayers=8. The password comes from the environment
	 * variable SKYLINE_SERVER_PASSWORD, because Unreal logs its command line.
	 */
	static void Describe(FBeaconBoxServerInfo& Info);

	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;

private:
	/** Shows in the list whether a race is on. */
	void PhaseChanged(ERacePhase Phase);

	UFUNCTION()
	void Registered(const FString& ServerId);
	UFUNCTION()
	void OutOfReach(const FString& Message);
	UFUNCTION()
	void Refused(const FString& Message);
	UFUNCTION()
	void Closed(const FString& Message);
};
