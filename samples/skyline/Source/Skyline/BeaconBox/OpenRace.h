// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "OpenRace.generated.h"

class ARaceState;

/**
 * The Join button that friends see on the player in BeaconBox. It is there
 * while the player is on a server with a free place and lets friends join.
 * During a race friends see it greyed out, with "Match in progress". On a
 * race that a player hosts, only the host's friends see the button: the
 * host chose to show them the address.
 */
UCLASS()
class SKYLINE_API UOpenRace : public UPlayerFeature
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The player's choice, in the pause menu. */
	bool DoFriendsJoin() const { return bFriendsJoin; }
	void SetFriendsJoin(bool bValue);

	/** Whether friends can join right now. */
	bool IsOpen() const { return !Shown.IsEmpty(); }

	/**
	 * For a player who hosts: a friend's game got no answer from this one
	 * lately, so the host should forward the ports.
	 */
	bool IsUnreachable() const { return FPlatformTime::Seconds() < UnreachableUntil; }

private:
	UFUNCTION()
	void HostUnreachable();

	/** Tells BeaconBox when the server, the choice or the number of runners changes. */
	bool Look(float);

	bool bFriendsJoin = true;
	/** What BeaconBox knows; empty while friends cannot join. */
	FString Shown;
	FTSTicker::FDelegateHandle Ticker;
	/** When the host's notice goes away, in real seconds. */
	double UnreachableUntil = 0;
};
