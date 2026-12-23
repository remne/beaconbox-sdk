// Copyright BeaconBox.

#pragma once

#include "BeaconBoxTypes.h"
#include "Containers/Ticker.h"
#include "Subsystems/EngineSubsystem.h"
#include "BeaconBoxServer.generated.h"

class AController;
struct FBeaconBoxAnswer;

/** An empty text lets the player in; otherwise it says why not. */
DECLARE_DELEGATE_OneParam(FBeaconBoxLoginChecked, const FString& /*Refusal*/);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBeaconBoxServerRegistered, const FString&, ServerId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBeaconBoxServerReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBeaconBoxServerProblem, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FBeaconBoxPlayerReported, const FString&, UserId, const FBeaconBoxResult&, Result, const FBeaconBoxReported&, Reported);

/** How a server runs. */
UENUM(BlueprintType)
enum class EBeaconBoxServerKind : uint8
{
	/** Not running. */
	None,
	/** In the server list, with a key. */
	Listed,
	/** A dedicated server outside the list, without a key. */
	Unlisted,
	/** A player's game is the server, and the player plays in it. */
	Listen
};

/**
 * BeaconBox for a server: the server list and the players' tickets.
 *
 * Use ABeaconBoxGameMode, which makes all the calls about players. A game mode
 * with another parent makes them itself: CheckLogin, PlayerEntered,
 * PlayerReplaced, PlayerLeft and BeforeTravel.
 *
 * The server key comes from the environment variable BEACONBOX_SERVER_KEY.
 * Do not put it on the command line: Unreal writes that to its log.
 *
 * Admins are BeaconBox user IDs, from -Admins=id1,id2 on the command line or
 * the environment variable BEACONBOX_SERVER_ADMINS. A listen server's host is
 * one as well.
 */
UCLASS()
class BEACONBOX_API UBeaconBoxServer : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** Null only while the engine starts or ends. */
	static UBeaconBoxServer* Get();

	virtual void Deinitialize() override;

	/** Puts the server into the list. It stays there when the map changes. */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	FBeaconBoxResult Start(const FBeaconBoxServerInfo& NewInfo);

	/**
	 * Runs a dedicated server outside the list, without a key. Friends join
	 * it through the Join button of players on it, who call SetJoinable.
	 * Tickets are checked with BeaconBox's public keys; OnReady follows once
	 * they are in. It cannot report progress. GameId: empty reads -GameId= on
	 * the command line, or GameId in [OnlineSubsystemBeaconBox] of the engine
	 * config.
	 */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	FBeaconBoxResult StartUnlisted(const FBeaconBoxServerInfo& NewInfo, const FString& GameId = TEXT(""));

	/**
	 * This player's game is the server, and friends join it through the
	 * Join button (HostGame). Needs BeaconBox, and the game's setting
	 * "Players can host in the game". The host is an admin. Called before
	 * BeaconBox has answered the game, it starts once it has. In a lobby,
	 * friends find it through the lobby instead: HostLobbyMatch.
	 */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	FBeaconBoxResult StartListen(const FBeaconBoxServerInfo& NewInfo);

	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	EBeaconBoxServerKind GetKind() const { return Kind; }

	/**
	 * A match runs that nobody can join now, or it ended. Friends see Join
	 * greyed out with "Match in progress". A listen server updates the host's
	 * presence; on other servers the players' games call SetJoinable.
	 */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	void SetInMatch(bool bNewInMatch);

	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	bool IsInMatch() const { return bInMatch; }

	/**
	 * LAN play without the internet: players on the local network, or on
	 * this PC, come in without a ticket when their BeaconBox is offline.
	 * Off by default. Nothing proves who they are: they are unverified
	 * (IsVerified), never admins, and their progress is not reported.
	 * ABeaconBoxGameMode sets it from bAllowUnverifiedLan.
	 */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	void SetAllowUnverifiedLan(bool bAllowed);

	/** Whether this player showed a good ticket. The host of a listen server counts as verified. */
	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	bool IsVerified(const AController* Controller) const;

	/** Lets a player manage the server, once their ticket was good. */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	void AddAdmin(const FString& UserId);

	/** Whether this player may manage the server: kick, change the map. */
	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	bool IsAdmin(const AController* Controller) const;

	/** Takes the server out of the list. */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	void Stop();

	/** Changes name, map, mode, tags, most players and password. */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	FBeaconBoxResult Update(const FBeaconBoxServerInfo& NewInfo);

	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	bool IsRunning() const { return bRunning; }

	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	FBeaconBoxServerInfo GetInfo() const { return Info; }

	/** The port that answers pings, or 0. */
	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	int32 GetQueryPort() const;

	/** Reports what a player did; a server may write every item. */
	UFUNCTION(BlueprintCallable, Category = "BeaconBox|Server")
	FBeaconBoxResult ReportProgress(const FString& UserId, const FBeaconBoxReport& Report);

	/** Who this is; false for someone without a ticket. */
	UFUNCTION(BlueprintPure, Category = "BeaconBox|Server")
	bool FindPlayer(const AController* Controller, FBeaconBoxPlayer& Player) const;

	/**
	 * Checks password, places and ticket of a login. Call it in
	 * PreLoginAsync, with its Address for LAN play without a ticket.
	 */
	void CheckLogin(const FString& Options, FBeaconBoxLoginChecked Checked, const FString& Address = TEXT(""));

	/** The player is in. Returns who it is; call it in InitNewPlayer. */
	TOptional<FBeaconBoxPlayer> PlayerEntered(AController* Controller, const FString& Options);

	/** Seamless travel gave the player another controller. */
	void PlayerReplaced(const AController* Old, AController* New);

	/** Call it in Logout. */
	void PlayerLeft(const AController* Controller);

	/** Players connect again after a travel that is not seamless. */
	void BeforeTravel();

	/** The server is in the list. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox|Server")
	FBeaconBoxServerRegistered OnRegistered;

	/** A server outside the list can check tickets. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox|Server")
	FBeaconBoxServerReady OnReady;

	/** BeaconBox is out of reach. The SDK keeps trying, and the game goes on. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox|Server")
	FBeaconBoxServerProblem OnOutOfReach;

	/** BeaconBox does not list the server. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox|Server")
	FBeaconBoxServerProblem OnRefused;

	/** The key was revoked or the game suspended; nobody can join any more. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox|Server")
	FBeaconBoxServerProblem OnClosed;

	/** The answer to ReportProgress. */
	UPROPERTY(BlueprintAssignable, Category = "BeaconBox|Server")
	FBeaconBoxPlayerReported OnPlayerReported;

