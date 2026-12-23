// Copyright BeaconBox.

#include "BeaconBoxJson.h"

#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	using FWriter = TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>;

	/** A number, or Default when it is absent or null. */
	template <typename T>
	T Number(const FJsonObject& Json, const TCHAR* Name, T Default = 0)
	{
		const TSharedPtr<FJsonValue> Value = Json.TryGetField(Name);
		T Read = Default;
		return Value.IsValid() && Value->TryGetNumber(Read) ? Read : Default;
	}

	bool Flag(const FJsonObject& Json, const TCHAR* Name)
	{
		bool bRead = false;
		return Json.TryGetBoolField(Name, bRead) && bRead;
	}

	TArray<FString> Texts(const FJsonObject& Json, const TCHAR* Name)
	{
		TArray<FString> Read;
		Json.TryGetStringArrayField(Name, Read);
		return Read;
	}

	/** Calls Read with every object of a list. */
	template <typename F>
	void Each(const FJsonObject& Json, const TCHAR* Name, F Read)
	{
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (!Json.TryGetArrayField(Name, Items))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Item : *Items)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (Item->TryGetObject(Object))
			{
				Read(**Object);
			}
		}
	}

	EBeaconBoxFriendStatus FriendStatus(const FString& Name)
	{
		if (Name == TEXT("offline")) return EBeaconBoxFriendStatus::Offline;
		if (Name == TEXT("online")) return EBeaconBoxFriendStatus::Online;
		if (Name == TEXT("away")) return EBeaconBoxFriendStatus::Away;
		if (Name == TEXT("in_this_game")) return EBeaconBoxFriendStatus::InThisGame;
		if (Name == TEXT("in_another_game")) return EBeaconBoxFriendStatus::InAnotherGame;
		return EBeaconBoxFriendStatus::Unknown;
	}

	EBeaconBoxScoreFormat ScoreFormat(const FString& Name)
	{
		if (Name == TEXT("milliseconds")) return EBeaconBoxScoreFormat::Milliseconds;
		if (Name == TEXT("seconds")) return EBeaconBoxScoreFormat::Seconds;
		return EBeaconBoxScoreFormat::Number;
	}

	FBeaconBoxPlace ReadPlace(const FJsonObject& Json)
	{
		FBeaconBoxPlace Place;
		Place.Rank = Number<int32>(Json, TEXT("rank"));
		Place.UserId = BeaconBoxJson::Text(Json, TEXT("user_id"));
		Place.GamerTag = BeaconBoxJson::Text(Json, TEXT("gamer_tag"));
		Place.Score = Number<int64>(Json, TEXT("score"));
		return Place;
	}

	/** Writes one object. */
	FString WriteObject(TFunctionRef<void(FWriter&)> Fields)
	{
		FString Written;
		const TSharedRef<FWriter> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Written);
		Writer->WriteObjectStart();
		Fields(*Writer);
		Writer->WriteObjectEnd();
		Writer->Close();
		return Written;
	}

	void WriteIfSet(FWriter& Writer, const TCHAR* Name, const FString& Value)
	{
		if (!Value.IsEmpty())
		{
			Writer.WriteValue(Name, Value);
		}
	}

	void WriteValues(FWriter& Writer, const TCHAR* Name, const TMap<FString, FString>& Values)
	{
		Writer.WriteObjectStart(Name);
		for (const TPair<FString, FString>& Value : Values)
		{
			Writer.WriteValue(Value.Key, Value.Value);
		}
		Writer.WriteObjectEnd();
	}

	EBeaconBoxLobbyPrivacy Privacy(const FString& Name)
	{
		if (Name == TEXT("public")) return EBeaconBoxLobbyPrivacy::Public;
		if (Name == TEXT("invited")) return EBeaconBoxLobbyPrivacy::Invited;
		return EBeaconBoxLobbyPrivacy::Friends;
	}

	const TCHAR* SortName(EBeaconBoxServerSort Sort)
	{
		switch (Sort)
		{
		case EBeaconBoxServerSort::Players: return TEXT("players");
		case EBeaconBoxServerSort::Name: return TEXT("name");
		default: return TEXT("ping");
		}
	}
}

