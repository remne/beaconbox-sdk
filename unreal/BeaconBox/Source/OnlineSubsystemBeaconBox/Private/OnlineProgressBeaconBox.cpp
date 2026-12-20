// Copyright Remne Technologies AB.

#include "OnlineProgressBeaconBox.h"

#include "BeaconBoxServer.h"
#include "BeaconBoxSubsystem.h"
#include "OnlineError.h"

namespace
{
	constexpr int32 PlacesPerPage = 50;
	constexpr double FullProgress = 100;

	/** Any kind of number. */
	bool ReadNumber(const FVariantData& Value, double& Number)
	{
		return Value.IsNumeric() && LexTryParseString(Number, *Value.ToString());
	}

	/** Reports for the player of this PC, or on a server for one of its players. */
	void Send(const FOnlineIdentityBeaconBox& Identity, const FUniqueNetId& Player, const FBeaconBoxReport& Report, TFunction<void(const FBeaconBoxResult&)> Done)
	{
		UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
		UBeaconBoxServer* Server = UBeaconBoxServer::Get();
		if (Identity.IsMe(Player) && BeaconBox != nullptr)
		{
			BeaconBox->ReportProgress(Report, FBeaconBoxReportDone::CreateLambda([Done](const FBeaconBoxResult& Result, const FBeaconBoxReported&) { Done(Result); }));
		}
		else if (Server != nullptr && Server->IsRunning())
		{
			// The SDK keeps trying from here on.
			Done(Server->ReportProgress(Player.ToString(), Report));
		}
		else
		{
			Done({ EBeaconBoxError::Refused, TEXT("A game reports for its own player only.") });
		}
	}

	FOnlineError ErrorOf(const FBeaconBoxResult& Result)
	{
		return Result.IsOk() ? FOnlineError(true) : FOnlineError(Result.Message);
	}

	FVariantData ScoreAs(EOnlineKeyValuePairDataType::Type Type, int64 Score)
	{
		switch (Type)
		{
		case EOnlineKeyValuePairDataType::Int32: return FVariantData(static_cast<int32>(FMath::Clamp<int64>(Score, MIN_int32, MAX_int32)));
		case EOnlineKeyValuePairDataType::Float: return FVariantData(static_cast<float>(Score));
		case EOnlineKeyValuePairDataType::Double: return FVariantData(static_cast<double>(Score));
		case EOnlineKeyValuePairDataType::String: return FVariantData(LexToString(Score));
		default: return FVariantData(Score);
		}
	}

	void AddRow(FOnlineLeaderboardRead& ReadObject, const FBeaconBoxPlace& Place)
	{
		FOnlineStatsRow& Row = ReadObject.Rows.Emplace_GetRef(Place.GamerTag, FUniqueNetIdBeaconBox::Create(Place.UserId));
		Row.Rank = Place.Rank;
		Row.Columns.Add(ReadObject.SortedColumn, FVariantData(Place.Score));
		for (const FColumnMetaData& Column : ReadObject.ColumnMetadata)
		{
			Row.Columns.Add(Column.ColumnName, ScoreAs(Column.DataType, Place.Score));
		}
	}
}

void FOnlineAchievementsBeaconBox::WriteAchievements(const FUniqueNetId& PlayerId, FOnlineAchievementsWriteRef& WriteObject, const FOnAchievementsWrittenDelegate& Delegate)
{
	FBeaconBoxReport Report;
	for (const TPair<FString, FVariantData>& Item : WriteObject->Properties)
	{
		double Progress = 0;
		if (ReadNumber(Item.Value, Progress) && Progress >= FullProgress)
		{
			Report.Unlock.Add(Item.Key);
		}
	}
	const FOnlineAchievementsWriteRef Written = WriteObject;
	const auto Finish = [Weak = AsWeak(), Player = PlayerId.AsShared(), Unlocked = Report.Unlock, Written, Delegate](const FBeaconBoxResult& Result)
	{
		Written->WriteState = Result.IsOk() ? EOnlineAsyncTaskState::Done : EOnlineAsyncTaskState::Failed;
		const TSharedPtr<FOnlineAchievementsBeaconBox, ESPMode::ThreadSafe> Self = Weak.Pin();
		if (Result.IsOk() && Self.IsValid())
		{
			for (const FString& Name : Unlocked)
			{
				Self->TriggerOnAchievementUnlockedDelegates(*Player, Name);
			}
		}
		Delegate.ExecuteIfBound(*Player, Result.IsOk());
	};
	WriteObject->WriteState = EOnlineAsyncTaskState::InProgress;
	if (Report.Unlock.IsEmpty())
	{
		Finish(FBeaconBoxResult());
		return;
	}
	Send(*Identity, PlayerId, Report, Finish);
}

