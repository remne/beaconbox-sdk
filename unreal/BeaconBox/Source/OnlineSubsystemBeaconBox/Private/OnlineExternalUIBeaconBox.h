// Copyright Remne Technologies AB.

#pragma once

#include "Interfaces/OnlineExternalUIInterface.h"
#include "OnlineIdentityBeaconBox.h"

/**
 * Opens pages of the BeaconBox client. It is a window of its own, not an
 * overlay: a game in full screen goes to the background.
 */
class FOnlineExternalUIBeaconBox : public IOnlineExternalUI
{
public:
	explicit FOnlineExternalUIBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity) : Identity(InIdentity) {}

	/** The player is signed in already; answers at once. */
	virtual bool ShowLoginUI(const int ControllerIndex, bool bShowOnlineOnly, bool bShowSkipButton, const FOnLoginUIClosedDelegate& Delegate) override;
	virtual bool ShowAccountCreationUI(const int, const FOnAccountCreationUIClosedDelegate&) override { return false; }
	virtual bool ShowFriendsUI(int32 LocalUserNum) override;
	/** The friends list, where a friend's menu has the invitation. */
	virtual bool ShowInviteUI(int32 LocalUserNum, FName SessionName) override;
	virtual bool ShowAchievementsUI(int32 LocalUserNum) override;
	virtual bool ShowLeaderboardUI(const FString& LeaderboardName) override;
	/** Opens https and http addresses in the web browser. */
	virtual bool ShowWebURL(const FString& Url, const FShowWebUrlParams& ShowParams, const FOnShowWebUrlClosedDelegate& Delegate) override;
	virtual bool CloseWebURL() override { return false; }
	virtual bool ShowProfileUI(const FUniqueNetId& Requestor, const FUniqueNetId& Requestee, const FOnProfileUIClosedDelegate& Delegate) override;
	virtual bool ShowAccountUpgradeUI(const FUniqueNetId&) override { return false; }
	virtual bool ShowStoreUI(int32, const FShowStoreParams&, const FOnShowStoreUIClosedDelegate&) override { return false; }
	virtual bool ShowSendMessageUI(int32, const FShowSendMessageParams&, const FOnShowSendMessageUIClosedDelegate&) override { return false; }

private:
	/** Opens a section of the client; false without BeaconBox. */
	bool Open(const TCHAR* Section) const;

	FOnlineIdentityBeaconBoxRef Identity;
};