TSharedRef<FJsonObject> BeaconBoxJson::Parse(const FString& Text)
{
	TSharedPtr<FJsonObject> Json;
	// Numbers as text: a double cannot hold every 64-bit score.
	const bool bRead = FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json, FJsonSerializer::EFlags::StoreNumbersAsStrings);
	return bRead && Json.IsValid() ? Json.ToSharedRef() : MakeShared<FJsonObject>();
}

FString BeaconBoxJson::Text(const FJsonObject& Json, const TCHAR* Name)
{
	FString Read;
	return Json.TryGetStringField(Name, Read) ? Read : FString();
}

FBeaconBoxUser BeaconBoxJson::ReadUser(const FJsonObject& Json)
{
	return { Text(Json, TEXT("user_id")), Text(Json, TEXT("gamer_tag")), Text(Json, TEXT("avatar_url")) };
}

TArray<FBeaconBoxFriend> BeaconBoxJson::ReadFriends(const FJsonObject& Json)
{
	TArray<FBeaconBoxFriend> Friends;
	Each(Json, TEXT("friends"), [&Friends](const FJsonObject& Item)
	{
		Friends.Add({ Text(Item, TEXT("user_id")), Text(Item, TEXT("gamer_tag")),
			FriendStatus(Text(Item, TEXT("status"))), Text(Item, TEXT("rich")) });
	});
	return Friends;
}

TArray<FBeaconBoxServerEntry> BeaconBoxJson::ReadServers(const FJsonObject& Json, int32& Total)
{
	TArray<FBeaconBoxServerEntry> Servers;
	Each(Json, TEXT("servers"), [&Servers](const FJsonObject& Item)
	{
		FBeaconBoxServerEntry& Server = Servers.AddDefaulted_GetRef();
		Server.ServerId = Text(Item, TEXT("server_id"));
		Server.Name = Text(Item, TEXT("name"));
		Server.Region = Text(Item, TEXT("region"));
		Server.Address = Text(Item, TEXT("address"));
		Server.GamePort = Number<int32>(Item, TEXT("game_port"));
		Server.Map = Text(Item, TEXT("map"));
		Server.Mode = Text(Item, TEXT("mode"));
		Server.Tags = Texts(Item, TEXT("tags"));
		Server.Players = Number<int32>(Item, TEXT("players"));
		Server.MaxPlayers = Number<int32>(Item, TEXT("max_players"));
		Server.bPasswordProtected = Flag(Item, TEXT("password_protected"));
		Server.Ping = Number<int32>(Item, TEXT("ping_ms"), -1);
		Server.Friends = Number<int32>(Item, TEXT("friends"));
		Server.bFavorite = Flag(Item, TEXT("favorite"));
		Server.Operator = Text(Item, TEXT("operator")) == TEXT("community")
			? EBeaconBoxServerOperator::Community
			: EBeaconBoxServerOperator::Official;
	});
	Total = Number<int32>(Json, TEXT("total"));
	return Servers;
}

FBeaconBoxReported BeaconBoxJson::ReadReported(const FJsonObject& Json)
{
	FBeaconBoxReported Reported;
	Reported.bQueued = Flag(Json, TEXT("queued"));
	Reported.Unlocked = Texts(Json, TEXT("unlocked"));
	Each(Json, TEXT("stats"), [&Reported](const FJsonObject& Item)
	{
		Reported.Stats.Add(Text(Item, TEXT("stat")), Number<double>(Item, TEXT("value")));
	});
	Each(Json, TEXT("refused"), [&Reported](const FJsonObject& Item)
	{
		Reported.Refused.Add(Text(Item, TEXT("api_name")), Text(Item, TEXT("reason")));
	});
	return Reported;
}

