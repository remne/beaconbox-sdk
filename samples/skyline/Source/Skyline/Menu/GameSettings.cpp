// Copyright Remne Technologies AB.

#include "Menu/GameSettings.h"

#include "AudioDevice.h"
#include "Engine/World.h"
#include "Scalability.h"

namespace
{
	constexpr int32 Epic = 3;
	constexpr int32 FullVolume = 100;
	/** Of the screen, for a window. */
	constexpr double WindowShare = 2.0 / 3;
}

UGameSettings& UGameSettings::Get()
{
	return *CastChecked<UGameSettings>(GetGameUserSettings());
}

void UGameSettings::Start(const UWorld& World)
{
	SetVolume(World, Volume);
	// In the editor the quality is the editor's own.
	if (!bHasQuality && !GIsEditor)
	{
		RunHardwareBenchmark();
		// It rates each kind of effect. The weakest one decides, so that the page can show one level.
		SetQuality(FMath::Min(ScalabilityQuality.GetMinQualityLevel(), Epic));
	}
}

void UGameSettings::SetQuality(int32 Level)
{
	bHasQuality = true;
	SetOverallScalabilityLevel(FMath::Clamp(Level, 0, Epic));
	ApplyNonResolutionSettings();
	SaveSettings();
}

void UGameSettings::SetFullScreen(bool bFull)
{
	const FIntPoint Screen = GetDesktopResolution();
	SetFullscreenMode(bFull ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	SetScreenResolution(bFull ? Screen : FIntPoint(FMath::RoundToInt32(Screen.X * WindowShare), FMath::RoundToInt32(Screen.Y * WindowShare)));
	ApplyResolutionSettings(false);
	ConfirmVideoMode();
	SaveSettings();
}

void UGameSettings::SetVolume(const UWorld& World, int32 NewVolume)
{
	const int32 Before = Volume;
	Volume = FMath::Clamp(NewVolume, 0, FullVolume);
	if (FAudioDevice* Device = World.GetAudioDeviceRaw())
	{
		Device->SetTransientPrimaryVolume(static_cast<float>(Volume) / FullVolume);
	}
	if (Volume != Before)
	{
		SaveSettings();
	}
}
