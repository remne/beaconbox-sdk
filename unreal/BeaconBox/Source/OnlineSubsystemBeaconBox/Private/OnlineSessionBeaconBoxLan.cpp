// Copyright Remne Technologies AB.

#include "OnlineSessionBeaconBox.h"

#include "OnlineSubsystemBeaconBox.h"
#include "OnlineSubsystemNames.h"

IOnlineSessionPtr FOnlineSessionBeaconBox::Lan()
{
	IOnlineSubsystem* Null = IOnlineSubsystem::Get(NULL_SUBSYSTEM);
	return Null != nullptr ? Null->GetSessionInterface() : nullptr;
}

bool FOnlineSessionBeaconBox::IsLanResult(const FOnlineSessionSearchResult& Result)
{
	const TSharedPtr<FOnlineSessionInfo>& Info = Result.Session.SessionInfo;
	return Info.IsValid() && Info->GetSessionId().GetType() != BEACONBOX_SUBSYSTEM;
}

bool FOnlineSessionBeaconBox::CreateLan(int32 HostingPlayerNum, FName SessionName, const FOnlineSessionSettings& Settings)
{
	IOnlineSessionPtr Null = Lan();
	if (!Null.IsValid() || IsLan(SessionName) || Find(SessionName) != nullptr)
	{
		UE_LOG_ONLINE_SESSION(Warning, TEXT("No LAN session '%s': %s"), *SessionName.ToString(),
			Null.IsValid() ? TEXT("there is a session of this name") : TEXT("LAN games need the OnlineSubsystemNull plugin"));
		TriggerOnCreateSessionCompleteDelegates(SessionName, false);
		return false;
	}
	RelayLan(*Null);
	LanSessions.Add(SessionName);
	if (!Null->CreateSession(HostingPlayerNum, SessionName, Settings))
	{
		LanSessions.Remove(SessionName);
		return false;
	}
	return true;
}

bool FOnlineSessionBeaconBox::FindLan(int32 SearchingPlayerNum, const TSharedRef<FOnlineSessionSearch>& SearchSettings)
{
	IOnlineSessionPtr Null = Lan();
	if (!Null.IsValid() || bLanSearch)
	{
		UE_CLOG_ONLINE_SESSION(!Null.IsValid(), Warning, TEXT("LAN searches need the OnlineSubsystemNull plugin"));
		return false;
	}
	RelayLan(*Null);
	bLanSearch = true;
	if (!Null->FindSessions(SearchingPlayerNum, SearchSettings))
	{
		bLanSearch = false;
		return false;
	}
	return true;
}

bool FOnlineSessionBeaconBox::JoinLan(int32 LocalUserNum, FName SessionName, const FOnlineSessionSearchResult& DesiredSession)
{
	IOnlineSessionPtr Null = Lan();
	if (!Null.IsValid() || IsLan(SessionName) || Find(SessionName) != nullptr)
	{
		TriggerOnJoinSessionCompleteDelegates(SessionName, Null.IsValid() ? EOnJoinSessionCompleteResult::AlreadyInSession : EOnJoinSessionCompleteResult::UnknownError);
		return false;
	}
	RelayLan(*Null);
	LanSessions.Add(SessionName);
	if (!Null->JoinSession(LocalUserNum, SessionName, DesiredSession))
	{
		LanSessions.Remove(SessionName);
		return false;
	}
	return true;
}

void FOnlineSessionBeaconBox::RelayLan(IOnlineSession& Null)
{
	if (bLanRelayed)
	{
		return;
	}
	bLanRelayed = true;
	using FThis = FOnlineSessionBeaconBox;
	const TWeakPtr<FThis, ESPMode::ThreadSafe> Weak = AsShared();
	// The session is still listed while the beacon answers a call made from here.
	auto Mine = [Weak](FName SessionName) -> TSharedPtr<FThis, ESPMode::ThreadSafe>
	{
		TSharedPtr<FThis, ESPMode::ThreadSafe> This = Weak.Pin();
		return This.IsValid() && This->IsLan(SessionName) ? This : nullptr;
	};
	Null.AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateLambda([Mine](FName SessionName, bool bOk)
	{
		if (TSharedPtr<FThis, ESPMode::ThreadSafe> This = Mine(SessionName))
		{
			if (!bOk)
			{
				This->LanSessions.Remove(SessionName);
			}
			This->TriggerOnCreateSessionCompleteDelegates(SessionName, bOk);
		}
	}));
	Null.AddOnStartSessionCompleteDelegate_Handle(FOnStartSessionCompleteDelegate::CreateLambda([Mine](FName SessionName, bool bOk)
	{
		if (TSharedPtr<FThis, ESPMode::ThreadSafe> This = Mine(SessionName))
		{
			This->TriggerOnStartSessionCompleteDelegates(SessionName, bOk);
		}
	}));
	Null.AddOnUpdateSessionCompleteDelegate_Handle(FOnUpdateSessionCompleteDelegate::CreateLambda([Mine](FName SessionName, bool bOk)
	{
		if (TSharedPtr<FThis, ESPMode::ThreadSafe> This = Mine(SessionName))
		{
			This->TriggerOnUpdateSessionCompleteDelegates(SessionName, bOk);
		}
	}));
	Null.AddOnEndSessionCompleteDelegate_Handle(FOnEndSessionCompleteDelegate::CreateLambda([Mine](FName SessionName, bool bOk)
	{
		if (TSharedPtr<FThis, ESPMode::ThreadSafe> This = Mine(SessionName))
		{
			This->TriggerOnEndSessionCompleteDelegates(SessionName, bOk);
		}
	}));
	Null.AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateLambda([Mine](FName SessionName, bool bOk)
	{
		if (TSharedPtr<FThis, ESPMode::ThreadSafe> This = Mine(SessionName))
		{
			This->LanSessions.Remove(SessionName);
			This->TriggerOnDestroySessionCompleteDelegates(SessionName, bOk);
		}
	}));
	Null.AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateLambda([Mine](FName SessionName, EOnJoinSessionCompleteResult::Type Result)
	{
		if (TSharedPtr<FThis, ESPMode::ThreadSafe> This = Mine(SessionName))
		{
			if (Result != EOnJoinSessionCompleteResult::Success)
			{
				This->LanSessions.Remove(SessionName);
			}
			This->TriggerOnJoinSessionCompleteDelegates(SessionName, Result);
		}
	}));
	Null.AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateLambda([Weak](bool bOk)
	{
		TSharedPtr<FThis, ESPMode::ThreadSafe> This = Weak.Pin();
		if (This.IsValid() && This->bLanSearch)
		{
			This->bLanSearch = false;
			This->TriggerOnFindSessionsCompleteDelegates(bOk);
		}
	}));
	Null.AddOnCancelFindSessionsCompleteDelegate_Handle(FOnCancelFindSessionsCompleteDelegate::CreateLambda([Weak](bool bOk)
	{
		TSharedPtr<FThis, ESPMode::ThreadSafe> This = Weak.Pin();
		if (This.IsValid() && This->bLanSearch)
		{
			This->bLanSearch = false;
			This->TriggerOnCancelFindSessionsCompleteDelegates(bOk);
		}
	}));
}
