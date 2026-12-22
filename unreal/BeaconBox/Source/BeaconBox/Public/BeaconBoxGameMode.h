// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "GameFramework/GameModeBase.h"
#include "BeaconBoxGameMode.generated.h"

/**
 * A game mode whose server lets in only players with a good BeaconBox ticket.
 * Their names come from BeaconBox, too.
 *
 * - A dedicated server with the key in BEACONBOX_SERVER_KEY appears in the
 *   server list.
 * - A dedicated server without a key runs outside the list (StartUnlisted).
 * - A listen server hosts the game for the player's friends (StartListen).
 */
UCLASS()
class BEACONBOX_API ABeaconBoxGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** What the server list shows. Empty Map: the level's name. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	FBeaconBoxServerInfo ServerInfo;

	/** A dedicated server registers itself when the level starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	bool bRegisterServer = true;

	/**
	 * A dedicated server without a key runs outside the server list, for
	 * games whose settings allow servers run by anyone. Off: it fails.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	bool bRunWithoutKey = false;

	/** A listen server hosts the game for friends of the player. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	bool bHostListenServer = true;

	/** Lets players without a ticket in while the server is not registered. Play in the editor always does. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	bool bAllowWithoutTicket = false;

	/**
	 * LAN play without the internet: players on the local network come in
	 * without a ticket while their BeaconBox is offline. They are unverified:
	 * never admins, and their progress is not reported. Off by default.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	bool bAllowUnverifiedLan = false;

	/** Last chance to change the info, for example from the command line. */
	virtual void PrepareServerInfo(FBeaconBoxServerInfo& Info) {}

	virtual void StartPlay() override;
	virtual void PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete) override;
	virtual FString InitNewPlayer(APlayerController* NewPlayer, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal = TEXT("")) override;
	virtual void HandleSeamlessTravelPlayer(AController*& Controller) override;
	virtual void Logout(AController* Exiting) override;
	virtual void ProcessServerTravel(const FString& URL, bool bAbsolute = false) override;
};
