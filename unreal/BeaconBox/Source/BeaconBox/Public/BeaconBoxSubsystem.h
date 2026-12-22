// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBoxTypes.h"
#include "Subsystems/EngineSubsystem.h"
#include "BeaconBoxSubsystem.generated.h"

class APlayerController;
struct FBeaconBoxAnswer;

DECLARE_DELEGATE_OneParam(FBeaconBoxDone, const FBeaconBoxResult&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxUserRead, const FBeaconBoxResult&, const FBeaconBoxUser&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxFriendsRead, const FBeaconBoxResult&, const TArray<FBeaconBoxFriend>&);
DECLARE_DELEGATE_ThreeParams(FBeaconBoxServersRead, const FBeaconBoxResult&, const TArray<FBeaconBoxServerEntry>&, int32 /*Total*/);
DECLARE_DELEGATE_TwoParams(FBeaconBoxTicketReady, const FBeaconBoxResult&, const FString& /*Ticket*/);
DECLARE_DELEGATE_TwoParams(FBeaconBoxTicketVerified, const FBeaconBoxResult&, const FBeaconBoxPlayer&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxReportDone, const FBeaconBoxResult&, const FBeaconBoxReported&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxProgressRead, const FBeaconBoxResult&, const FBeaconBoxProgress&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxPlacesRead, const FBeaconBoxResult&, const FBeaconBoxPlaces&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxCloudRead, const FBeaconBoxResult&, const TArray<uint8>&);
DECLARE_DELEGATE_TwoParams(FBeaconBoxCloudListed, const FBeaconBoxResult&, const TArray<FBeaconBoxCloudFile>&);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBeaconBoxJoinRequested, const FBeaconBoxJoinRequest&, Request);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBeaconBoxDisconnected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBeaconBoxHostUnreachable);

/**
 * BeaconBox for the player's game: who plays, friends, servers, achievements,
 * leaderboards and cloud saves.
 *
 * Every request takes a delegate that is called once, on the game thread,
 * always after the request returned. Without BeaconBox the requests fail with
 * NotLaunched, and the game plays on.
 */