void FOnlineAchievementsBeaconBox::QueryAchievements(const FUniqueNetId& PlayerId, const FOnQueryAchievementsCompleteDelegate& Delegate)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(PlayerId))
	{
		Delegate.ExecuteIfBound(PlayerId, false);
		return;
	}
	BeaconBox->GetProgress(FBeaconBoxProgressRead::CreateSPLambda(this, [this, Player = PlayerId.AsShared(), Delegate](const FBeaconBoxResult& Result, const FBeaconBoxProgress& Progress)
	{
		if (Result.IsOk())
		{
			Read = Progress.Achievements;
			bRead = true;
		}
		Delegate.ExecuteIfBound(*Player, Result.IsOk());
	}));
}

void FOnlineAchievementsBeaconBox::QueryAchievementDescriptions(const FUniqueNetId& PlayerId, const FOnQueryAchievementsCompleteDelegate& Delegate)
{
	QueryAchievements(PlayerId, Delegate);
}

EOnlineCachedResult::Type FOnlineAchievementsBeaconBox::GetCachedAchievements(const FUniqueNetId& PlayerId, TArray<FOnlineAchievement>& OutAchievements)
{
	OutAchievements.Reset();
	if (!bRead || !Identity->IsMe(PlayerId))
	{
		return EOnlineCachedResult::NotFound;
	}
	for (const FBeaconBoxAchievement& Item : Read)
	{
		const double Share = Item.Goal > 0 ? FMath::Clamp(Item.Progress / Item.Goal * FullProgress, 0.0, FullProgress) : 0;
		FOnlineAchievement& Achievement = OutAchievements.AddDefaulted_GetRef();
		Achievement.Id = Item.ApiName;
		Achievement.Progress = Item.bUnlocked ? FullProgress : Share;
	}
	return EOnlineCachedResult::Success;
}

EOnlineCachedResult::Type FOnlineAchievementsBeaconBox::GetCachedAchievement(const FUniqueNetId& PlayerId, const FString& AchievementId, FOnlineAchievement& OutAchievement)
{
	TArray<FOnlineAchievement> All;
	GetCachedAchievements(PlayerId, All);
	const FOnlineAchievement* Found = All.FindByPredicate([&AchievementId](const FOnlineAchievement& Item) { return Item.Id == AchievementId; });
	if (Found == nullptr)
	{
		return EOnlineCachedResult::NotFound;
	}
	OutAchievement = *Found;
	return EOnlineCachedResult::Success;
}

EOnlineCachedResult::Type FOnlineAchievementsBeaconBox::GetCachedAchievementDescription(const FString& AchievementId, FOnlineAchievementDesc& OutAchievementDesc)
{
	const FBeaconBoxAchievement* Found = Read.FindByPredicate([&AchievementId](const FBeaconBoxAchievement& Item) { return Item.ApiName == AchievementId; });
	if (Found == nullptr)
	{
		return EOnlineCachedResult::NotFound;
	}
	OutAchievementDesc.Title = FText::FromString(Found->Name);
	OutAchievementDesc.LockedDesc = FText::FromString(Found->Description);
	OutAchievementDesc.UnlockedDesc = OutAchievementDesc.LockedDesc;
	OutAchievementDesc.bIsHidden = Found->bSecret;
	OutAchievementDesc.UnlockTime = Found->UnlockedAt;
	return EOnlineCachedResult::Success;
}

void FOnlineStatsBeaconBox::QueryStats(const FUniqueNetIdRef, const FUniqueNetIdRef StatsUser, const FOnlineStatsQueryUserStatsComplete& Delegate)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(*StatsUser))
	{
		Delegate.ExecuteIfBound(FOnlineError(FString(TEXT("A game reads its own player's stats only."))), nullptr);
		return;
	}
	BeaconBox->GetProgress(FBeaconBoxProgressRead::CreateSPLambda(this, [this, StatsUser, Delegate](const FBeaconBoxResult& Result, const FBeaconBoxProgress& Progress)
	{
		if (Result.IsOk())
		{
			TMap<FString, FOnlineStatValue> Values;
			for (const TPair<FString, double>& Stat : Progress.Stats)
			{
				Values.Add(Stat.Key, FOnlineStatValue(Stat.Value));
			}
			Mine = MakeShared<FOnlineStatsUserStats>(StatsUser, MoveTemp(Values));
		}
		Delegate.ExecuteIfBound(ErrorOf(Result), Result.IsOk() ? Mine : nullptr);
	}));
}

