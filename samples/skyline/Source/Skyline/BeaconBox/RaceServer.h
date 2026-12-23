// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "RaceServer.generated.h"

class AController;
enum class ERacePhase : uint8;
struct FBeaconBoxReported;
struct FBeaconBoxResult;
struct FBeaconBoxServerInfo;

/**
 * The server's part of BeaconBox, on a dedicated server or in the game of a
 * player who hosts. ARaceMode derives from ABeaconBoxGameMode, which starts
 * the server, checks the players' tickets and removes banned players. This
 * class says what the server list shows, marks races as Match in progress,
 * and reports who won.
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

	/**
	 * Whether this player may kick runners and change the rules: an admin
	 * from -Admins=, the host of the race, or the owner of a community
	 * server's key. The SDK knows; never trust a flag a player sends.
	 */
	static bool IsAdmin(const AController* Player);

	/**
	 * The runner's BeaconBox user ID, which a lobby's series counts points
	 * by: from the ticket, or the host's own. Empty for a runner let in
	 * without a ticket.
	 */
	static FString UserIdOf(const AController* Player);

	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;

private:
	/** Shows in the list whether a race is on. */
	void PhaseChanged(ERacePhase Phase);
	void ShowTag(const FString& Tag);
	/** Only the server can say who won: a player's game could lie. */
	void ReportWinner();

	UFUNCTION()
	void Registered(const FString& ServerId);
	/** A server without a key, or a race a player hosts, checks tickets now. */
	UFUNCTION()
	void Ready();
	UFUNCTION()
	void OutOfReach(const FString& Message);
	UFUNCTION()
	void Refused(const FString& Message);
	UFUNCTION()
	void Closed(const FString& Message);
	UFUNCTION()
	void PlayerReported(const FString& UserId, const FBeaconBoxResult& Result, const FBeaconBoxReported& Answer);
};
