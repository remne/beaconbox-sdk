// Copyright Remne Technologies AB.

#include "BeaconBoxLogin.h"

#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* const TicketOption = TEXT("BeaconBoxTicket");
	const TCHAR* const PasswordOption = TEXT("BeaconBoxPassword");
	const TCHAR* const UserOption = TEXT("BeaconBoxUser");
	const TCHAR* const NameOption = TEXT("BeaconBoxName");

	/** As hex digits: a text may hold characters that end an option. */
	FString Hex(const FString& Text)
	{
		const FTCHARToUTF8 Bytes(*Text);
		return BytesToHex(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length());
	}

	/** From the network: anything but hex digits is no text. */
	FString FromHex(const FString& Digits)
	{
		for (const TCHAR Digit : Digits)
		{
			if (!FChar::IsHexDigit(Digit))
			{
				return FString();
			}
		}
		TArray<uint8> Bytes;
		Bytes.SetNumZeroed((Digits.Len() + 1) / 2);
		HexToBytes(Digits, Bytes.GetData());
		const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString::ConstructFromPtrSize(Text.Get(), Text.Length());
	}

	FString WithPassword(FString Url, const FString& Password)
	{
		if (!Password.IsEmpty())
		{
			Url += FString::Printf(TEXT("?%s=%s"), PasswordOption, *Hex(Password));
		}
		return Url;
	}
}

FString BeaconBoxLogin::Url(const FString& Connect, const FString& Ticket, const FString& Password)
{
	return WithPassword(FString::Printf(TEXT("%s?%s=%s"), *Connect, TicketOption, *Ticket), Password);
}

FString BeaconBoxLogin::UnverifiedUrl(const FString& Connect, const FString& UserId, const FString& GamerTag, const FString& Password)
{
	return WithPassword(FString::Printf(TEXT("%s?%s=%s?%s=%s"), *Connect, UserOption, *Hex(UserId), NameOption, *Hex(GamerTag)), Password);
}

FString BeaconBoxLogin::Ticket(const FString& Options)
{
	return UGameplayStatics::ParseOption(Options, TicketOption);
}

FString BeaconBoxLogin::Password(const FString& Options)
{
	return FromHex(UGameplayStatics::ParseOption(Options, PasswordOption));
}

FString BeaconBoxLogin::UserId(const FString& Options)
{
	return Ticket(Options).IsEmpty() ? FromHex(UGameplayStatics::ParseOption(Options, UserOption)) : FString();
}

FString BeaconBoxLogin::GamerTag(const FString& Options)
{
	return FromHex(UGameplayStatics::ParseOption(Options, NameOption));
}

FString BeaconBoxLogin::Key(const FString& Options)
{
	const FString Found = Ticket(Options);
	const FString User = UserId(Options);
	return !Found.IsEmpty() || User.IsEmpty() ? Found : TEXT("unverified:") + User;
}

FString BeaconBoxLogin::Ip(const FString& Address)
{
	FString Ip = Address.TrimStartAndEnd();
	if (Ip.StartsWith(TEXT("[")))
	{
		// [v6]:port
		int32 End = INDEX_NONE;
		return Ip.FindChar(TEXT(']'), End) ? Ip.Mid(1, End - 1) : FString();
	}
	// One colon: v4 with a port. More: v6 without one.
	int32 First = INDEX_NONE;
	int32 Last = INDEX_NONE;
	if (Ip.FindChar(TEXT(':'), First) && Ip.FindLastChar(TEXT(':'), Last) && First == Last)
	{
		Ip.LeftInline(First);
	}
	return Ip;
}
