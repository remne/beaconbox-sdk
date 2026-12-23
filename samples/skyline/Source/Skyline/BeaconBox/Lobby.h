// Copyright Remne Technologies AB.

#pragma once

#include "BeaconBox/PlayerFeature.h"
#include "BeaconBoxTypes.h"
#include "Lobby.generated.h"

/**
 * A BeaconBox lobby: friends gather before a series of races. The owner
 * chooses the course, three to five races and whether two teams race, and
 * starts when everyone is ready: on their own PC, where the series runs,
 * or on a server from the list, where everyone races as usual.
 *
 * The lobby's settings are "course", "races" and "teams" ("on" or "off");
 * each member's values are "team" ("0" or "1") and "ready" ("yes" or "no").
 * All of it is the game's own text: BeaconBox keeps it and tells every
 * member, but never reads it.
 */
UCLASS()
class SKYLINE_API ULobby : public UPlayerFeature
{
	GENERATED_BODY()

public:
	static constexpr int32 MinRaces = 3;
	static constexpr int32 MaxRaces = 5;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Whether the player is in a lobby; Get says which. */
	bool IsIn() const;
	const FBeaconBoxLobby& Get() const { return Lobby; }
	bool IsOwner() const;
	/** The player's own entry in the lobby, or null. */
	const FBeaconBoxLobbyMember* Me() const;
	static bool IsReady(const FBeaconBoxLobbyMember& Member);
	/** 0 or 1. */
	static int32 TeamOf(const FBeaconBoxLobbyMember& Member);
	/** The Id of a course in Courses::All. */
	FString GetCourse() const;
	int32 GetRaces() const;
	bool HasTeams() const;
	bool IsEveryoneReady() const;
	/** What happened last, such as who joined. */
	const FText& GetNews() const { return News; }

	/** Opens a lobby for friends, with the first course. */
	void Create();
	void Join(const FString& LobbyId);
	void Leave();
	/** Asks for the public lobbies again. */
	void Find();
	const TArray<FBeaconBoxLobby>& GetFound() const { return Found; }

	/** For the owner: the next course, number of races or privacy, teams on or off, and kicking. */
	void NextCourse();
	void NextRaces();
	void SwitchTeams();
	void NextPrivacy();
	void Kick(const FString& UserId);
	/** The player's own values. */
	void SwitchReady();
	void SwitchTeam();

	/** For the owner: the series on this PC. The others come when it is open; see Hosted. */
	void StartHere();
	/** For the owner: everyone races on this server from the list. */
	void StartOn(const FBeaconBoxServerEntry& Server);
	/** For the owner: everyone goes back to the lobby. */
	void EndMatch();
	/** The race this player hosts for the lobby is open: BeaconBox sends the others. */
	void Hosted();

	/** Anything changed. */
	FSimpleMulticastDelegate OnChanged;
	/** The player came into a lobby, which the menu shows. */
	FSimpleMulticastDelegate OnEntered;

private:
	UFUNCTION()
	void Entered(const FBeaconBoxLobby& NewLobby);
	UFUNCTION()
	void Changed(const FBeaconBoxLobby& NewLobby);
	UFUNCTION()
	void SettingsChanged(const FBeaconBoxLobby& NewLobby);
	UFUNCTION()
	void MemberJoined(const FBeaconBoxLobbyMember& Member);
	UFUNCTION()
	void MemberChanged(const FBeaconBoxLobbyMember& Member);
	UFUNCTION()
	void MemberLeft(const FString& UserId);
	UFUNCTION()
	void OwnerChanged(const FString& UserId);
	UFUNCTION()
	void MatchStarted(const FBeaconBoxJoinRequest& Match);
	UFUNCTION()
	void MatchEnded();
	UFUNCTION()
	void Left(const FString& LobbyId, EBeaconBoxLobbyLeftReason Reason);

	void SetSetting(const FString& Key, const FString& Value);
	void SetValue(const FString& Key, const FString& Value);
	void Tell(const FText& Text);
	/** A gamer tag of the lobby, by user ID. */
	FString NameOf(const FString& UserId) const;
	/** Whether the player is in a race, not in the menu. */
	bool IsRacing() const;
	/** Says what went wrong with a request, if anything did. */
	TDelegate<void(const FBeaconBoxResult&, const FBeaconBoxLobby&)> Report();

	FBeaconBoxLobby Lobby;
	/** Who was in the lobby, for the names of those who leave. */
	TMap<FString, FString> Names;
	TArray<FBeaconBoxLobby> Found;
	FText News;
	/** The owner opened the series and waits for it to be open. */
	bool bHosting = false;
};
