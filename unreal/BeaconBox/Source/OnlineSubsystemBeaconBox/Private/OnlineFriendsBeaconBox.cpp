// Copyright Remne Technologies AB.

#include "OnlineFriendsBeaconBox.h"

#include "BeaconBoxSubsystem.h"
#include "OnlineError.h"

namespace
{
	const TCHAR* const InBeaconBox = TEXT("Players manage their friends in BeaconBox.");

	FOnlineUserPresence PresenceOf(const FBeaconBoxFriend& Friend)
	{
		FOnlineUserPresence Presence;
		Presence.bIsOnline = Friend.Status != EBeaconBoxFriendStatus::Offline && Friend.Status != EBeaconBoxFriendStatus::Unknown;
		Presence.bIsPlayingThisGame = Friend.Status == EBeaconBoxFriendStatus::InThisGame;
		Presence.bIsPlaying = Presence.bIsPlayingThisGame || Friend.Status == EBeaconBoxFriendStatus::InAnotherGame;
		Presence.Status.StatusStr = Friend.RichPresence;
		Presence.Status.State = !Presence.bIsOnline ? EOnlinePresenceState::Offline
			: Friend.Status == EBeaconBoxFriendStatus::Away ? EOnlinePresenceState::Away : EOnlinePresenceState::Online;
		return Presence;
	}
}

FOnlineFriendBeaconBox::FOnlineFriendBeaconBox(const FBeaconBoxFriend& Friend)
	: UserId(FUniqueNetIdBeaconBox::Create(Friend.UserId))
	, GamerTag(Friend.GamerTag)
	, Presence(MakeShared<FOnlineUserPresence>(PresenceOf(Friend)))
{
}

void FOnlineFriendsBeaconBox::Refresh(TFunction<void(const FString&)> Done)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr)
	{
		Done(TEXT("BeaconBox is not running."));
		return;
	}
	BeaconBox->ListFriends(FBeaconBoxFriendsRead::CreateSPLambda(this, [this, Done](const FBeaconBoxResult& Result, const TArray<FBeaconBoxFriend>& Read)
	{
		if (Result.IsOk())
		{
			Friends.Reset();
			for (const FBeaconBoxFriend& Friend : Read)
			{
				Friends.Add(MakeShared<FOnlineFriendBeaconBox>(Friend));
			}
			bRead = true;
			TriggerOnFriendsChangeDelegates(0);
		}
		Done(Result.Message);
	}));
}

TSharedPtr<FOnlineFriendBeaconBox> FOnlineFriendsBeaconBox::Find(const FUniqueNetId& UserId) const
{
	const TSharedRef<FOnlineFriendBeaconBox>* Found = Friends.FindByPredicate([&UserId](const TSharedRef<FOnlineFriendBeaconBox>& Friend) { return *Friend->GetUserId() == UserId; });
	return Found != nullptr ? TSharedPtr<FOnlineFriendBeaconBox>(*Found) : nullptr;
}

bool FOnlineFriendsBeaconBox::ReadFriendsList(int32 LocalUserNum, const FString& ListName, const FOnReadFriendsListComplete& Delegate)
{
	if (LocalUserNum != 0)
	{
		Delegate.ExecuteIfBound(LocalUserNum, false, ListName, TEXT("BeaconBox knows one player per PC."));
		return false;
	}
	Refresh([Delegate, ListName](const FString& Error) { Delegate.ExecuteIfBound(0, Error.IsEmpty(), ListName, Error); });
	return true;
}

bool FOnlineFriendsBeaconBox::GetFriendsList(int32 LocalUserNum, const FString&, TArray<TSharedRef<FOnlineFriend>>& OutFriends)
{
	OutFriends.Reset();
	if (LocalUserNum == 0)
	{
		OutFriends.Append(Friends);
	}
	return LocalUserNum == 0 && bRead;
}

TSharedPtr<FOnlineFriend> FOnlineFriendsBeaconBox::GetFriend(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString&)
{
	return LocalUserNum == 0 ? Find(FriendId) : nullptr;
}

bool FOnlineFriendsBeaconBox::IsFriend(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString&)
{
	return LocalUserNum == 0 && Find(FriendId).IsValid();
}

