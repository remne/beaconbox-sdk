// Copyright Remne Technologies AB.

#include "BeaconBox/ServerList.h"

#include "BeaconBoxSubsystem.h"

void UServerList::Refresh()
{
	bLoading = true;
	Query.bRefresh = true;
	Query.bFriendsFirst = true;
	const int32 Number = ++Asked;
	UBeaconBoxSubsystem::Get()->ListServers(Query, FBeaconBoxServersRead::CreateWeakLambda(this, [this, Number](const FBeaconBoxResult& Result, const TArray<FBeaconBoxServerEntry>& Found, int32 Total)
	{
		if (Number != Asked)
		{
			return;
		}
		bLoading = false;
		Problem = Result.Message;
		Servers = Found;
		OnChanged.Broadcast();
	}));
	OnChanged.Broadcast();
}
