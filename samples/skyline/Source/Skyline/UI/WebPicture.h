// Copyright Remne Technologies AB.

#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/** Pictures from the web. */
namespace WebPicture
{
	/**
	 * Loads a picture from an https address. Calls Done on the game thread,
	 * with null if there is no picture. BeaconBox sends WebP, which Unreal
	 * cannot read, so Windows does it.
	 */
	void Load(const FString& Url, TFunction<void(UTexture2D*)> Done);

	/** A picture from the bytes of its file, or null. */
	UTexture2D* Read(const TArray<uint8>& File);
}
