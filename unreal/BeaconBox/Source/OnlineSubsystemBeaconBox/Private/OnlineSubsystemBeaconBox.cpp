// Copyright BeaconBox.

#include "OnlineSubsystemBeaconBox.h"

#include "Modules/ModuleManager.h"
#include "OnlineCloudBeaconBox.h"
#include "OnlineExternalUIBeaconBox.h"
#include "OnlineFriendsBeaconBox.h"
#include "OnlineIdentityBeaconBox.h"
#include "OnlineProgressBeaconBox.h"
#include "OnlineSessionBeaconBox.h"
#include "OnlineSubsystemModule.h"

namespace
{
	class FBeaconBoxFactory : public IOnlineFactory
	{
	public:
		virtual IOnlineSubsystemPtr CreateSubsystem(FName InstanceName) override
		{
			const TSharedRef<FOnlineSubsystemBeaconBox, ESPMode::ThreadSafe> Subsystem = MakeShared<FOnlineSubsystemBeaconBox, ESPMode::ThreadSafe>(InstanceName);
			if (Subsystem->IsEnabled() && Subsystem->Init())
			{
				return Subsystem;
			}
			Subsystem->Shutdown();
			return nullptr;
		}
	};

	class FOnlineSubsystemBeaconBoxModule : public IModuleInterface
	{
	public:
		virtual void StartupModule() override
		{
			FModuleManager::GetModuleChecked<FOnlineSubsystemModule>("OnlineSubsystem").RegisterPlatformService(BEACONBOX_SUBSYSTEM, &Factory);
		}

		virtual void ShutdownModule() override
		{
			if (FOnlineSubsystemModule* Module = FModuleManager::GetModulePtr<FOnlineSubsystemModule>("OnlineSubsystem"))
			{
				Module->UnregisterPlatformService(BEACONBOX_SUBSYSTEM);
			}
		}

		virtual bool SupportsDynamicReloading() override { return false; }
		virtual bool SupportsAutomaticShutdown() override { return false; }

	private:
		FBeaconBoxFactory Factory;
	};
}

IMPLEMENT_MODULE(FOnlineSubsystemBeaconBoxModule, OnlineSubsystemBeaconBox)

FOnlineSubsystemBeaconBox::FOnlineSubsystemBeaconBox(FName InInstanceName)
	: FOnlineSubsystemImpl(BEACONBOX_SUBSYSTEM, InInstanceName)
{
}

FOnlineSubsystemBeaconBox::~FOnlineSubsystemBeaconBox() = default;

IOnlineSessionPtr FOnlineSubsystemBeaconBox::GetSessionInterface() const { return Sessions; }
IOnlineFriendsPtr FOnlineSubsystemBeaconBox::GetFriendsInterface() const { return Friends; }
IOnlineUserCloudPtr FOnlineSubsystemBeaconBox::GetUserCloudInterface() const { return UserCloud; }
IOnlineLeaderboardsPtr FOnlineSubsystemBeaconBox::GetLeaderboardsInterface() const { return Leaderboards; }
IOnlineExternalUIPtr FOnlineSubsystemBeaconBox::GetExternalUIInterface() const { return ExternalUI; }
IOnlineIdentityPtr FOnlineSubsystemBeaconBox::GetIdentityInterface() const { return Identity; }
IOnlineAchievementsPtr FOnlineSubsystemBeaconBox::GetAchievementsInterface() const { return Achievements; }
IOnlinePresencePtr FOnlineSubsystemBeaconBox::GetPresenceInterface() const { return Presence; }
IOnlineStatsPtr FOnlineSubsystemBeaconBox::GetStatsInterface() const { return Stats; }

bool FOnlineSubsystemBeaconBox::Init()
{
	Identity = MakeShared<FOnlineIdentityBeaconBox, ESPMode::ThreadSafe>();
	Friends = MakeShared<FOnlineFriendsBeaconBox, ESPMode::ThreadSafe>();
	Presence = MakeShared<FOnlinePresenceBeaconBox, ESPMode::ThreadSafe>(Identity.ToSharedRef(), Friends.ToSharedRef());
	Sessions = MakeShared<FOnlineSessionBeaconBox, ESPMode::ThreadSafe>(*this, Identity.ToSharedRef());
	ExternalUI = MakeShared<FOnlineExternalUIBeaconBox, ESPMode::ThreadSafe>(Identity.ToSharedRef());
	Achievements = MakeShared<FOnlineAchievementsBeaconBox, ESPMode::ThreadSafe>(Identity.ToSharedRef());
	Stats = MakeShared<FOnlineStatsBeaconBox, ESPMode::ThreadSafe>(Identity.ToSharedRef());
	Leaderboards = MakeShared<FOnlineLeaderboardsBeaconBox, ESPMode::ThreadSafe>(Identity.ToSharedRef());
	UserCloud = MakeShared<FOnlineUserCloudBeaconBox, ESPMode::ThreadSafe>(Identity.ToSharedRef());
	return true;
}

bool FOnlineSubsystemBeaconBox::Shutdown()
{
	FOnlineSubsystemImpl::Shutdown();
	UserCloud.Reset();
	Leaderboards.Reset();
	Stats.Reset();
	Achievements.Reset();
	ExternalUI.Reset();
	Sessions.Reset();
	Presence.Reset();
	Friends.Reset();
	Identity.Reset();
	return true;
}

FString FOnlineSubsystemBeaconBox::GetAppId() const
{
	return FString();
}

FText FOnlineSubsystemBeaconBox::GetOnlineServiceName() const
{
	return NSLOCTEXT("OnlineSubsystemBeaconBox", "ServiceName", "BeaconBox");
}

bool FOnlineSubsystemBeaconBox::Tick(float DeltaTime)
{
	if (!FOnlineSubsystemImpl::Tick(DeltaTime))
	{
		return false;
	}
	// The player is known from the start: nobody has to call Login.
	if (Identity.IsValid())
	{
		Identity->LoginOnce();
	}
	if (Sessions.IsValid())
	{
		Sessions->DeliverInvite();
		Sessions->ListenToLobby();
	}
	return true;
}
