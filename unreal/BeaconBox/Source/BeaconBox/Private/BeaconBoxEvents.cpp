// Copyright Remne Technologies AB.

#include "BeaconBoxEvents.h"

#include "BeaconBoxJson.h"
#include "BeaconBoxModule.h"

namespace
{
	EBeaconBoxError ErrorOf(int32 Code)
	{
		switch (Code)
		{
		case BB_ERROR_NONE: return EBeaconBoxError::None;
		case BB_ERROR_NOT_LAUNCHED: return EBeaconBoxError::NotLaunched;
		case BB_ERROR_DISCONNECTED: return EBeaconBoxError::Disconnected;
		case BB_ERROR_TIMEOUT: return EBeaconBoxError::Timeout;
		case BB_ERROR_PROTOCOL: return EBeaconBoxError::Protocol;
		case BB_ERROR_UNSUPPORTED: return EBeaconBoxError::Unsupported;
		case BB_ERROR_INVALID_VALUE: return EBeaconBoxError::InvalidValue;
		case BB_ERROR_NOT_SIGNED_IN: return EBeaconBoxError::NotSignedIn;
		case BB_ERROR_OFFLINE: return EBeaconBoxError::Offline;
		case BB_ERROR_REFUSED: return EBeaconBoxError::Refused;
		case BB_ERROR_NOT_FOUND: return EBeaconBoxError::NotFound;
		case BB_ERROR_STORAGE: return EBeaconBoxError::Storage;
		case BB_ERROR_WRONG_ABI: return EBeaconBoxError::Library;
		case BB_ERROR_CANNOT_START: return EBeaconBoxError::CannotStart;
		default: return EBeaconBoxError::Unknown;
		}
	}
}

FBeaconBoxResult FBeaconBoxAnswer::Result() const
{
	return Failure.IsSet() ? Failure.GetValue() : FBeaconBoxResult{ ErrorOf(Code), Message };
}

FString BeaconBox::LastError()
{
	return FString(UTF8_TO_TCHAR(bb_last_error_message()));
}

FBeaconBoxResult BeaconBox::ResultOf(int32 Code)
{
	return { ErrorOf(Code), Code == BB_ERROR_NONE ? FString() : LastError() };
}

FBeaconBoxEvents& FBeaconBoxEvents::Get()
{
	static FBeaconBoxEvents Events;
	return Events;
}

void FBeaconBoxEvents::SetClient(FHandler Handler)
{
	Client = MoveTemp(Handler);
	Listen();
}

void FBeaconBoxEvents::SetServer(FHandler Handler)
{
	Server = MoveTemp(Handler);
	Listen();
}

void FBeaconBoxEvents::Listen()
{
	const bool bWanted = Client || Server;
	if (bWanted == Ticker.IsValid())
	{
		return;
	}
	if (bWanted)
	{
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
		{
			Pump();
			return true;
		}));
	}
	else
	{
		FTSTicker::RemoveTicker(Ticker);
		Ticker.Reset();
		Queue.Reset();
	}
	if (FBeaconBoxModule::IsLibraryLoaded())
	{
		bb_set_callback(bWanted ? &FBeaconBoxEvents::Receive : nullptr, this);
	}
}

void FBeaconBoxEvents::Receive(const BbEvent* Event, void* Self)
{
	FBeaconBoxAnswer Answer;
	Answer.Kind = Event->kind;
	Answer.Request = Event->request;
	Answer.Code = Event->error;
	Answer.Message = UTF8_TO_TCHAR(Event->message);
	Answer.Json = BeaconBoxJson::Parse(UTF8_TO_TCHAR(Event->json));
	if (Event->data != nullptr)
	{
		Answer.Data.Append(Event->data, static_cast<int32>(Event->data_size));
	}
	static_cast<FBeaconBoxEvents*>(Self)->Queue.Add(MoveTemp(Answer));
}

void FBeaconBoxEvents::Pump()
{
	if (FBeaconBoxModule::IsLibraryLoaded())
	{
		bb_run_callbacks();
	}
	// Copied first: a handler may make new requests, or stop listening.
	const TArray<FBeaconBoxAnswer> Arrived = MoveTemp(Queue);
	Queue.Reset();
	for (const FBeaconBoxAnswer& Answer : Arrived)
	{
		const FHandler Handler = Answer.Kind >= BB_EVENT_KIND_SERVER_REGISTERED ? Server : Client;
		if (Handler)
		{
			Handler(Answer);
		}
	}
}
