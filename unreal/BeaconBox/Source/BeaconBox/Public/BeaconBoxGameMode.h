// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "GameFramework/GameModeBase.h"
#include "BeaconBoxGameMode.generated.h"

/**
 * A game mode whose dedicated server appears in BeaconBox and lets in only
 * players with a good ticket. Their names come from BeaconBox, too.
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

	/** Lets players without a ticket in while the server is not registered. Play in the editor always does. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BeaconBox")
	bool bAllowWithoutTicket = false;

	/** Last chance to change the info, for example from the command line. */
	virtual void PrepareServerInfo(FBeaconBoxServerInfo& Info) {}

	virtual void StartPlay() override;
	virtual void PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete) override;
	virtual FString InitNewPlayer(APlayerController* NewPlayer, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal = TEXT("")) override;
	virtual void HandleSeamlessTravelPlayer(AController*& Controller) override;
	virtual void Logout(AController* Exiting) override;
	virtual void ProcessServerTravel(const FString& URL, bool bAbsolute = false) override;
};
