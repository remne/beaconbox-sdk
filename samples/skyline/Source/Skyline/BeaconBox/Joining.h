// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "BeaconBoxTypes.h"
#include "Engine/EngineBaseTypes.h"
#include "Joining.generated.h"

class UNetDriver;

enum class EJoinStep : uint8
{
	/** In no server, or in one without trouble. */
	None,
	/** The player has to type the password. */
	Password,
	/** On the way to the server. */
	Going,
	/** It did not work, or the connection was lost; see GetProblem. */
	Failed
};

/**
 * Gets the player onto a server, from four places: the server list in the
 * menu, the Join buttons in the BeaconBox client, an invitation from a
 * friend, and a lobby's match. BeaconBox starts the game for the middle two
 * if it does not run yet. A Join on a friend in a lobby goes into the lobby.
 */
UCLASS()
class SKYLINE_API UJoining : public UPlayerFeature
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** A server from the list. Asks for the password first if it has one. */
	void Join(const FBeaconBoxServerEntry& Server);
	/** The same server again, or for the first time, with this password. */
	void JoinWith(const FString& Password);
	/** The player does not want to join after all, or has read the problem. */
	void GiveUp();
	/** Joins if that is why BeaconBox started the game. Call it when the menu opens. */
	void TakeRequest();
	/** Goes to the server of a lobby's match. */
	void Go(const FBeaconBoxJoinRequest& Request);

	EJoinStep GetStep() const { return Step; }
	const FString& GetProblem() const { return Problem; }
	/** Address and port of the server the player is on, or was last. */
	const FString& GetConnect() const { return Target.Connect; }

	FSimpleMulticastDelegate OnChanged;

private:
	/** The player pressed Join in BeaconBox while the game runs. */
	UFUNCTION()
	void Requested(const FBeaconBoxJoinRequest& Request);

	void SetStep(EJoinStep NewStep, const FString& NewProblem = FString());
	void Fail(const UWorld* World, const FString& Message);
	void NetworkFailed(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Kind, const FString& Message);
	void TravelFailed(UWorld* World, ETravelFailure::Type Kind, const FString& Message);
	void MapLoaded(UWorld* World);

	EJoinStep Step = EJoinStep::None;
	FString Problem;
	/** Where to, as BeaconBox wants it. */
	FBeaconBoxJoinRequest Target;
};
