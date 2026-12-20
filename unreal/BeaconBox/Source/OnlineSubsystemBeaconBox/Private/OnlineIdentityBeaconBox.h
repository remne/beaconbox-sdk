// Copyright Remne Technologies AB.

#pragma once

#include "Interfaces/OnlineIdentityInterface.h"
#include "OnlineSubsystemBeaconBox.h"
#include "OnlineSubsystemTypes.h"

TEMP_UNIQUENETIDSTRING_SUBCLASS(FUniqueNetIdBeaconBox, BEACONBOX_SUBSYSTEM);

/** The one player of this PC. */
class FUserOnlineAccountBeaconBox : public FUserOnlineAccount
{
public:
	FUserOnlineAccountBeaconBox(const FString& InUserId, const FString& InGamerTag, const FString& InAvatarUrl);

	virtual FUniqueNetIdRef GetUserId() const override { return UserId; }
	virtual FString GetRealName() const override { return FString(); }
	virtual FString GetDisplayName(const FString& Platform = FString()) const override { return GamerTag; }
	/** avatar_url is the only one. */
	virtual bool GetUserAttribute(const FString& AttrName, FString& OutAttrValue) const override;
	virtual FString GetAccessToken() const override { return FString(); }
	virtual bool GetAuthAttribute(const FString& AttrName, FString& OutAttrValue) const override { return false; }
	virtual bool SetUserAttribute(const FString& AttrName, const FString& AttrValue) override { return false; }

private:
	FUniqueNetIdRef UserId;
	FString GamerTag;
	FString AvatarUrl;
};

/** Who plays. BeaconBox signed the player in before the game started. */
class FOnlineIdentityBeaconBox : public IOnlineIdentity, public TSharedFromThis<FOnlineIdentityBeaconBox, ESPMode::ThreadSafe>
{
public:
	virtual bool Login(int32 LocalUserNum, const FOnlineAccountCredentials& AccountCredentials) override;
	virtual bool Logout(int32 LocalUserNum) override;
	virtual bool AutoLogin(int32 LocalUserNum) override;
	virtual TSharedPtr<FUserOnlineAccount> GetUserAccount(const FUniqueNetId& UserId) const override;
	virtual TArray<TSharedPtr<FUserOnlineAccount>> GetAllUserAccounts() const override;
	virtual FUniqueNetIdPtr GetUniquePlayerId(int32 LocalUserNum) const override;
	virtual FUniqueNetIdPtr CreateUniquePlayerId(uint8* Bytes, int32 Size) override;
	virtual FUniqueNetIdPtr CreateUniquePlayerId(const FString& Str) override;
	virtual ELoginStatus::Type GetLoginStatus(int32 LocalUserNum) const override;
	virtual ELoginStatus::Type GetLoginStatus(const FUniqueNetId& UserId) const override;
	virtual FString GetPlayerNickname(int32 LocalUserNum) const override;
	virtual FString GetPlayerNickname(const FUniqueNetId& UserId) const override;
	/**
	 * A session ticket, good for a few minutes and only once. It is fetched
	 * ahead: an empty text means that the next one is on its way.
	 * GetLinkedAccountAuthToken waits for it instead.
	 */
	virtual FString GetAuthToken(int32 LocalUserNum) const override;
	virtual void GetLinkedAccountAuthToken(int32 LocalUserNum, const FString& TokenType, const FOnGetLinkedAccountAuthTokenCompleteDelegate& Delegate) const override;
	virtual void RevokeAuthToken(const FUniqueNetId& LocalUserId, const FOnRevokeAuthTokenCompleteDelegate& Delegate) override;
	virtual void GetUserPrivilege(const FUniqueNetId& LocalUserId, EUserPrivileges::Type Privilege, const FOnGetUserPrivilegeCompleteDelegate& Delegate, EShowPrivilegeResolveUI ShowResolveUI) override;
	virtual FPlatformUserId GetPlatformUserIdFromUniqueNetId(const FUniqueNetId& UniqueNetId) const override;
	virtual FString GetAuthType() const override { return TEXT("BeaconBox"); }

	/** Signs the player in by itself, one time. */
	void LoginOnce();

	/** Whether this is the player of this PC. */
	bool IsMe(const FUniqueNetId& UserId) const;
	/** The player's ID, or one that is not valid. */
	FUniqueNetIdRef MyId() const;

private:
	void PrepareTicket() const;

	TSharedPtr<FUserOnlineAccountBeaconBox> Account;
	bool bTriedLogin = false;
	bool bLoggingIn = false;
	mutable FString Ticket;
	mutable double TicketUntil = 0;
	mutable bool bFetchingTicket = false;
};

using FOnlineIdentityBeaconBoxRef = TSharedRef<FOnlineIdentityBeaconBox, ESPMode::ThreadSafe>;