void FOnlineStatsBeaconBox::QueryStats(const FUniqueNetIdRef LocalUserId, const TArray<FUniqueNetIdRef>& StatUsers, const TArray<FString>& StatNames, const FOnlineStatsQueryUsersStatsComplete& Delegate)
{
	const FUniqueNetIdRef* Me = StatUsers.FindByPredicate([this](const FUniqueNetIdRef& User) { return Identity->IsMe(*User); });
	if (Me == nullptr)
	{
		Delegate.ExecuteIfBound(FOnlineError(FString(TEXT("A game reads its own player's stats only."))), {});
		return;
	}
	QueryStats(LocalUserId, *Me, FOnlineStatsQueryUserStatsComplete::CreateLambda([StatNames, Delegate](const FOnlineError& Error, const TSharedPtr<const FOnlineStatsUserStats>& Stats)
	{
		TArray<TSharedRef<const FOnlineStatsUserStats>> Users;
		if (Stats.IsValid())
		{
			const TSharedRef<FOnlineStatsUserStats> Asked = MakeShared<FOnlineStatsUserStats>(Stats->Account);
			for (const FString& Name : StatNames)
			{
				if (const FOnlineStatValue* Value = Stats->Stats.Find(Name))
				{
					Asked->Stats.Add(Name, *Value);
				}
			}
			Users.Add(Asked);
		}
		Delegate.ExecuteIfBound(Error, Users);
	}));
}

TSharedPtr<const FOnlineStatsUserStats> FOnlineStatsBeaconBox::GetStats(const FUniqueNetIdRef StatsUserId) const
{
	return Identity->IsMe(*StatsUserId) ? Mine : nullptr;
}

void FOnlineStatsBeaconBox::UpdateStats(const FUniqueNetIdRef, const TArray<FOnlineStatsUserUpdatedStats>& UpdatedUserStats, const FOnlineStatsUpdateStatsComplete& Delegate)
{
	struct FState
	{
		int32 Left = 0;
		FBeaconBoxResult Result;
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Left = UpdatedUserStats.Num();
	if (State->Left == 0)
	{
		Delegate.ExecuteIfBound(FOnlineError(true));
		return;
	}
	for (const FOnlineStatsUserUpdatedStats& User : UpdatedUserStats)
	{
		FBeaconBoxReport Report;
		for (const TPair<FString, FOnlineStatUpdate>& Stat : User.Stats)
		{
			double Value = 0;
			if (ReadNumber(Stat.Value.GetValue(), Value))
			{
				Report.Stats.Add(Stat.Key, Value);
			}
		}
		Send(*Identity, *User.Account, Report, [State, Delegate](const FBeaconBoxResult& Result)
		{
			State->Result = Result.IsOk() ? State->Result : Result;
			if (--State->Left == 0)
			{
				Delegate.ExecuteIfBound(ErrorOf(State->Result));
			}
		});
	}
}

bool FOnlineLeaderboardsBeaconBox::Read(EBeaconBoxLeaderboardRange Range, int32 First, int32 Last, const FOnlineLeaderboardReadRef& ReadObject, FKeep Keep)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr)
	{
		ReadObject->ReadState = EOnlineAsyncTaskState::Failed;
		TriggerOnLeaderboardReadCompleteDelegates(false);
		return false;
	}
	ReadObject->ReadState = EOnlineAsyncTaskState::InProgress;
	BeaconBox->GetLeaderboard(ReadObject->LeaderboardName, Range, First, FBeaconBoxPlacesRead::CreateSPLambda(this, [this, Range, First, Last, ReadObject, Keep](const FBeaconBoxResult& Result, const FBeaconBoxPlaces& Places)
	{
		for (const FBeaconBoxPlace& Place : Places.Places)
		{
			if (Keep(Place))
			{
				AddRow(*ReadObject, Place);
			}
		}
		if (Result.IsOk() && First < Last && (First + 1) * PlacesPerPage < Places.Total)
		{
			Read(Range, First + 1, Last, ReadObject, Keep);
			return;
		}
		ReadObject->ReadState = Result.IsOk() ? EOnlineAsyncTaskState::Done : EOnlineAsyncTaskState::Failed;
		TriggerOnLeaderboardReadCompleteDelegates(Result.IsOk());
	}));
	return true;
}