FBeaconBoxProgress BeaconBoxJson::ReadProgress(const FJsonObject& Json)
{
	FBeaconBoxProgress Progress;
	Each(Json, TEXT("achievements"), [&Progress](const FJsonObject& Item)
	{
		FBeaconBoxAchievement& Achievement = Progress.Achievements.AddDefaulted_GetRef();
		Achievement.ApiName = Text(Item, TEXT("api_name"));
		Achievement.Name = Text(Item, TEXT("name"));
		Achievement.Description = Text(Item, TEXT("description"));
		Achievement.bSecret = Flag(Item, TEXT("secret"));
		const FString UnlockedAt = Text(Item, TEXT("unlocked_at"));
		Achievement.bUnlocked = !UnlockedAt.IsEmpty();
		FDateTime::ParseIso8601(*UnlockedAt, Achievement.UnlockedAt);
		Achievement.Progress = Number<double>(Item, TEXT("progress"));
		Achievement.Goal = Number<double>(Item, TEXT("goal"));
		Achievement.GlobalPercent = Number<double>(Item, TEXT("global_percent"));
	});
	Each(Json, TEXT("stats"), [&Progress](const FJsonObject& Item)
	{
		Progress.Stats.Add(Text(Item, TEXT("api_name")), Number<double>(Item, TEXT("value")));
	});
	Each(Json, TEXT("leaderboards"), [&Progress](const FJsonObject& Item)
	{
		Progress.Leaderboards.Add({ Text(Item, TEXT("api_name")), Text(Item, TEXT("name")), ScoreFormat(Text(Item, TEXT("format"))) });
	});
	return Progress;
}

FBeaconBoxPlaces BeaconBoxJson::ReadPlaces(const FJsonObject& Json)
{
	FBeaconBoxPlaces Places;
	Each(Json, TEXT("places"), [&Places](const FJsonObject& Item) { Places.Places.Add(ReadPlace(Item)); });
	Places.Total = Number<int32>(Json, TEXT("total"));
	const TSharedPtr<FJsonObject>* Mine = nullptr;
	if (Json.TryGetObjectField(TEXT("mine"), Mine))
	{
		Places.Mine = ReadPlace(**Mine);
	}
	return Places;
}

TArray<FBeaconBoxCloudFile> BeaconBoxJson::ReadFiles(const FJsonObject& Json)
{
	TArray<FBeaconBoxCloudFile> Files;
	Each(Json, TEXT("files"), [&Files](const FJsonObject& Item)
	{
		Files.Add({ Text(Item, TEXT("path")), Number<int64>(Item, TEXT("size")),
			FDateTime::FromUnixTimestamp(Number<int64>(Item, TEXT("modified_at"))) });
	});
	return Files;
}

FString BeaconBoxJson::Write(const FBeaconBoxServerQuery& Query)
{
	return WriteObject([&Query](FWriter& Writer)
	{
		WriteIfSet(Writer, TEXT("region"), Query.Region);
		WriteIfSet(Writer, TEXT("mode"), Query.Mode);
		WriteIfSet(Writer, TEXT("map"), Query.Map);
		WriteIfSet(Writer, TEXT("name"), Query.Name);
		WriteIfSet(Writer, TEXT("net_version"), Query.NetVersion);
		Writer.WriteValue(TEXT("tags"), Query.Tags);
		Writer.WriteValue(TEXT("tag_match"), Query.bAnyTag ? TEXT("any") : TEXT("all"));
		Writer.WriteValue(TEXT("not_full"), Query.bNotFull);
		Writer.WriteValue(TEXT("not_empty"), Query.bNotEmpty);
		Writer.WriteValue(TEXT("no_password"), Query.bNoPassword);
		if (Query.Operator != EBeaconBoxServerOperator::Any)
		{
			Writer.WriteValue(TEXT("operator"),
				Query.Operator == EBeaconBoxServerOperator::Community ? TEXT("community") : TEXT("official"));
		}
		Writer.WriteValue(TEXT("sort"), SortName(Query.Sort));
		Writer.WriteValue(TEXT("friends_first"), Query.bFriendsFirst);
		Writer.WriteValue(TEXT("page"), FMath::Max(0, Query.Page));
		Writer.WriteValue(TEXT("refresh"), Query.bRefresh);
	});
}