private:
	/** A player whose ticket is good and who is not in the game yet. */
	struct FExpected
	{
		FBeaconBoxPlayer Player;
		double Until = 0;
		bool bVerified = true;
	};

	struct FInside
	{
		TWeakObjectPtr<AController> Controller;
		FBeaconBoxPlayer Player;
		/** The login's key (BeaconBoxLogin::Key): its ticket, if it had one. */
		FString Ticket;
		bool bVerified = true;
	};

	struct FCheck
	{
		FString Ticket;
		FBeaconBoxLoginChecked Checked;
	};

	/** What all kinds do once the library started the server. */
	FBeaconBoxResult Begin(EBeaconBoxServerKind NewKind, const FBeaconBoxServerInfo& NewInfo, TFunctionRef<int32()> StartLibrary);
	void OnAnswer(const FBeaconBoxAnswer& Answer);
	void OnTicketChecked(const FBeaconBoxAnswer& Answer);
	/** A listen server also asks the host's BeaconBox, which knows bans. */
	void VerifyOnline(const FCheck& Check, const FBeaconBoxPlayer& Player);
	void Admit(const FCheck& Check, const FBeaconBoxPlayer& Player);
	/** A login without a ticket, for LAN play without the internet. */
	void AdmitUnverified(const FString& Options, const FString& Address, const FBeaconBoxLoginChecked& Checked);
	/** Tells the host's friends how many play, for a listen server. */
	void ShowHosting();
	void ListenOnceConnected();
	/** Gives up on players who never entered. */
	bool Sweep(float);
	bool IsFull() const;
	/** Tells BeaconBox, unless the player is here in another way. */
	void ReportLeft(const FString& UserId);
	void Kick(const FString& UserId, const FText& Reason, const AController* Except = nullptr);

	FBeaconBoxServerInfo Info;
	bool bRunning = false;
	EBeaconBoxServerKind Kind = EBeaconBoxServerKind::None;
	bool bInMatch = false;
	bool bAllowUnverifiedLan = false;
	/** A listen server's host. */
	FBeaconBoxPlayer Host;
	/** A listen server that waits for BeaconBox to answer the game. */
	TOptional<FBeaconBoxServerInfo> PendingListen;
	TMap<uint32, FCheck> Checks;
	/** Tickets that BeaconBox checks online, for a listen server. */
	int32 Verifying = 0;
	/** By ticket. */
	TMap<FString, FExpected> Expected;
	TArray<FInside> Inside;
	/** Reports on their way, with the player's ID. */
	TMap<uint32, FString> Reports;
	FTSTicker::FDelegateHandle Sweeper;
};
