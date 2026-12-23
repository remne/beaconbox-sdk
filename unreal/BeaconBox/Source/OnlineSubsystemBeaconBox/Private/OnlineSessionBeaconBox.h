// Copyright BeaconBox.

#pragma once

#include "BeaconBoxTypes.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineIdentityBeaconBox.h"
#include "OnlineSessionSettings.h"

/** A dedicated server in the list, or a lobby. */
class FOnlineSessionInfoBeaconBox : public FOnlineSessionInfo
{
public:
	FOnlineSessionInfoBeaconBox(const FString& InConnect, const FString& InServerId);

	virtual const uint8* GetBytes() const override { return nullptr; }
	virtual int32 GetSize() const override { return 0; }
	virtual bool IsValid() const override { return !Connect.IsEmpty() || !LobbyId.IsEmpty(); }
	virtual FString ToString() const override { return ServerId->ToString(); }
	virtual FString ToDebugString() const override { return FString::Printf(TEXT("%s at %s"), *ServerId->ToString(), *Connect); }
	virtual const FUniqueNetId& GetSessionId() const override { return *ServerId; }

	/** Address and port. */
	FString Connect;
	FUniqueNetIdRef ServerId;
	/** Where to travel after JoinSession, with the ticket. */
	FString TravelUrl;
	/** Set for a lobby, whose match has no address before it starts. */
	FString LobbyId;
};

/**
 * Sessions are servers.
 *
 * - CreateSession on a dedicated server puts it into BeaconBox's server list,
 *   or runs it outside the list without a key in BEACONBOX_SERVER_KEY.
 * - CreateSession in a player's game makes it a listen server that friends
 *   join through BeaconBox. With bAllowJoinInProgress off, StartSession shows
 *   them Match in progress until EndSession.
 * - FindSessions reads the server list.
 * - JoinSession gets a ticket, which GetResolvedConnectString puts into the
 *   address. The server needs ABeaconBoxGameMode, which checks it.
 * - OnSessionUserInviteAccepted tells that the player chose a server or
 *   friend to join in BeaconBox.
 *
 * With bUseLobbiesIfAvailable, a session is a BeaconBox lobby: players gather
 * before the match.
 * - CreateSession creates the lobby; its advertised settings become the
 *   lobby's settings, as text. bShouldAdvertise makes it public,
 *   bAllowJoinViaPresenceFriendsOnly or no presence makes it friends or
 *   invited only.
 * - FindSessions with SEARCH_LOBBIES finds public lobbies whose settings
 *   equal the query's; JoinSession joins one.
 * - UpdateSession by the owner changes the settings; every member gets
 *   OnSessionSettingsUpdated, and OnSessionParticipantJoined and Left.
 * - StartSession by the owner, who listens already (UBeaconBoxServer::
 *   StartListen), starts the match; EndSession ends it. The members get
 *   UBeaconBoxSubsystem::OnLobbyMatchStarted: hand it to JoinServer.
 * - DestroySession leaves the lobby.
 */
class FOnlineSessionBeaconBox : public IOnlineSession, public TSharedFromThis<FOnlineSessionBeaconBox, ESPMode::ThreadSafe>
{
public:
	FOnlineSessionBeaconBox(FOnlineSubsystemBeaconBox& InSubsystem, const FOnlineIdentityBeaconBoxRef& InIdentity);