FString BeaconBoxJson::Write(const FBeaconBoxReport& Report)
{
	return WriteObject([&Report](FWriter& Writer)
	{
		Writer.WriteArrayStart(TEXT("stats"));
		for (const TPair<FString, double>& Stat : Report.Stats)
		{
			Writer.WriteObjectStart();
			Writer.WriteValue(TEXT("stat"), Stat.Key);
			Writer.WriteValue(TEXT("value"), Stat.Value);
			Writer.WriteObjectEnd();
		}
		Writer.WriteArrayEnd();
		Writer.WriteValue(TEXT("unlock"), Report.Unlock);
		Writer.WriteArrayStart(TEXT("scores"));
		for (const TPair<FString, int64>& Score : Report.Scores)
		{
			Writer.WriteObjectStart();
			Writer.WriteValue(TEXT("leaderboard"), Score.Key);
			Writer.WriteValue(TEXT("score"), Score.Value);
			Writer.WriteObjectEnd();
		}
		Writer.WriteArrayEnd();
	});
}

FString BeaconBoxJson::Write(const FBeaconBoxServerInfo& Info, bool bNew)
{
	return WriteObject([&Info, bNew](FWriter& Writer)
	{
		Writer.WriteValue(TEXT("name"), Info.Name);
		Writer.WriteValue(TEXT("map"), Info.Map);
		Writer.WriteValue(TEXT("mode"), Info.Mode);
		Writer.WriteValue(TEXT("tags"), Info.Tags);
		Writer.WriteValue(TEXT("max_players"), Info.MaxPlayers);
		Writer.WriteValue(TEXT("password_protected"), !Info.Password.IsEmpty());
		if (bNew)
		{
			Writer.WriteValue(TEXT("region"), Info.Region);
			Writer.WriteValue(TEXT("game_port"), Info.GamePort);
			Writer.WriteValue(TEXT("query_port"), Info.QueryPort);
			Writer.WriteValue(TEXT("net_version"), Info.NetVersion);
			WriteIfSet(Writer, TEXT("address"), Info.Address);
		}
	});
}

TMap<FString, FString> BeaconBoxJson::ReadValues(const FJsonObject& Json, const TCHAR* Name)
{
	TMap<FString, FString> Values;
	const TSharedPtr<FJsonObject>* Object = nullptr;
	if (Json.TryGetObjectField(Name, Object))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Field : (*Object)->Values)
		{
			FString Value;
			if (Field.Value.IsValid() && Field.Value->TryGetString(Value))
			{
				Values.Add(Field.Key, Value);
			}
		}
	}
	return Values;
}

FBeaconBoxLobbyMember BeaconBoxJson::ReadLobbyMember(const FJsonObject& Json)
{
	return { Text(Json, TEXT("user_id")), Text(Json, TEXT("gamer_tag")), ReadValues(Json, TEXT("values")) };
}

FBeaconBoxLobby BeaconBoxJson::ReadLobby(const FJsonObject& Json)
{
	FBeaconBoxLobby Lobby;
	Lobby.LobbyId = Text(Json, TEXT("lobby_id"));
	Lobby.OwnerId = Text(Json, TEXT("owner_id"));
	Lobby.Privacy = Privacy(Text(Json, TEXT("privacy")));
	Lobby.MaxMembers = Number<int32>(Json, TEXT("max_members"));
	Lobby.Settings = ReadValues(Json, TEXT("settings"));
	Each(Json, TEXT("members"), [&Lobby](const FJsonObject& Item) { Lobby.Members.Add(ReadLobbyMember(Item)); });
	Lobby.bInMatch = Flag(Json, TEXT("in_match"));
	Lobby.bJoinableInMatch = Flag(Json, TEXT("joinable_in_match"));
	return Lobby;
}

TArray<FBeaconBoxLobby> BeaconBoxJson::ReadLobbies(const FJsonObject& Json, int32& Total)
{
	TArray<FBeaconBoxLobby> Lobbies;
	Each(Json, TEXT("lobbies"), [&Lobbies](const FJsonObject& Item) { Lobbies.Add(ReadLobby(Item)); });
	Total = Number<int32>(Json, TEXT("total"));
	return Lobbies;
}

