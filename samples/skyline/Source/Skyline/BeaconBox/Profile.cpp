// Copyright Remne Technologies AB.

#include "BeaconBox/Profile.h"

#include "BeaconBoxSubsystem.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameModeBase.h"
#include "UI/WebPicture.h"

void UProfile::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Entered = FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &UProfile::NameRunner);

	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	BeaconBox->OnDisconnected.AddDynamic(this, &UProfile::Disconnected);
	BeaconBox->GetUser(FBeaconBoxUserRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const FBeaconBoxUser& User)
	{
		if (!Result.IsOk())
		{
			return;
		}
		UserId = User.UserId;
		Name = User.GamerTag.IsEmpty() ? Name : User.GamerTag;
		OnChanged.Broadcast();
		WebPicture::Load(User.AvatarUrl, [Weak = TWeakObjectPtr<UProfile>(this)](UTexture2D* Loaded)
		{
			if (Weak.IsValid())
			{
				Weak->Picture = Loaded;
				Weak->OnChanged.Broadcast();
			}
		});
	}));
}

void UProfile::Deinitialize()
{
	FGameModeEvents::OnGameModePostLoginEvent().Remove(Entered);
	if (UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get())
	{
		BeaconBox->OnDisconnected.RemoveAll(this);
	}
	Super::Deinitialize();
}

bool UProfile::IsSignedIn() const
{
	return UBeaconBoxSubsystem::Get()->IsAvailable() && !UserId.IsEmpty();
}

void UProfile::Disconnected()
{
	OnChanged.Broadcast();
}

void UProfile::NameRunner(AGameModeBase* Mode, APlayerController* Player)
{
	if (Mode->GetGameInstance() == GetGameInstance() && Mode->GetNetMode() == NM_Standalone)
	{
		Mode->ChangeName(Player, Name, false);
	}
}