UCLASS()
class BEACONBOX_API UBeaconBoxSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** Null only while the engine starts or ends. */
	static UBeaconBoxSubsystem* Get();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Whether BeaconBox started the game and is still there. */
	UFUNCTION(BlueprintPure, Category = "BeaconBox")
	bool IsAvailable() const { return bStarted && !bDisconnected; }

	/** Who plays. */
	void GetUser(FBeaconBoxUserRead Done);

	/** Shows friends one line of at most 64 characters, such as "Harbor, round 2". */
	void SetRichPresence(const FString& Status, FBeaconBoxDone Done = {});
	void ClearRichPresence(FBeaconBoxDone Done = {});

	/**
	 * Gives friends the Join button. Call it again when the number of players
	 * changes. Connect is the address and port of the server. bInMatch: a
	 * match is running that nobody can join now; friends see Join greyed out.
	 */
	void SetJoinable(const FString& Connect, int32 SlotsUsed, int32 SlotsMax, bool bPassword, bool bInMatch = false, FBeaconBoxDone Done = {});
	void ClearJoinable(FBeaconBoxDone Done = {});

	/**
	 * The player hosts the game on this computer, a listen server, and friends
	 * may join it. BeaconBox gives them the address it sees the player at; the
	 * ports must be open to the internet. Call it again when the number of
	 * players changes. Needs the game's setting "Players can host in the game".
	 * UBeaconBoxServer::StartListen calls it.
	 */
	void HostGame(int32 GamePort, int32 QueryPort, int32 SlotsUsed, int32 SlotsMax, bool bPassword, bool bInMatch, FBeaconBoxDone Done = {});
	void StopHosting(FBeaconBoxDone Done = {}) { ClearJoinable(MoveTemp(Done)); }

	/** Checks the ticket of a player who joins the game this player hosts. */
	void VerifyTicket(const FString& Ticket, FBeaconBoxTicketVerified Done);

	/** The game's ID, once BeaconBox connected; empty before. */
	const FString& GetGameId() const { return ConnectedGameId; }

	/** Who plays, once BeaconBox connected; empty before. */
	const FString& GetUserId() const { return ConnectedUserId; }

	void ListFriends(FBeaconBoxFriendsRead Done);
	void InviteFriend(const FString& UserId, FBeaconBoxDone Done = {});

	void ListServers(const FBeaconBoxServerQuery& Query, FBeaconBoxServersRead Done);

	/**
	 * Joins a server: gets a ticket and travels there. A server with
	 * ABeaconBoxGameMode checks the ticket. Done is called before the travel,
	 * or with the reason why there is none. While BeaconBox is offline it
	 * joins without a ticket, which only a server on the local network that
	 * allows unverified LAN play accepts.
	 */
	void JoinServer(APlayerController* Player, const FString& Connect, const FString& ServerId, const FString& Password, FBeaconBoxDone Done = {});

	/** A ticket that proves who plays, for games that join in their own way. */
	void GetTicket(const FString& ServerId, FBeaconBoxTicketReady Done);

	/** Where to travel with a ticket; ABeaconBoxGameMode reads it. */
	static FString TravelUrl(const FString& Connect, const FString& Ticket, const FString& Password);

	void UnlockAchievement(const FString& ApiName, FBeaconBoxReportDone Done = {});
	void ReportStat(const FString& ApiName, double Value, FBeaconBoxReportDone Done = {});
	void SubmitScore(const FString& Leaderboard, int64 Score, FBeaconBoxReportDone Done = {});
	/** Several things at once; better than many single calls. */
	void ReportProgress(const FBeaconBoxReport& Report, FBeaconBoxReportDone Done = {});
	void GetProgress(FBeaconBoxProgressRead Done);
	/** 50 places a page, from page 0. */
	void GetLeaderboard(const FString& Leaderboard, EBeaconBoxLeaderboardRange Range, int32 Page, FBeaconBoxPlacesRead Done);

	/** Paths are relative, with / between folders, such as slots/1.sav. */
	void CloudWrite(const FString& Path, const TArray<uint8>& Data, FBeaconBoxDone Done = {});
	/** Fails with NotFound when there is no such file. */
	void CloudRead(const FString& Path, FBeaconBoxCloudRead Done);
	void CloudDelete(const FString& Path, FBeaconBoxDone Done = {});
	void CloudList(FBeaconBoxCloudListed Done);

	/** The player chose a server or friend in BeaconBox. Hand it to JoinServer. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox")
	FBeaconBoxJoinRequested OnJoinRequested;

	/**
	 * The join that came before anyone listened to OnJoinRequested, for
	 * example because it started the game. Ask once when your menu opens.
	 */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox")
	bool TakeJoinRequest(FBeaconBoxJoinRequest& Request);

	/**
	 * A friend could not reach the game this player hosts: its ports are
	 * likely closed. Tell the player which UDP ports to forward.
	 */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox")
	FBeaconBoxHostUnreachable OnHostUnreachable;

	/** BeaconBox accepted the game: GetGameId and GetUserId are known. */
	FSimpleMulticastDelegate OnConnected;

	/** The BeaconBox client is gone. Cloud saves still work. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox")
	FBeaconBoxDisconnected OnDisconnected;

private:
	using FAnswered = TFunction<void(const FBeaconBoxAnswer&)>;

	/** Keeps what to do with the answer to Request; 0 is a failed call. */
	void Expect(uint32 Request, FAnswered Answered);
	void ExpectDone(uint32 Request, const FBeaconBoxDone& Done);
	void ExpectReport(uint32 Request, const FBeaconBoxReportDone& Done);
	void OnAnswer(const FBeaconBoxAnswer& Answer);
	/** JoinServer without a ticket, while BeaconBox is offline. */
	void JoinOffline(TWeakObjectPtr<APlayerController> Weak, const FString& Connect, const FString& Password, const FBeaconBoxResult& Offline, FBeaconBoxDone Done);

	/** Why the library did not start. */
	FBeaconBoxResult StartResult;
	bool bStarted = false;
	bool bDisconnected = false;
	TMap<uint32, FAnswered> Waiting;
	TOptional<FBeaconBoxJoinRequest> EarlyJoin;
	FString ConnectedGameId;
	FString ConnectedUserId;
};