EBeaconBoxLobbyLeftReason BeaconBoxJson::LeftReason(const FString& Name)
{
	if (Name == TEXT("kicked")) return EBeaconBoxLobbyLeftReason::Kicked;
	if (Name == TEXT("idle")) return EBeaconBoxLobbyLeftReason::Idle;
	if (Name == TEXT("gone")) return EBeaconBoxLobbyLeftReason::Gone;
	return EBeaconBoxLobbyLeftReason::Left;
}

const TCHAR* BeaconBoxJson::PrivacyName(EBeaconBoxLobbyPrivacy Privacy)
{
	switch (Privacy)
	{
	case EBeaconBoxLobbyPrivacy::Public: return TEXT("public");
	case EBeaconBoxLobbyPrivacy::Invited: return TEXT("invited");
	default: return TEXT("friends");
	}
}

FString BeaconBoxJson::Write(const FBeaconBoxLobbySearch& Search)
{
	return WriteObject([&Search](FWriter& Writer)
	{
		WriteValues(Writer, TEXT("settings"), Search.Settings);
		Writer.WriteValue(TEXT("with_space"), Search.bWithSpace);
		Writer.WriteValue(TEXT("page"), FMath::Max(0, Search.Page));
	});
}

FString BeaconBoxJson::Write(const TMap<FString, FString>& Values)
{
	return WriteObject([&Values](FWriter& Writer)
	{
		for (const TPair<FString, FString>& Value : Values)
		{
			Writer.WriteValue(Value.Key, Value.Value);
		}
	});
}

FString BeaconBoxJson::WriteNewLobby(int32 MaxMembers, EBeaconBoxLobbyPrivacy Privacy, const TMap<FString, FString>& Settings)
{
	return WriteObject([&](FWriter& Writer)
	{
		Writer.WriteValue(TEXT("max_members"), FMath::Max(0, MaxMembers));
		Writer.WriteValue(TEXT("privacy"), PrivacyName(Privacy));
		WriteValues(Writer, TEXT("settings"), Settings);
	});
}

FString BeaconBoxJson::WriteLobbySettings(const TMap<FString, FString>& Settings, TOptional<EBeaconBoxLobbyPrivacy> Privacy, int32 MaxMembers)
{
	return WriteObject([&](FWriter& Writer)
	{
		WriteValues(Writer, TEXT("settings"), Settings);
		if (Privacy.IsSet())
		{
			Writer.WriteValue(TEXT("privacy"), PrivacyName(Privacy.GetValue()));
		}
		if (MaxMembers > 0)
		{
			Writer.WriteValue(TEXT("max_members"), MaxMembers);
		}
	});
}

FString BeaconBoxJson::WriteServerMatch(const FString& Connect, const FString& ServerId, bool bJoinableInMatch)
{
	return WriteObject([&](FWriter& Writer)
	{
		Writer.WriteObjectStart(TEXT("server"));
		Writer.WriteValue(TEXT("kind"), TEXT("server"));
		Writer.WriteValue(TEXT("connect"), Connect);
		WriteIfSet(Writer, TEXT("server_id"), ServerId);
		Writer.WriteObjectEnd();
		Writer.WriteValue(TEXT("joinable_in_match"), bJoinableInMatch);
	});
}

FString BeaconBoxJson::WriteHostMatch(int32 GamePort, int32 QueryPort, bool bJoinableInMatch)
{
	return WriteObject([&](FWriter& Writer)
	{
		Writer.WriteObjectStart(TEXT("server"));
		Writer.WriteValue(TEXT("kind"), TEXT("host"));
		Writer.WriteValue(TEXT("port"), FMath::Clamp(GamePort, 0, MAX_uint16));
		Writer.WriteValue(TEXT("query_port"), FMath::Clamp(QueryPort, 0, MAX_uint16));
		Writer.WriteObjectEnd();
		Writer.WriteValue(TEXT("joinable_in_match"), bJoinableInMatch);
	});
}
