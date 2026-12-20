// Copyright Remne Technologies AB.

#pragma once

#include "OnlineSubsystemImpl.h"

#ifndef BEACONBOX_SUBSYSTEM
#define BEACONBOX_SUBSYSTEM FName(TEXT("BeaconBox"))
#endif

/** Settings of a session or search beyond Unreal's own. All are texts. */
#define SETTING_BEACONBOX_NAME FName(TEXT("BEACONBOX_NAME"))
#define SETTING_BEACONBOX_REGION FName(TEXT("BEACONBOX_REGION"))
/** Tags, separated by commas. */
#define SETTING_BEACONBOX_TAGS FName(TEXT("BEACONBOX_TAGS"))
#define SETTING_BEACONBOX_NETVERSION FName(TEXT("BEACONBOX_NETVERSION"))
/** On a server: what players must know. In a search result, set before JoinSession: what the player typed. */
#define SETTING_BEACONBOX_PASSWORD FName(TEXT("BEACONBOX_PASSWORD"))
/** In a search result, true or false: the server asks for a password. */
#define SETTING_BEACONBOX_PASSWORD_PROTECTED FName(TEXT("BEACONBOX_PASSWORD_PROTECTED"))

using FOnlineIdentityBeaconBoxPtr = TSharedPtr<class FOnlineIdentityBeaconBox, ESPMode::ThreadSafe>;
using FOnlineFriendsBeaconBoxPtr = TSharedPtr<class FOnlineFriendsBeaconBox, ESPMode::ThreadSafe>;
using FOnlinePresenceBeaconBoxPtr = TSharedPtr<class FOnlinePresenceBeaconBox, ESPMode::ThreadSafe>;
using FOnlineSessionBeaconBoxPtr = TSharedPtr<class FOnlineSessionBeaconBox, ESPMode::ThreadSafe>;
using FOnlineExternalUIBeaconBoxPtr = TSharedPtr<class FOnlineExternalUIBeaconBox, ESPMode::ThreadSafe>;
using FOnlineAchievementsBeaconBoxPtr = TSharedPtr<class FOnlineAchievementsBeaconBox, ESPMode::ThreadSafe>;
using FOnlineStatsBeaconBoxPtr = TSharedPtr<class FOnlineStatsBeaconBox, ESPMode::ThreadSafe>;
using FOnlineLeaderboardsBeaconBoxPtr = TSharedPtr<class FOnlineLeaderboardsBeaconBox, ESPMode::ThreadSafe>;
using FOnlineUserCloudBeaconBoxPtr = TSharedPtr<class FOnlineUserCloudBeaconBox, ESPMode::ThreadSafe>;

/**
 * Unreal's Online Subsystem on BeaconBox, for games that already use it.
 * A new game has less to learn with UBeaconBoxSubsystem.
 *
 * DefaultEngine.ini:
 *   [OnlineSubsystem]
 *   DefaultPlatformService=BeaconBox
 */
class ONLINESUBSYSTEMBEACONBOX_API FOnlineSubsystemBeaconBox : public FOnlineSubsystemImpl
{
public:
	explicit FOnlineSubsystemBeaconBox(FName InInstanceName);
	virtual ~FOnlineSubsystemBeaconBox() override;

	virtual IOnlineSessionPtr GetSessionInterface() const override;
	virtual IOnlineFriendsPtr GetFriendsInterface() const override;
	virtual IOnlineUserCloudPtr GetUserCloudInterface() const override;
	virtual IOnlineLeaderboardsPtr GetLeaderboardsInterface() const override;
	virtual IOnlineExternalUIPtr GetExternalUIInterface() const override;
	virtual IOnlineIdentityPtr GetIdentityInterface() const override;
	virtual IOnlineAchievementsPtr GetAchievementsInterface() const override;
	virtual IOnlinePresencePtr GetPresenceInterface() const override;
	virtual IOnlineStatsPtr GetStatsInterface() const override;

	// BeaconBox has none of these.
	virtual IOnlinePartyPtr GetPartyInterface() const override { return nullptr; }
	virtual IOnlineGroupsPtr GetGroupsInterface() const override { return nullptr; }
	virtual IOnlineSharedCloudPtr GetSharedCloudInterface() const override { return nullptr; }
	virtual IOnlineEntitlementsPtr GetEntitlementsInterface() const override { return nullptr; }
	virtual IOnlineVoicePtr GetVoiceInterface() const override { return nullptr; }
	virtual IOnlineTimePtr GetTimeInterface() const override { return nullptr; }
	virtual IOnlineTitleFilePtr GetTitleFileInterface() const override { return nullptr; }
	virtual IOnlineStoreV2Ptr GetStoreV2Interface() const override { return nullptr; }
	virtual IOnlinePurchasePtr GetPurchaseInterface() const override { return nullptr; }
	virtual IOnlineEventsPtr GetEventsInterface() const override { return nullptr; }
	virtual IOnlineSharingPtr GetSharingInterface() const override { return nullptr; }
	virtual IOnlineUserPtr GetUserInterface() const override { return nullptr; }
	virtual IOnlineMessagePtr GetMessageInterface() const override { return nullptr; }
	virtual IOnlineChatPtr GetChatInterface() const override { return nullptr; }
	virtual IOnlineTurnBasedPtr GetTurnBasedInterface() const override { return nullptr; }
	virtual IOnlineTournamentPtr GetTournamentInterface() const override { return nullptr; }
	virtual IMessageSanitizerPtr GetMessageSanitizer(int32, FString&) const override { return nullptr; }

	virtual bool Init() override;
	virtual bool Shutdown() override;
	virtual FString GetAppId() const override;
	virtual FText GetOnlineServiceName() const override;
	virtual bool Tick(float DeltaTime) override;

private:
	FOnlineIdentityBeaconBoxPtr Identity;
	FOnlineFriendsBeaconBoxPtr Friends;
	FOnlinePresenceBeaconBoxPtr Presence;
	FOnlineSessionBeaconBoxPtr Sessions;
	FOnlineExternalUIBeaconBoxPtr ExternalUI;
	FOnlineAchievementsBeaconBoxPtr Achievements;
	FOnlineStatsBeaconBoxPtr Stats;
	FOnlineLeaderboardsBeaconBoxPtr Leaderboards;
	FOnlineUserCloudBeaconBoxPtr UserCloud;
};