	virtual FNamedOnlineSession* AddNamedSession(FName SessionName, const FOnlineSessionSettings& SessionSettings) override;
	virtual FNamedOnlineSession* AddNamedSession(FName SessionName, const FOnlineSession& Session) override;
	virtual FUniqueNetIdPtr CreateSessionIdFromString(const FString& SessionIdStr) override;
	virtual FNamedOnlineSession* GetNamedSession(FName SessionName) override;
	virtual void RemoveNamedSession(FName SessionName) override;
	virtual bool HasPresenceSession() override;
	virtual EOnlineSessionState::Type GetSessionState(FName SessionName) const override;
	virtual bool CreateSession(int32 HostingPlayerNum, FName SessionName, const FOnlineSessionSettings& NewSessionSettings) override;
	virtual bool CreateSession(const FUniqueNetId& HostingPlayerId, FName SessionName, const FOnlineSessionSettings& NewSessionSettings) override;
	virtual bool StartSession(FName SessionName) override;
	virtual bool UpdateSession(FName SessionName, FOnlineSessionSettings& UpdatedSessionSettings, bool bShouldRefreshOnlineData) override;
	virtual bool EndSession(FName SessionName) override;
	virtual bool DestroySession(FName SessionName, const FOnDestroySessionCompleteDelegate& CompletionDelegate) override;
	virtual bool IsPlayerInSession(FName SessionName, const FUniqueNetId& UniqueId) override;
	virtual bool StartMatchmaking(const TArray<FUniqueNetIdRef>& LocalPlayers, FName SessionName, const FOnlineSessionSettings& NewSessionSettings, TSharedRef<FOnlineSessionSearch>& SearchSettings) override;
	virtual bool CancelMatchmaking(int32 SearchingPlayerNum, FName SessionName) override;
	virtual bool CancelMatchmaking(const FUniqueNetId& SearchingPlayerId, FName SessionName) override;
	virtual bool FindSessions(int32 SearchingPlayerNum, const TSharedRef<FOnlineSessionSearch>& SearchSettings) override;
	virtual bool FindSessions(const FUniqueNetId& SearchingPlayerId, const TSharedRef<FOnlineSessionSearch>& SearchSettings) override;
	virtual bool FindSessionById(const FUniqueNetId& SearchingUserId, const FUniqueNetId& SessionId, const FUniqueNetId& FriendId, const FOnSingleSessionResultCompleteDelegate& CompletionDelegate) override;
	virtual bool CancelFindSessions() override;
	virtual bool PingSearchResults(const FOnlineSessionSearchResult& SearchResult) override;
	virtual bool JoinSession(int32 LocalUserNum, FName SessionName, const FOnlineSessionSearchResult& DesiredSession) override;
	virtual bool JoinSession(const FUniqueNetId& LocalUserId, FName SessionName, const FOnlineSessionSearchResult& DesiredSession) override;
	// Players join friends in BeaconBox; OnSessionUserInviteAccepted follows.
	virtual bool FindFriendSession(int32 LocalUserNum, const FUniqueNetId& Friend) override;
	virtual bool FindFriendSession(const FUniqueNetId& LocalUserId, const FUniqueNetId& Friend) override;
	virtual bool FindFriendSession(const FUniqueNetId& LocalUserId, const TArray<FUniqueNetIdRef>& FriendList) override;
	virtual bool SendSessionInviteToFriend(int32 LocalUserNum, FName SessionName, const FUniqueNetId& Friend) override;
	virtual bool SendSessionInviteToFriend(const FUniqueNetId& LocalUserId, FName SessionName, const FUniqueNetId& Friend) override;
	virtual bool SendSessionInviteToFriends(int32 LocalUserNum, FName SessionName, const TArray<FUniqueNetIdRef>& Friends) override;
	virtual bool SendSessionInviteToFriends(const FUniqueNetId& LocalUserId, FName SessionName, const TArray<FUniqueNetIdRef>& Friends) override;
	virtual bool GetResolvedConnectString(FName SessionName, FString& ConnectInfo, FName PortType) override;
	virtual bool GetResolvedConnectString(const FOnlineSessionSearchResult& SearchResult, FName PortType, FString& ConnectInfo) override;
	virtual FOnlineSessionSettings* GetSessionSettings(FName SessionName) override;
	virtual bool RegisterPlayer(FName SessionName, const FUniqueNetId& PlayerId, bool bWasInvited) override;
	virtual bool RegisterPlayers(FName SessionName, const TArray<FUniqueNetIdRef>& Players, bool bWasInvited) override;
	virtual bool UnregisterPlayer(FName SessionName, const FUniqueNetId& PlayerId) override;
	virtual bool UnregisterPlayers(FName SessionName, const TArray<FUniqueNetIdRef>& Players) override;
	virtual void RegisterLocalPlayer(const FUniqueNetId& PlayerId, FName SessionName, const FOnRegisterLocalPlayerCompleteDelegate& Delegate) override;
	virtual void UnregisterLocalPlayer(const FUniqueNetId& PlayerId, FName SessionName, const FOnUnregisterLocalPlayerCompleteDelegate& Delegate) override;
	virtual int32 GetNumSessions() override { return Sessions.Num() + LanSessions.Num(); }
	virtual void DumpSessionState() override;

	/** Hands a join chosen in BeaconBox to the game, once it listens. */
	void DeliverInvite();

	/** From then on, the lobby session stays as the lobby is. */
	void ListenToLobby();

private:
	bool Join(FName SessionName, const FOnlineSessionSearchResult& DesiredSession);
	bool CreateLobby(FName SessionName, const FOnlineSessionSettings& Settings);
	bool FindLobbies(const TSharedRef<FOnlineSessionSearch>& SearchSettings);
	bool JoinLobby(FName SessionName, const FOnlineSessionSearchResult& DesiredSession);
	/** The session that is a lobby, if any. */
	FNamedOnlineSession* LobbySession();
	static bool IsLobby(const FOnlineSession& Session);
	void SyncLobby();
	/** What the server list shows, from a session's settings. */
	FBeaconBoxServerInfo InfoOf(const FOnlineSessionSettings& Settings) const;
	const FNamedOnlineSession* Find(FName SessionName) const;

	/**
	 * LAN games are the engine's own: LAN hosting and LAN searches
	 * go to the LAN beacon of the Null subsystem, and its answers come back as
	 * this interface's. Null when the OnlineSubsystemNull plugin is off.
	 */
	static IOnlineSessionPtr Lan();
	bool IsLan(FName SessionName) const { return LanSessions.Contains(SessionName); }
	/** A search result of the LAN beacon, not of BeaconBox. */
	static bool IsLanResult(const FOnlineSessionSearchResult& Result);
	bool CreateLan(int32 HostingPlayerNum, FName SessionName, const FOnlineSessionSettings& Settings);
	bool FindLan(int32 SearchingPlayerNum, const TSharedRef<FOnlineSessionSearch>& SearchSettings);
	bool JoinLan(int32 LocalUserNum, FName SessionName, const FOnlineSessionSearchResult& DesiredSession);
	/** Passes the LAN beacon's answers on, once. */
	void RelayLan(IOnlineSession& Null);

	FOnlineSubsystemBeaconBox& Subsystem;
	FOnlineIdentityBeaconBoxRef Identity;
	/** Shared pointers, because games keep the plain ones. */
	TArray<TSharedRef<FNamedOnlineSession>> Sessions;
	TSharedPtr<FOnlineSessionSearch> Search;
	/** The sessions the LAN beacon holds. */
	TSet<FName> LanSessions;
	bool bLanSearch = false;
	bool bLanRelayed = false;
	bool bLobbyListened = false;
	/** The lobby's settings when it last changed. */
	TMap<FString, FString> LobbySettingsSeen;
};
