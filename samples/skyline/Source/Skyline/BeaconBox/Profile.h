// Copyright Remne Technologies AB.

#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "Profile.generated.h"

class AGameModeBase;
class APlayerController;
class UTexture2D;

/** Who plays: the player's name and picture from BeaconBox. */
UCLASS()
class SKYLINE_API UProfile : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** False without BeaconBox: the game works, but nothing is saved or shared. */
	bool IsSignedIn() const { return !UserId.IsEmpty(); }
	const FString& GetUserId() const { return UserId; }
	/** "Player" without BeaconBox. */
	const FString& GetName() const { return Name; }
	/** Null until it is loaded, or without one. */
	UTexture2D* GetPicture() const { return Picture; }

	FSimpleMulticastDelegate OnChanged;

private:
	/** The BeaconBox client was closed. */
	UFUNCTION()
	void Disconnected();
	/** Gives a runner without a server the name. A server knows it from the ticket. */
	void NameRunner(AGameModeBase* Mode, APlayerController* Player);

	FString UserId;
	FString Name = TEXT("Player");
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Picture;
	FDelegateHandle Entered;
};
