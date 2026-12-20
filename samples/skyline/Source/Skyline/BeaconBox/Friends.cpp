// Copyright Remne Technologies AB.

#include "BeaconBox/Friends.h"

#include "BeaconBoxSubsystem.h"

void UFriends::Refresh()
{
	Invited.Reset();
	UBeaconBoxSubsystem::Get()->ListFriends(FBeaconBoxFriendsRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const TArray<FBeaconBoxFriend>& Found)
	{
		Problem = Result.Message;
		Friends = Found;
		// Those in this game first, then those who are online.
		const auto Order = [](const FBeaconBoxFriend& Friend)
		{
			return Friend.Status == EBeaconBoxFriendStatus::InThisGame ? 0 : Friend.Status == EBeaconBoxFriendStatus::Offline ? 2 : 1;
		};
		Friends.StableSort([Order](const FBeaconBoxFriend& A, const FBeaconBoxFriend& B) { return Order(A) < Order(B); });
		OnChanged.Broadcast();
	}));
}

void UFriends::Invite(const FString& UserId)
{
	UBeaconBoxSubsystem::Get()->InviteFriend(UserId, FBeaconBoxDone::CreateWeakLambda(this, [this, UserId](const FBeaconBoxResult& Result)
	{
		Problem = Result.Message;
		if (Result.IsOk())
		{
			Invited.Add(UserId);
		}
		OnChanged.Broadcast();
	}));
}
