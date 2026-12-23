// Copyright BeaconBox.

#pragma once

#include "CoreMinimal.h"
#include "BeaconBoxTypes.generated.h"

/** Why a request failed. */
UENUM(BlueprintType)
enum class EBeaconBoxError : uint8
{
	None,
	/** BeaconBox did not start the game: play on without its features. */
	NotLaunched,
	/** The BeaconBox client went away. */
	Disconnected,
	Timeout,
	Protocol,
	/** The client is too old for this request. */
	Unsupported,
	/** A value is missing, too long or malformed. */
	InvalidValue,
	NotSignedIn,
	/** BeaconBox cannot be reached over the network. */
	Offline,
	/** BeaconBox refused; the message says why. */
	Refused,
	NotFound,
	/** A file on this PC cannot be read or written. */
	Storage,
	/** The library is missing or of another version. */
	Library,
	/** The server cannot start; the message says why. */
	CannotStart,
	Unknown
};

/** How a request went. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	EBeaconBoxError Error = EBeaconBoxError::None;

	/** What went wrong, for logs. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Message;

	bool IsOk() const { return Error == EBeaconBoxError::None; }
};

/** Who plays. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxUser
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString UserId;

	/** Empty until the player chose one. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString GamerTag;

	/** Empty without a picture. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString AvatarUrl;
};

/** What a friend does now. */
UENUM(BlueprintType)
enum class EBeaconBoxFriendStatus : uint8
{
	Offline,
	Online,
	Away,
	InThisGame,
	InAnotherGame,
	Unknown
};

USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxFriend
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString UserId;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString GamerTag;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	EBeaconBoxFriendStatus Status = EBeaconBoxFriendStatus::Offline;

	/** This game's status text, while they play it. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString RichPresence;
};

UENUM(BlueprintType)
enum class EBeaconBoxServerSort : uint8
{
	/** Nearest first. */
	Ping,
	/** Fullest first. */
	Players,
	Name
};

/** Who runs a listed server. */
UENUM(BlueprintType)
enum class EBeaconBoxServerOperator : uint8
{
	/** In a query: either. */
	Any,
	/** The game's team, with a developer key: marked Official. */
	Official,
	/** A player, with a player key: marked Community. */
	Community
};

/** Filters and order of a server list. An empty text matches everything. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxServerQuery
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Region;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Mode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Map;

	/** Part of the server's name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	TArray<FString> Tags;

	/** One of the tags is enough. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bAnyTag = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bNotFull = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bNotEmpty = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bNoPassword = false;

	/** Only official or only community servers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	EBeaconBoxServerOperator Operator = EBeaconBoxServerOperator::Any;

	/** That of the installed build when empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString NetVersion;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	EBeaconBoxServerSort Sort = EBeaconBoxServerSort::Ping;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bFriendsFirst = false;

	/** From 0, 50 servers each. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	int32 Page = 0;

	/** Measures the pings again instead of using a list some seconds old. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bRefresh = false;
};

/** A server in the list. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxServerEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString ServerId;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Region;

	/** Host name or IP address, without the port. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Address;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 GamePort = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Map;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Mode;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TArray<FString> Tags;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 Players = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 MaxPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bPasswordProtected = false;

	/** Milliseconds, or -1 when the server does not answer. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 Ping = -1;

	/** Friends who play there. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 Friends = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bFavorite = false;

	/** Official or Community: show it once some servers are run by players. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	EBeaconBoxServerOperator Operator = EBeaconBoxServerOperator::Official;

	/** Address and port, as JoinServer takes them. */
	FString Connect() const;
};

/** The player chose a server or a friend to join in BeaconBox. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxJoinRequest
{
	GENERATED_BODY()

	/** Address and port, as JoinServer takes them. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Connect;

	/** May be empty. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString ServerId;

	/**
	 * Set instead of Connect when the player joins a friend's lobby or
	 * accepted an invitation to one: hand it to JoinLobby.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString LobbyId;
};

/** What a player did, by the names from the Publishing Studio. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxReport
{
	GENERATED_BODY()

	/** New values, or what to add to a stat that counts up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	TMap<FString, double> Stats;

	/** Achievements to unlock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	TArray<FString> Unlock;

	/** Scores, by leaderboard. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	TMap<FString, int64> Scores;
};

/** What came of a report. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxReported
{
	GENERATED_BODY()

	/** BeaconBox is out of reach and gets the report later. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bQueued = false;

	/** Achievements this report unlocked, also through a stat. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TArray<FString> Unlocked;

	/** The stats it wrote, with their values now. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TMap<FString, double> Stats;

	/** What was not taken, with the reason. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TMap<FString, FString> Refused;
};

USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxAchievement
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString ApiName;

	/** Empty while it is a secret. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Description;

	/** Hidden and still locked. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bSecret = false;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bUnlocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FDateTime UnlockedAt = FDateTime(0);

	/** Towards Goal; both are 0 without a goal. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	double Progress = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	double Goal = 0;

	/** Share of the game's players who have it, 0 to 100. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	double GlobalPercent = 0;
};

UENUM(BlueprintType)
enum class EBeaconBoxScoreFormat : uint8
{
	Number,
	Milliseconds,
	Seconds
};

USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxLeaderboard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString ApiName;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	EBeaconBoxScoreFormat Format = EBeaconBoxScoreFormat::Number;
};

/** What the player reached in this game. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TArray<FBeaconBoxAchievement> Achievements;

	/** Values, by API name. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TMap<FString, double> Stats;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TArray<FBeaconBoxLeaderboard> Leaderboards;
};

UENUM(BlueprintType)
enum class EBeaconBoxLeaderboardRange : uint8
{
	Top,
	/** The page with the player in its middle. */
	AroundMe,
	/** The player and their friends. */
	Friends
};

USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxPlace
{
	GENERATED_BODY()

	/** From 1; equal scores share it. 0 means: no place. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 Rank = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString UserId;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString GamerTag;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int64 Score = 0;
};

/** Part of a leaderboard. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxPlaces
{
	GENERATED_BODY()

	/** Best first. Players who hide their games are left out. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TArray<FBeaconBoxPlace> Places;

	/** Places on all pages. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 Total = 0;

	/** The player's own place; its rank is 0 without one. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FBeaconBoxPlace Mine;
};

USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxCloudFile
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString Path;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int64 Size = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FDateTime ModifiedAt = FDateTime(0);
};

/** What the server list shows about a dedicated server. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxServerInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Name;

	/** The region's slug, such as eu-north. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Region;

	/** 0: ABeaconBoxGameMode takes the port Unreal listens on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	int32 GamePort = 0;

	/** UDP, answers pings. 0: ABeaconBoxGameMode takes the port after GamePort. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	int32 QueryPort = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Map;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Mode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	int32 MaxPlayers = 8;

	/** Must be that of the players' build. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString NetVersion = TEXT("1");

	/** Where players connect; BeaconBox sees the address itself when empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Address;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	TArray<FString> Tags;

	/** Players must know it. It stays on the server. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	FString Password;
};

/** A player whose ticket BeaconBox issued. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxPlayer
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString UserId;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString GamerTag;
};

/** Who may join a lobby. */
UENUM(BlueprintType)
enum class EBeaconBoxLobbyPrivacy : uint8
{
	/** The owner's friends, and those they invite. */
	Friends,
	/** Only those the members invite. */
	Invited,
	/** Anyone, also through ListLobbies. */
	Public,
};

/** Why the player is no longer in a lobby. */
UENUM(BlueprintType)
enum class EBeaconBoxLobbyLeftReason : uint8
{
	/** They left, or joined another lobby. */
	Left,
	/** The owner removed them. */
	Kicked,
	/** Nothing happened in the lobby for too long. */
	Idle,
	/** They went offline, or their game ended. */
	Gone,
};

/** A player in a lobby. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxLobbyMember
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString UserId;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString GamerTag;

	/** The member's own values, such as a team or ready. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TMap<FString, FString> Values;
};

/** Players who gather before a match, and the settings of that match. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxLobby
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString LobbyId;

	/** The member who changes the settings and starts the match. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	FString OwnerId;

	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	EBeaconBoxLobbyPrivacy Privacy = EBeaconBoxLobbyPrivacy::Friends;

	/** The owner included. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	int32 MaxMembers = 0;

	/** The game's own, such as mode and map. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TMap<FString, FString> Settings;

	/** In the order they joined; the owner first. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	TArray<FBeaconBoxLobbyMember> Members;

	/** A match is running. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bInMatch = false;

	/** Players may still join while it runs. */
	UPROPERTY(BlueprintReadOnly, Category = "BeaconBox")
	bool bJoinableInMatch = false;

	/** Null when UserId is not a member. */
	const FBeaconBoxLobbyMember* FindMember(const FString& UserId) const
	{
		return Members.FindByPredicate([&UserId](const FBeaconBoxLobbyMember& Member) { return Member.UserId == UserId; });
	}
};

/** Which public lobbies ListLobbies finds. */
USTRUCT(BlueprintType)
struct BEACONBOX_API FBeaconBoxLobbySearch
{
	GENERATED_BODY()

	/** Settings a lobby must have, with these values. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	TMap<FString, FString> Settings;

	/** Only lobbies with a free place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	bool bWithSpace = true;

	/** From 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeaconBox")
	int32 Page = 0;
};
