// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "Interfaces/OnlineAchievementsInterface.h"
#include "Interfaces/OnlineLeaderboardInterface.h"
#include "Interfaces/OnlineStatsInterface.h"
#include "OnlineIdentityBeaconBox.h"

/**
 * Achievements by their API names. A progress of 100 or more unlocks one;
 * lower values are ignored, because BeaconBox reads progress from stats.
 * A dedicated server may write for any player on it.
 */
class FOnlineAchievementsBeaconBox : public IOnlineAchievements, public TSharedFromThis<FOnlineAchievementsBeaconBox, ESPMode::ThreadSafe>
{
public:
	explicit FOnlineAchievementsBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity) : Identity(InIdentity) {}

	virtual void WriteAchievements(const FUniqueNetId& PlayerId, FOnlineAchievementsWriteRef& WriteObject, const FOnAchievementsWrittenDelegate& Delegate) override;
	virtual void QueryAchievements(const FUniqueNetId& PlayerId, const FOnQueryAchievementsCompleteDelegate& Delegate) override;
	virtual void QueryAchievementDescriptions(const FUniqueNetId& PlayerId, const FOnQueryAchievementsCompleteDelegate& Delegate) override;
	virtual EOnlineCachedResult::Type GetCachedAchievement(const FUniqueNetId& PlayerId, const FString& AchievementId, FOnlineAchievement& OutAchievement) override;
	virtual EOnlineCachedResult::Type GetCachedAchievements(const FUniqueNetId& PlayerId, TArray<FOnlineAchievement>& OutAchievements) override;
	virtual EOnlineCachedResult::Type GetCachedAchievementDescription(const FString& AchievementId, FOnlineAchievementDesc& OutAchievementDesc) override;
#if !UE_BUILD_SHIPPING
	// Declared by the engine outside Shipping builds only.
	virtual bool ResetAchievements(const FUniqueNetId&) override { return false; }
#endif

private:
	FOnlineIdentityBeaconBoxRef Identity;
	TArray<FBeaconBoxAchievement> Read;
	bool bRead = false;
};

/**
 * Stats by their API names. The Publishing Studio defines whether a value
 * replaces, adds, or keeps the best; the modification type is ignored.
 */
class FOnlineStatsBeaconBox : public IOnlineStats, public TSharedFromThis<FOnlineStatsBeaconBox, ESPMode::ThreadSafe>
{
public:
	explicit FOnlineStatsBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity) : Identity(InIdentity) {}

	/** Games can read the stats of their own player only. */
	virtual void QueryStats(const FUniqueNetIdRef LocalUserId, const FUniqueNetIdRef StatsUser, const FOnlineStatsQueryUserStatsComplete& Delegate) override;
	virtual void QueryStats(const FUniqueNetIdRef LocalUserId, const TArray<FUniqueNetIdRef>& StatUsers, const TArray<FString>& StatNames, const FOnlineStatsQueryUsersStatsComplete& Delegate) override;
	virtual TSharedPtr<const FOnlineStatsUserStats> GetStats(const FUniqueNetIdRef StatsUserId) const override;
	virtual void UpdateStats(const FUniqueNetIdRef LocalUserId, const TArray<FOnlineStatsUserUpdatedStats>& UpdatedUserStats, const FOnlineStatsUpdateStatsComplete& Delegate) override;
#if !UE_BUILD_SHIPPING
	// Declared by the engine outside Shipping builds only.
	virtual void ResetStats(const FUniqueNetIdRef) override {}
#endif

private:
	FOnlineIdentityBeaconBoxRef Identity;
	TSharedPtr<const FOnlineStatsUserStats> Mine;
};

/**
 * Leaderboards by their API names. Every requested column holds the score.
 */
class FOnlineLeaderboardsBeaconBox : public IOnlineLeaderboards, public TSharedFromThis<FOnlineLeaderboardsBeaconBox, ESPMode::ThreadSafe>
{
public:
	explicit FOnlineLeaderboardsBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity) : Identity(InIdentity) {}

	/** Finds the player and their friends; others have no row. */
	virtual bool ReadLeaderboards(const TArray<FUniqueNetIdRef>& Players, FOnlineLeaderboardReadRef& ReadObject) override;
	virtual bool ReadLeaderboardsForFriends(int32 LocalUserNum, FOnlineLeaderboardReadRef& ReadObject) override;
	virtual bool ReadLeaderboardsAroundRank(int32 Rank, uint32 Range, FOnlineLeaderboardReadRef& ReadObject) override;
	/** Only around the player of this PC, at most 50 places. */
	virtual bool ReadLeaderboardsAroundUser(FUniqueNetIdRef Player, uint32 Range, FOnlineLeaderboardReadRef& ReadObject) override;
	virtual void FreeStats(FOnlineLeaderboardRead& ReadObject) override { ReadObject.Rows.Reset(); }
	/** Writes the rated stat, a whole number, to every board named. */
	virtual bool WriteLeaderboards(const FName& SessionName, const FUniqueNetId& Player, FOnlineLeaderboardWrite& WriteObject) override;
	/** Scores go out when they are written. */
	virtual bool FlushLeaderboards(const FName& SessionName) override;
	virtual bool WriteOnlinePlayerRatings(const FName&, int32, const TArray<FOnlinePlayerScore>&) override { return false; }

private:
	using FKeep = TFunction<bool(const FBeaconBoxPlace&)>;

	/** Reads pages First to Last and keeps the places that Keep likes. */
	bool Read(EBeaconBoxLeaderboardRange Range, int32 First, int32 Last, const FOnlineLeaderboardReadRef& ReadObject, FKeep Keep);

	FOnlineIdentityBeaconBoxRef Identity;
};
