// Copyright Remne Technologies AB.

#include "OnlineIdentityBeaconBox.h"

#include "BeaconBoxSubsystem.h"
#include "Misc/CoreMisc.h"
#include "OnlineError.h"

namespace
{
	/** A ticket lives for a few minutes; an older one is thrown away. */
	constexpr double TicketSeconds = 60;
	const TCHAR* const NotSignedIn = TEXT("Nobody is signed in.");
}

FUserOnlineAccountBeaconBox::FUserOnlineAccountBeaconBox(const FString& InUserId, const FString& InGamerTag, const FString& InAvatarUrl)
	: UserId(FUniqueNetIdBeaconBox::Create(InUserId))
	, GamerTag(InGamerTag)
	, AvatarUrl(InAvatarUrl)
{
}

bool FUserOnlineAccountBeaconBox::GetUserAttribute(const FString& AttrName, FString& OutAttrValue) const
{
	if (AttrName != TEXT("avatar_url") || AvatarUrl.IsEmpty())
	{
		return false;
	}
	OutAttrValue = AvatarUrl;
	return true;
}

void FOnlineIdentityBeaconBox::LoginOnce()
{
	if (!bTriedLogin && UBeaconBoxSubsystem::Get() != nullptr)
	{
		bTriedLogin = true;
		// A dedicated server has no player.
		if (!IsRunningDedicatedServer())
		{
			AutoLogin(0);
		}
	}
}

bool FOnlineIdentityBeaconBox::AutoLogin(int32 LocalUserNum)
{
	return Login(LocalUserNum, FOnlineAccountCredentials());
}

bool FOnlineIdentityBeaconBox::Login(int32 LocalUserNum, const FOnlineAccountCredentials&)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (LocalUserNum != 0 || BeaconBox == nullptr)
	{
		TriggerOnLoginCompleteDelegates(LocalUserNum, false, *FUniqueNetIdBeaconBox::EmptyId(), TEXT("BeaconBox knows one player per PC."));
		return false;
	}
	if (Account.IsValid())
	{
		TriggerOnLoginCompleteDelegates(0, true, *Account->GetUserId(), FString());
		return true;
	}
	if (bLoggingIn)
	{
		return true;
	}
	bLoggingIn = true;
	BeaconBox->GetUser(FBeaconBoxUserRead::CreateSPLambda(this, [this](const FBeaconBoxResult& Result, const FBeaconBoxUser& User)
	{
		bLoggingIn = false;
		if (!Result.IsOk())
		{
			TriggerOnLoginCompleteDelegates(0, false, *FUniqueNetIdBeaconBox::EmptyId(), Result.Message);
			return;
		}
		Account = MakeShared<FUserOnlineAccountBeaconBox>(User.UserId, User.GamerTag, User.AvatarUrl);
		const FUniqueNetIdRef UserId = Account->GetUserId();
		TriggerOnLoginChangedDelegates(0);
		TriggerOnLoginStatusChangedDelegates(0, ELoginStatus::NotLoggedIn, ELoginStatus::LoggedIn, *UserId);
		TriggerOnLoginCompleteDelegates(0, true, *UserId, FString());
	}));
	return true;
}

bool FOnlineIdentityBeaconBox::Logout(int32 LocalUserNum)
{
	// The player signs out in BeaconBox, not in a game.
	TriggerOnLogoutCompleteDelegates(LocalUserNum, false);
	return false;
}

bool FOnlineIdentityBeaconBox::IsMe(const FUniqueNetId& UserId) const
{
	return Account.IsValid() && *Account->GetUserId() == UserId;
}

FUniqueNetIdRef FOnlineIdentityBeaconBox::MyId() const
{
	return Account.IsValid() ? Account->GetUserId() : FUniqueNetIdRef(FUniqueNetIdBeaconBox::EmptyId());
}

TSharedPtr<FUserOnlineAccount> FOnlineIdentityBeaconBox::GetUserAccount(const FUniqueNetId& UserId) const
{
	return IsMe(UserId) ? Account : nullptr;
}

TArray<TSharedPtr<FUserOnlineAccount>> FOnlineIdentityBeaconBox::GetAllUserAccounts() const
{
	TArray<TSharedPtr<FUserOnlineAccount>> Accounts;
	if (Account.IsValid())
	{
		Accounts.Add(Account);
	}
	return Accounts;
}

FUniqueNetIdPtr FOnlineIdentityBeaconBox::GetUniquePlayerId(int32 LocalUserNum) const
{
	return LocalUserNum == 0 && Account.IsValid() ? FUniqueNetIdPtr(Account->GetUserId()) : nullptr;
}

