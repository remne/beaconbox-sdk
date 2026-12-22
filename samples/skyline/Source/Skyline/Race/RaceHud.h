// Copyright Remne Technologies AB.

#pragma once

#include "GameFramework/HUD.h"
#include "RaceHud.generated.h"

class ARaceState;
class ARunner;
class ARunnerState;
class UFont;

/** Time, place, gates, speed, the countdown and the results. */
UCLASS()
class SKYLINE_API ARaceHud : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** How a text is drawn. Sizes and places are for a screen 1080 high. */
	struct FStyle
	{
		const UFont* Font = nullptr;
		float Height = 30;
		FLinearColor Color = FLinearColor::White;
		/** 0 puts the left end at X, 0.5 the middle, 1 the right end. */
		float Anchor = 0;
		/** Digits of the same width, so that running numbers stand still. */
		bool bSteadyDigits = false;
		/** Grows the text around its middle, for animations. */
		float Zoom = 1;
	};

	/** Draws a text and returns its width. Y is its middle. */
	float Write(const FString& Text, float X, float Y, const FStyle& Style);
	void Fill(const FLinearColor& Color, float X, float Y, float Width, float Height);

	void DrawProgress(const ARaceState& Race, ARunnerState& Me);
	void DrawSpeed(const ARunner& Runner);
	/** The course's name, over the flight. */
	void DrawTitle();
	/** The time, over the replay of the finish. */
	void DrawFinish(const ARunnerState& Me);
	/** Dark bars at the top and the bottom, as in a film. */
	void DrawBars();
	/** The other runners' names above them. */
	void DrawNames(const ARunner& Mine);
	void DrawPhase(const ARaceState& Race, const ARunnerState& Me);
	void DrawResults(const ARaceState& Race, const ARunnerState& Me);
	/** For a player who hosts: a friend got no answer from this game. */
	void DrawUnreachable();

	UFUNCTION()
	void HostUnreachable();

	/** Fonts, from ULook. */
	const UFont* Display = nullptr;
	const UFont* Label = nullptr;

	/** Pixels of the screen for one of the layout. */
	float Unit = 1;
	float Wide = 1920;
	/** The speed as shown, which follows the real one softly. */
	float ShownSpeed = 0;
	/** When the notice for the host goes away, in real seconds. */
	double UnreachableUntil = 0;
};
