// Copyright Remne Technologies AB.

#include "BeaconBoxLogin.h"

#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* const TicketOption = TEXT("BeaconBoxTicket");
	const TCHAR* const PasswordOption = TEXT("BeaconBoxPassword");
}

FString BeaconBoxLogin::Url(const FString& Connect, const FString& Ticket, const FString& Password)
{
	FString Url = FString::Printf(TEXT("%s?%s=%s"), *Connect, TicketOption, *Ticket);
	if (!Password.IsEmpty())
	{
		// As hex digits: a password may hold characters that end an option.
		const FTCHARToUTF8 Bytes(*Password);
		Url += FString::Printf(TEXT("?%s=%s"), PasswordOption,
			*BytesToHex(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length()));
	}
	return Url;
}

FString BeaconBoxLogin::Ticket(const FString& Options)
{
	return UGameplayStatics::ParseOption(Options, TicketOption);
}

FString BeaconBoxLogin::Password(const FString& Options)
{
	// From the network: anything but hex digits is no password.
	const FString Digits = UGameplayStatics::ParseOption(Options, PasswordOption);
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
