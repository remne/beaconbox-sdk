// Copyright Remne Technologies AB.

#include "UI/WebPicture.h"

#include "Engine/Texture2D.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"

#if PLATFORM_WINDOWS
#include "Microsoft/AllowMicrosoftPlatformTypes.h"
#include "Microsoft/COMPointer.h"
#include <wincodec.h>
#include "Microsoft/HideMicrosoftPlatformTypes.h"
#endif

namespace
{
	constexpr int32 MostBytes = 2 * 1024 * 1024;
	constexpr uint32 MostPixels = 1024;
	constexpr float Patience = 15;
	constexpr int32 BytesPerPixel = 4;
}

void WebPicture::Load(const FString& Url, TFunction<void(UTexture2D*)> Done)
{
	if (!Url.StartsWith(TEXT("https://")))
	{
		Done(nullptr);
		return;
	}
	const TSharedRef<IHttpRequest> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("GET"));
	Request->SetTimeout(Patience);
	Request->OnProcessRequestComplete().BindLambda([Done = MoveTemp(Done)](FHttpRequestPtr, FHttpResponsePtr Answer, bool bWorked)
	{
		const bool bGood = bWorked && Answer.IsValid() && Answer->GetResponseCode() == EHttpResponseCodes::Ok && Answer->GetContent().Num() <= MostBytes;
		Done(bGood ? Read(Answer->GetContent()) : nullptr);
	});
	Request->ProcessRequest();
}

UTexture2D* WebPicture::Read(const TArray<uint8>& File)
{
#if PLATFORM_WINDOWS
	TComPtr<IWICImagingFactory> Factory;
	TComPtr<IWICStream> Stream;
	TComPtr<IWICBitmapDecoder> Decoder;
	TComPtr<IWICBitmapFrameDecode> Frame;
	TComPtr<IWICFormatConverter> Pixels;
	uint32 Width = 0;
	uint32 Height = 0;
	const bool bGood = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&Factory)))
		&& SUCCEEDED(Factory->CreateStream(&Stream))
		&& SUCCEEDED(Stream->InitializeFromMemory(const_cast<uint8*>(File.GetData()), File.Num()))
		&& SUCCEEDED(Factory->CreateDecoderFromStream(Stream, nullptr, WICDecodeMetadataCacheOnDemand, &Decoder))
		&& SUCCEEDED(Decoder->GetFrame(0, &Frame))
		&& SUCCEEDED(Factory->CreateFormatConverter(&Pixels))
		&& SUCCEEDED(Pixels->Initialize(Frame, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))
		&& SUCCEEDED(Pixels->GetSize(&Width, &Height));
	if (!bGood || Width == 0 || Height == 0 || Width > MostPixels || Height > MostPixels)
	{
		return nullptr;
	}
	TArray<uint8> Data;
	Data.SetNumUninitialized(Width * Height * BytesPerPixel);
	if (FAILED(Pixels->CopyPixels(nullptr, Width * BytesPerPixel, Data.Num(), Data.GetData())))
	{
		return nullptr;
	}
	return UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, NAME_None, Data);
#else
	return nullptr;
#endif
}