bool FOnlineLeaderboardsBeaconBox::ReadLeaderboards(const TArray<FUniqueNetIdRef>& Players, FOnlineLeaderboardReadRef& ReadObject)
{
	TSet<FString> Wanted;
	for (const FUniqueNetIdRef& Player : Players)
	{
		Wanted.Add(Player->ToString());
	}
	ReadObject->Rows.Reset();
	// All pages of the friends: few, and the answer ends them.
	return Read(EBeaconBoxLeaderboardRange::Friends, 0, MAX_int32, ReadObject, [Wanted](const FBeaconBoxPlace& Place) { return Wanted.Contains(Place.UserId); });
}

bool FOnlineLeaderboardsBeaconBox::ReadLeaderboardsForFriends(int32 LocalUserNum, FOnlineLeaderboardReadRef& ReadObject)
{
	ReadObject->Rows.Reset();
	return LocalUserNum == 0 && Read(EBeaconBoxLeaderboardRange::Friends, 0, MAX_int32, ReadObject, [](const FBeaconBoxPlace&) { return true; });
}

bool FOnlineLeaderboardsBeaconBox::ReadLeaderboardsAroundRank(int32 Rank, uint32 Range, FOnlineLeaderboardReadRef& ReadObject)
{
	// More than some pages would only meet the request limit.
	const int32 Around = static_cast<int32>(FMath::Min<uint32>(Range, 2 * PlacesPerPage));
	const int32 First = FMath::Max(1, Rank - Around);
	const int32 Last = FMath::Max(First, Rank + Around);
	ReadObject->Rows.Reset();
	return Read(EBeaconBoxLeaderboardRange::Top, (First - 1) / PlacesPerPage, (Last - 1) / PlacesPerPage, ReadObject,
		[First, Last](const FBeaconBoxPlace& Place) { return Place.Rank >= First && Place.Rank <= Last; });
}

bool FOnlineLeaderboardsBeaconBox::ReadLeaderboardsAroundUser(FUniqueNetIdRef Player, uint32 Range, FOnlineLeaderboardReadRef& ReadObject)
{
	ReadObject->Rows.Reset();
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (!Identity->IsMe(*Player) || BeaconBox == nullptr)
	{
		return false;
	}
	ReadObject->ReadState = EOnlineAsyncTaskState::InProgress;
	const int64 Around = Range;
	BeaconBox->GetLeaderboard(ReadObject->LeaderboardName, EBeaconBoxLeaderboardRange::AroundMe, 0, FBeaconBoxPlacesRead::CreateSPLambda(this, [this, Around, ReadObject](const FBeaconBoxResult& Result, const FBeaconBoxPlaces& Places)
	{
		for (const FBeaconBoxPlace& Place : Places.Places)
		{
			if (Places.Mine.Rank > 0 && FMath::Abs(static_cast<int64>(Place.Rank) - Places.Mine.Rank) <= Around)
			{
				AddRow(*ReadObject, Place);
			}
		}
		ReadObject->ReadState = Result.IsOk() ? EOnlineAsyncTaskState::Done : EOnlineAsyncTaskState::Failed;
		TriggerOnLeaderboardReadCompleteDelegates(Result.IsOk());
	}));
	return true;
}

bool FOnlineLeaderboardsBeaconBox::WriteLeaderboards(const FName&, const FUniqueNetId& Player, FOnlineLeaderboardWrite& WriteObject)
{
	const FVariantData* Rated = WriteObject.Properties.Find(WriteObject.RatedStat);
	double Score = 0;
	if (Rated == nullptr || !ReadNumber(*Rated, Score) || WriteObject.LeaderboardNames.IsEmpty())
	{
		return false;
	}
	int64 Whole = FMath::RoundToInt64(Score);
	if (Rated->GetType() == EOnlineKeyValuePairDataType::Int64)
	{
		// A double cannot hold every one of these.
		Rated->GetValue(Whole);
	}
	FBeaconBoxReport Report;
	for (const FString& Name : WriteObject.LeaderboardNames)
	{
		Report.Scores.Add(Name, Whole);
	}
	Send(*Identity, Player, Report, [](const FBeaconBoxResult& Result)
	{
		UE_CLOG_ONLINE_LEADERBOARD(!Result.IsOk(), Warning, TEXT("A score was not taken: %s"), *Result.Message);
	});
	return true;
}

bool FOnlineLeaderboardsBeaconBox::FlushLeaderboards(const FName& SessionName)
{
	TriggerOnLeaderboardFlushCompleteDelegates(SessionName, true);
	return true;
}