FUniqueNetIdPtr FOnlineIdentityBeaconBox::CreateUniquePlayerId(uint8* Bytes, int32 Size)
{
	// The bytes of FUniqueNetIdString::GetBytes: characters with a final zero.
	if (Bytes == nullptr || Size < static_cast<int32>(sizeof(TCHAR)))
	{
		return nullptr;
	}
	const FString Text = FString::ConstructFromPtrSize(reinterpret_cast<const TCHAR*>(Bytes), Size / sizeof(TCHAR));
	return CreateUniquePlayerId(FString(*Text));
}

FUniqueNetIdPtr FOnlineIdentityBeaconBox::CreateUniquePlayerId(const FString& Str)
{
	return FUniqueNetIdBeaconBox::Create(Str);
}

ELoginStatus::Type FOnlineIdentityBeaconBox::GetLoginStatus(int32 LocalUserNum) const
{
	return LocalUserNum == 0 && Account.IsValid() ? ELoginStatus::LoggedIn : ELoginStatus::NotLoggedIn;
}

ELoginStatus::Type FOnlineIdentityBeaconBox::GetLoginStatus(const FUniqueNetId& UserId) const
{
	return IsMe(UserId) ? ELoginStatus::LoggedIn : ELoginStatus::NotLoggedIn;
}

FString FOnlineIdentityBeaconBox::GetPlayerNickname(int32 LocalUserNum) const
{
	return LocalUserNum == 0 && Account.IsValid() ? Account->GetDisplayName() : FString();
}

FString FOnlineIdentityBeaconBox::GetPlayerNickname(const FUniqueNetId& UserId) const
{
	return IsMe(UserId) ? Account->GetDisplayName() : FString();
}

void FOnlineIdentityBeaconBox::PrepareTicket() const
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (bFetchingTicket || BeaconBox == nullptr)
	{
		return;
	}
	bFetchingTicket = true;
	BeaconBox->GetTicket(FString(), FBeaconBoxTicketReady::CreateSPLambda(this, [this](const FBeaconBoxResult& Result, const FString& NewTicket)
	{
		bFetchingTicket = false;
		Ticket = Result.IsOk() ? NewTicket : FString();
		TicketUntil = FPlatformTime::Seconds() + TicketSeconds;
	}));
}

FString FOnlineIdentityBeaconBox::GetAuthToken(int32 LocalUserNum) const
{
	if (LocalUserNum != 0 || !Account.IsValid())
	{
		return FString();
	}
	// It is good only once, so it is handed out only once.
	const FString Ready = FPlatformTime::Seconds() < TicketUntil ? Ticket : FString();
	Ticket.Reset();
	PrepareTicket();
	return Ready;
}

void FOnlineIdentityBeaconBox::GetLinkedAccountAuthToken(int32 LocalUserNum, const FString&, const FOnGetLinkedAccountAuthTokenCompleteDelegate& Delegate) const
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (LocalUserNum != 0 || !Account.IsValid() || BeaconBox == nullptr)
	{
		Delegate.ExecuteIfBound(LocalUserNum, false, FExternalAuthToken());
		return;
	}
	BeaconBox->GetTicket(FString(), FBeaconBoxTicketReady::CreateLambda([LocalUserNum, Delegate](const FBeaconBoxResult& Result, const FString& NewTicket)
	{
		FExternalAuthToken Token;
		Token.TokenString = NewTicket;
		Delegate.ExecuteIfBound(LocalUserNum, Result.IsOk(), Token);
	}));
}

void FOnlineIdentityBeaconBox::RevokeAuthToken(const FUniqueNetId& LocalUserId, const FOnRevokeAuthTokenCompleteDelegate& Delegate)
{
	Ticket.Reset();
	Delegate.ExecuteIfBound(LocalUserId, FOnlineError(true));
}

void FOnlineIdentityBeaconBox::GetUserPrivilege(const FUniqueNetId& LocalUserId, EUserPrivileges::Type Privilege, const FOnGetUserPrivilegeCompleteDelegate& Delegate, EShowPrivilegeResolveUI)
{
	const EPrivilegeResults Result = IsMe(LocalUserId) ? EPrivilegeResults::NoFailures : EPrivilegeResults::UserNotLoggedIn;
	Delegate.ExecuteIfBound(LocalUserId, Privilege, static_cast<uint32>(Result));
}

FPlatformUserId FOnlineIdentityBeaconBox::GetPlatformUserIdFromUniqueNetId(const FUniqueNetId& UniqueNetId) const
{
	return IsMe(UniqueNetId) ? FPlatformMisc::GetPlatformUserForUserIndex(0) : PLATFORMUSERID_NONE;
}
