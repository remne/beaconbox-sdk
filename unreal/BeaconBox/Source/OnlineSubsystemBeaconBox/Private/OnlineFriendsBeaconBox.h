// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "OnlineIdentityBeaconBox.h"

class FOnlineFriendBeaconBox : public FOnlineFriend
{
public:
	explicit FOnlineFriendBeaconBox(const FBeaconBoxFriend& Friend);

	virtual FUniqueNetIdRef GetUserId() const override { return UserId; }
	virtual FString GetRealName() const override { return FString(); }
	virtual FString GetDisplayName(const FString& Platform = FString()) const override { return GamerTag; }
	virtual bool GetUserAttribute(const FString& AttrName, FString& OutAttrValue) const override { return false; }
	virtual EInviteStatus::Type GetInviteStatus() const override { return EInviteStatus::Accepted; }
	virtual const FOnlineUserPresence& GetPresence() const override { return *Presence; }

	TSharedRef<FOnlineUserPresence> SharedPresence() const { return Presence; }

private:
	FUniqueNetIdRef UserId;
	FString GamerTag;
	TSharedRef<FOnlineUserPresence> Presence;
};

/** The friends list. Players change it in BeaconBox, not in games. */
class FOnlineFriendsBeaconBox : public IOnlineFriends, public TSharedFromThis<FOnlineFriendsBeaconBox, ESPMode::ThreadSafe>
{
public:
	/** Reads the list and what the friends do. Every ListName is the same list. */
	virtual bool ReadFriendsList(int32 LocalUserNum, const FString& ListName, const FOnReadFriendsListComplete& Delegate) override;
	virtual bool GetFriendsList(int32 LocalUserNum, const FString& ListName, TArray<TSharedRef<FOnlineFriend>>& OutFriends) override;
	virtual TSharedPtr<FOnlineFriend> GetFriend(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName) override;
	virtual bool IsFriend(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName) override;

	virtual bool DeleteFriendsList(int32 LocalUserNum, const FString& ListName, const FOnDeleteFriendsListComplete& Delegate) override;
	virtual bool SendInvite(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FOnSendInviteComplete& Delegate) override;
	virtual bool AcceptInvite(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FOnAcceptInviteComplete& Delegate) override;
	virtual bool RejectInvite(int32, const FUniqueNetId&, const FString&) override { return false; }
	virtual void SetFriendAlias(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FString& Alias, const FOnSetFriendAliasComplete& Delegate) override;
	virtual void DeleteFriendAlias(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FOnDeleteFriendAliasComplete& Delegate) override;
	virtual bool DeleteFriend(int32, const FUniqueNetId&, const FString&) override { return false; }
	virtual bool QueryRecentPlayers(const FUniqueNetId&, const FString&) override { return false; }
	virtual bool GetRecentPlayers(const FUniqueNetId&, const FString&, TArray<TSharedRef<FOnlineRecentPlayer>>&) override { return false; }
	virtual void DumpRecentPlayers() const override {}
	virtual bool BlockPlayer(int32, const FUniqueNetId&) override { return false; }
	virtual bool UnblockPlayer(int32, const FUniqueNetId&) override { return false; }
	virtual bool QueryBlockedPlayers(const FUniqueNetId&) override { return false; }
	virtual bool GetBlockedPlayers(const FUniqueNetId&, TArray<TSharedRef<FOnlineBlockedPlayer>>&) override { return false; }
	virtual void DumpBlockedPlayers() const override {}

	/** Reads the list again. An empty text means it worked. */
	void Refresh(TFunction<void(const FString& /*Error*/)> Done);
	TSharedPtr<FOnlineFriendBeaconBox> Find(const FUniqueNetId& UserId) const;

private:
	TArray<TSharedRef<FOnlineFriendBeaconBox>> Friends;
	bool bRead = false;
};

using FOnlineFriendsBeaconBoxRef = TSharedRef<FOnlineFriendsBeaconBox, ESPMode::ThreadSafe>;

/** The player's status text, and what friends do. */
class FOnlinePresenceBeaconBox : public IOnlinePresence, public TSharedFromThis<FOnlinePresenceBeaconBox, ESPMode::ThreadSafe>
{
public:
	FOnlinePresenceBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity, const FOnlineFriendsBeaconBoxRef& InFriends);

	/** Shows StatusStr, at most 64 characters. BeaconBox knows the rest itself. */
	virtual void SetPresence(const FUniqueNetId& User, const FOnlineUserPresenceStatus& Status, const FOnPresenceTaskCompleteDelegate& Delegate) override;
	virtual void QueryPresence(const FUniqueNetId& User, const FOnPresenceTaskCompleteDelegate& Delegate) override;
	virtual EOnlineCachedResult::Type GetCachedPresence(const FUniqueNetId& User, TSharedPtr<FOnlineUserPresence>& OutPresence) override;
	virtual EOnlineCachedResult::Type GetCachedPresenceForApp(const FUniqueNetId& LocalUserId, const FUniqueNetId& User, const FString& AppId, TSharedPtr<FOnlineUserPresence>& OutPresence) override;

private:
	FOnlineIdentityBeaconBoxRef Identity;
	FOnlineFriendsBeaconBoxRef Friends;
	TSharedPtr<FOnlineUserPresence> Mine;
};
