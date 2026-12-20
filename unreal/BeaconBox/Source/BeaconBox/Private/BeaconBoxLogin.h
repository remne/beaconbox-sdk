// Copyright Remne Technologies AB.

#pragma once

#include "CoreMinimal.h"

/** What a joining game adds to the server's address. */
namespace BeaconBoxLogin
{
	/** Connect with the ticket and password as travel options. */
	FString Url(const FString& Connect, const FString& Ticket, const FString& Password);

	FString Ticket(const FString& Options);
	FString Password(const FString& Options);
}
