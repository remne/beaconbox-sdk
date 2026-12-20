// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "Dom/JsonObject.h"

/** Between the library's JSON and the plugin's types. */
namespace BeaconBoxJson
{
	/** An empty object for anything that is not one. */
	TSharedRef<FJsonObject> Parse(const FString& Text);

	FString Text(const FJsonObject& Json, const TCHAR* Name);

	FBeaconBoxUser ReadUser(const FJsonObject& Json);
	TArray<FBeaconBoxFriend> ReadFriends(const FJsonObject& Json);
	TArray<FBeaconBoxServerEntry> ReadServers(const FJsonObject& Json, int32& Total);
	FBeaconBoxReported ReadReported(const FJsonObject& Json);
	FBeaconBoxProgress ReadProgress(const FJsonObject& Json);
	FBeaconBoxPlaces ReadPlaces(const FJsonObject& Json);
	TArray<FBeaconBoxCloudFile> ReadFiles(const FJsonObject& Json);

	FString Write(const FBeaconBoxServerQuery& Query);
	FString Write(const FBeaconBoxReport& Report);
	/** Everything, for a new server, or only what may change later. */
	FString Write(const FBeaconBoxServerInfo& Info, bool bNew);
}