bool FOnlineFriendsBeaconBox::DeleteFriendsList(int32 LocalUserNum, const FString& ListName, const FOnDeleteFriendsListComplete& Delegate)
{
	Delegate.ExecuteIfBound(LocalUserNum, false, ListName, InBeaconBox);
	return false;
}

bool FOnlineFriendsBeaconBox::SendInvite(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FOnSendInviteComplete& Delegate)
{
	Delegate.ExecuteIfBound(LocalUserNum, false, FriendId, ListName, InBeaconBox);
	return false;
}

bool FOnlineFriendsBeaconBox::AcceptInvite(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FOnAcceptInviteComplete& Delegate)
{
	Delegate.ExecuteIfBound(LocalUserNum, false, FriendId, ListName, InBeaconBox);
	return false;
}

void FOnlineFriendsBeaconBox::SetFriendAlias(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FString&, const FOnSetFriendAliasComplete& Delegate)
{
	Delegate.ExecuteIfBound(LocalUserNum, FriendId, ListName, FOnlineError(FString(InBeaconBox)));
}

void FOnlineFriendsBeaconBox::DeleteFriendAlias(int32 LocalUserNum, const FUniqueNetId& FriendId, const FString& ListName, const FOnDeleteFriendAliasComplete& Delegate)
{
	Delegate.ExecuteIfBound(LocalUserNum, FriendId, ListName, FOnlineError(FString(InBeaconBox)));
}

FOnlinePresenceBeaconBox::FOnlinePresenceBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity, const FOnlineFriendsBeaconBoxRef& InFriends)
	: Identity(InIdentity)
	, Friends(InFriends)
{
}

void FOnlinePresenceBeaconBox::SetPresence(const FUniqueNetId& User, const FOnlineUserPresenceStatus& Status, const FOnPresenceTaskCompleteDelegate& Delegate)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(User))
	{
		Delegate.ExecuteIfBound(User, false);
		return;
	}
	const FBeaconBoxDone Done = FBeaconBoxDone::CreateSPLambda(this, [this, Status, Delegate, Me = Identity->MyId()](const FBeaconBoxResult& Result)
	{
		if (Result.IsOk())
		{
			Mine = MakeShared<FOnlineUserPresence>();
			Mine->bIsOnline = true;
			Mine->bIsPlaying = true;
			Mine->bIsPlayingThisGame = true;
			Mine->Status = Status;
		}
		Delegate.ExecuteIfBound(*Me, Result.IsOk());
	});
	if (Status.StatusStr.IsEmpty())
	{
		BeaconBox->ClearRichPresence(Done);
	}
	else
	{
		BeaconBox->SetRichPresence(Status.StatusStr, Done);
	}
}

void FOnlinePresenceBeaconBox::QueryPresence(const FUniqueNetId& User, const FOnPresenceTaskCompleteDelegate& Delegate)
{
	Friends->Refresh([Weak = AsWeak(), Asked = User.AsShared(), Delegate](const FString& Error)
	{
		TSharedPtr<FOnlineUserPresence> Presence;
		const TSharedPtr<FOnlinePresenceBeaconBox, ESPMode::ThreadSafe> Self = Weak.Pin();
		const bool bFound = Error.IsEmpty() && Self.IsValid() && Self->GetCachedPresence(*Asked, Presence) == EOnlineCachedResult::Success;
		if (bFound)
		{
			Self->TriggerOnPresenceReceivedDelegates(*Asked, Presence.ToSharedRef());
		}
		Delegate.ExecuteIfBound(*Asked, bFound);
	});
}

EOnlineCachedResult::Type FOnlinePresenceBeaconBox::GetCachedPresence(const FUniqueNetId& User, TSharedPtr<FOnlineUserPresence>& OutPresence)
{
	const TSharedPtr<FOnlineFriendBeaconBox> Friend = Friends->Find(User);
	OutPresence = Friend.IsValid() ? TSharedPtr<FOnlineUserPresence>(Friend->SharedPresence()) : Identity->IsMe(User) ? Mine : nullptr;
	return OutPresence.IsValid() ? EOnlineCachedResult::Success : EOnlineCachedResult::NotFound;
}

EOnlineCachedResult::Type FOnlinePresenceBeaconBox::GetCachedPresenceForApp(const FUniqueNetId&, const FUniqueNetId& User, const FString&, TSharedPtr<FOnlineUserPresence>& OutPresence)
{
	return GetCachedPresence(User, OutPresence);
}
