// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/GameUserSettings.h"
#include "GameSettings.generated.h"

class UWorld;

/** The player's settings on this PC. DefaultEngine.ini tells Unreal to use this class. */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class SKYLINE_API UGameSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static UGameSettings& Get();

	/** Sets the volume and, at the very first start, the quality that suits the PC. */
	void Start(const UWorld& World);

	/** From 0, low, to 3, epic. */
	void SetQuality(int32 Level);

	bool IsFullScreen() const { return GetFullscreenMode() != EWindowMode::Windowed; }
	void SetFullScreen(bool bFull);

	/** From 0 to 100. */
	int32 GetVolume() const { return Volume; }
	void SetVolume(const UWorld& World, int32 NewVolume);

private:
	UPROPERTY(Config)
	int32 Volume = 100;
	/** Whether a quality was found or chosen. */
	UPROPERTY(Config)
	bool bHasQuality = false;
};
