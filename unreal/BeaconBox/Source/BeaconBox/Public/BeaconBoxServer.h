// Copyright Remne Technologies AB.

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
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBeaconBoxServerProblem, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FBeaconBoxPlayerReported, const FString&, UserId, const FBeaconBoxResult&, Result, const FBeaconBoxReported&, Reported);

/**
 * BeaconBox for a dedicated server: the server list and the players' tickets.
 *
 * Use ABeaconBoxGameMode, which makes all the calls about players. A game mode
 * with another parent makes them itself: CheckLogin, PlayerEntered,
 * PlayerReplaced, PlayerLeft and BeforeTravel.
 *
 * The server key comes from the environment variable BEACONBOX_SERVER_KEY.
 * Do not put it on the command line: Unreal writes that to its log.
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

	/** Checks password, places and ticket of a login. Call it in PreLoginAsync. */
	void CheckLogin(const FString& Options, FBeaconBoxLoginChecked Checked);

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
	};

	struct FInside
	{
		TWeakObjectPtr<AController> Controller;
		FBeaconBoxPlayer Player;
		FString Ticket;
	};

	struct FCheck
	{
		FString Ticket;
		FBeaconBoxLoginChecked Checked;
	};

	void OnAnswer(const FBeaconBoxAnswer& Answer);
	void OnTicketChecked(const FBeaconBoxAnswer& Answer);
	/** Gives up on players who never entered. */
	bool Sweep(float);
	bool IsFull() const;
	/** Tells BeaconBox, unless the player is here in another way. */
	void ReportLeft(const FString& UserId);
	void Kick(const FString& UserId, const FText& Reason, const AController* Except = nullptr);

	FBeaconBoxServerInfo Info;
	bool bRunning = false;
	TMap<uint32, FCheck> Checks;
	/** By ticket. */
	TMap<FString, FExpected> Expected;
	TArray<FInside> Inside;
	/** Reports on their way, with the player's ID. */
	TMap<uint32, FString> Reports;
	FTSTicker::FDelegateHandle Sweeper;
};
