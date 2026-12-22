// Copyright Remne Technologies AB.

#pragma once

#include "CoreMinimal.h"

/** What a joining game adds to the server's address. */
namespace BeaconBoxLogin
{
	/** Connect with the ticket and password as travel options. */
	FString Url(const FString& Connect, const FString& Ticket, const FString& Password);

	/**
	 * Connect without a ticket while BeaconBox is offline, for LAN play: the
	 * server believes the ID and name only if it allows unverified LAN play.
	 */
	FString UnverifiedUrl(const FString& Connect, const FString& UserId, const FString& GamerTag, const FString& Password);

	FString Ticket(const FString& Options);
	FString Password(const FString& Options);
	/** The user ID of an unverified login; empty with a ticket. */
	FString UserId(const FString& Options);
	FString GamerTag(const FString& Options);
	/** What a login is known by until the player is in: its ticket, or its user ID. */
	FString Key(const FString& Options);
	/** The IP of an address that may end with a port. */
	FString Ip(const FString& Address);
}
