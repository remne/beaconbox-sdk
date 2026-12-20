// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "BeaconBoxTypes.h"
#include "Friends.generated.h"

/** The player's friends, and invitations to them. */
UCLASS()
class SKYLINE_API UFriends : public UPlayerFeature
{
	GENERATED_BODY()

public:
	/** Asks BeaconBox who is online and what they do. */
	void Refresh();
	/**
	 * Invites a friend to the server the player is on. They see it in
	 * BeaconBox, and if they accept, UJoining brings their game here.
	 */
	void Invite(const FString& UserId);

	const TArray<FBeaconBoxFriend>& GetFriends() const { return Friends; }
	bool WasInvited(const FString& UserId) const { return Invited.Contains(UserId); }
	/** Why there is no list or the last invitation failed, or empty. */
	const FString& GetProblem() const { return Problem; }

	FSimpleMulticastDelegate OnChanged;

private:
	TArray<FBeaconBoxFriend> Friends;
	TSet<FString> Invited;
	FString Problem;
};
