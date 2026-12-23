// Copyright BeaconBox.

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
	FBeaconBoxLobby ReadLobby(const FJsonObject& Json);
	FBeaconBoxLobbyMember ReadLobbyMember(const FJsonObject& Json);
	TArray<FBeaconBoxLobby> ReadLobbies(const FJsonObject& Json, int32& Total);
	/** An object of texts, such as a lobby's settings. */
	TMap<FString, FString> ReadValues(const FJsonObject& Json, const TCHAR* Name);
	EBeaconBoxLobbyLeftReason LeftReason(const FString& Name);
	const TCHAR* PrivacyName(EBeaconBoxLobbyPrivacy Privacy);

	FString Write(const FBeaconBoxServerQuery& Query);
	FString Write(const FBeaconBoxReport& Report);
	FString Write(const FBeaconBoxLobbySearch& Search);
	/** An object of texts. */
	FString Write(const TMap<FString, FString>& Values);
	FString WriteNewLobby(int32 MaxMembers, EBeaconBoxLobbyPrivacy Privacy, const TMap<FString, FString>& Settings);
	FString WriteLobbySettings(const TMap<FString, FString>& Settings, TOptional<EBeaconBoxLobbyPrivacy> Privacy, int32 MaxMembers);
	/** A match on a dedicated server at Connect. */
	FString WriteServerMatch(const FString& Connect, const FString& ServerId, bool bJoinableInMatch);
	/** A match that the owner's game hosts. */
	FString WriteHostMatch(int32 GamePort, int32 QueryPort, bool bJoinableInMatch);
	/** Everything, for a new server, or only what may change later. */
	FString Write(const FBeaconBoxServerInfo& Info, bool bNew);
}
