// Copyright Remne Technologies AB.

#include "OnlineExternalUIBeaconBox.h"

#include "BeaconBoxSubsystem.h"
#include "HAL/PlatformProcess.h"
#include "OnlineError.h"

bool FOnlineExternalUIBeaconBox::Open(const TCHAR* Section) const
{
	const UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !BeaconBox->IsAvailable())
	{
		return false;
	}
	FString Error;
	FPlatformProcess::LaunchURL(*FString::Printf(TEXT("beaconbox://%s"), Section), nullptr, &Error);
	return Error.IsEmpty();
}

bool FOnlineExternalUIBeaconBox::ShowLoginUI(const int ControllerIndex, bool, bool, const FOnLoginUIClosedDelegate& Delegate)
{
	const FUniqueNetIdPtr UserId = Identity->GetUniquePlayerId(ControllerIndex);
	Delegate.ExecuteIfBound(UserId, ControllerIndex, FOnlineError(UserId.IsValid()));
	return UserId.IsValid();
}

bool FOnlineExternalUIBeaconBox::ShowFriendsUI(int32)
{
	return Open(TEXT("friends"));
}

bool FOnlineExternalUIBeaconBox::ShowInviteUI(int32, FName)
{
	return Open(TEXT("friends"));
}

bool FOnlineExternalUIBeaconBox::ShowAchievementsUI(int32)
{
	return Open(TEXT("library"));
}

bool FOnlineExternalUIBeaconBox::ShowLeaderboardUI(const FString&)
{
	return Open(TEXT("library"));
}

bool FOnlineExternalUIBeaconBox::ShowWebURL(const FString& Url, const FShowWebUrlParams&, const FOnShowWebUrlClosedDelegate& Delegate)
{
	if (!Url.StartsWith(TEXT("https://")) && !Url.StartsWith(TEXT("http://")))
	{
		return false;
	}
	FString Error;
	FPlatformProcess::LaunchURL(*Url, nullptr, &Error);
	Delegate.ExecuteIfBound(Url);
	return Error.IsEmpty();
}

bool FOnlineExternalUIBeaconBox::ShowProfileUI(const FUniqueNetId&, const FUniqueNetId& Requestee, const FOnProfileUIClosedDelegate& Delegate)
{
	// The client's link opens the player's own profile only.
	const bool bOpened = Identity->IsMe(Requestee) && Open(TEXT("profile"));
	Delegate.ExecuteIfBound();
	return bOpened;
}
