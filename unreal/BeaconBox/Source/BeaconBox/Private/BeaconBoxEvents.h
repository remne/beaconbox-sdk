// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "Templates/Function.h"

#include "beaconbox_sdk.h"

/** An event of the library, copied. */
struct FBeaconBoxAnswer
{
	int32 Kind = 0;
	uint32 Request = 0;
	/** As the library sent it. */
	int32 Code = 0;
	FString Message;
	TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
	TArray<uint8> Data;
	/** Set instead of Code when the call itself failed. */
	TOptional<FBeaconBoxResult> Failure;

	FBeaconBoxResult Result() const;
};

/**
 * Pumps the library once per frame. It has one callback, so the events for the
 * player's game and those for a dedicated server are told apart here.
 */
class FBeaconBoxEvents
{
public:
	using FHandler = TFunction<void(const FBeaconBoxAnswer&)>;

	static FBeaconBoxEvents& Get();

	void SetClient(FHandler Handler);
	void SetServer(FHandler Handler);

	/** Delivers what arrived. Called every frame. */
	void Pump();

private:
	static void Receive(const BbEvent* Event, void* Self);
	void Listen();

	FHandler Client;
	FHandler Server;
	TArray<FBeaconBoxAnswer> Queue;
	FTSTicker::FDelegateHandle Ticker;
};

namespace BeaconBox
{
	/** The result of a call that returned Code. */
	FBeaconBoxResult ResultOf(int32 Code);
	FString LastError();
}
