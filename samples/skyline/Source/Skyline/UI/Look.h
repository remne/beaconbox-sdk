// Copyright Remne Technologies AB.

#pragma once

#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Look.generated.h"

class UFontFace;
class USoundBase;

/** The fonts and colors of everything on the screen. */
UCLASS()
class SKYLINE_API ULook : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	ULook();

	static ULook& Get(const UObject& Context);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Large numbers and headings. */
	const UFont* GetDisplay() const { return Display; }
	/** Labels and names. */
	const UFont* GetLabel() const { return Label; }

	/** For Slate, with the height in pixels of a screen 1080 high. */
	FSlateFontInfo DisplayFont(float Height) const { return FSlateFontInfo(Display, Height * PointsPerPixel); }
	FSlateFontInfo LabelFont(float Height) const { return FSlateFontInfo(Label, Height * PointsPerPixel); }

	USoundBase* GetButtonSound() const { return ButtonSound; }

	/** Slate counts font sizes in points: 72 to the inch, with 96 pixels to the inch. */
	static constexpr float PointsPerPixel = 0.75f;

	static inline const FLinearColor Bright{ 1, 1, 1 };
	static inline const FLinearColor Quiet{ 0.62f, 0.78f, 0.95f, 0.85f };
	static inline const FLinearColor Accent{ 0.05f, 0.75f, 1 };
	static inline const FLinearColor Hot{ 1, 0.12f, 0.5f };
	static inline const FLinearColor Empty{ 0.5f, 0.7f, 0.9f, 0.18f };
	static inline const FLinearColor Shadow{ 0, 0.01f, 0.03f, 0.55f };
	static inline const FLinearColor Panel{ 0, 0.01f, 0.03f, 0.6f };

private:
	UPROPERTY()
	TObjectPtr<UFontFace> DisplayFace;
	UPROPERTY()
	TObjectPtr<UFontFace> LabelFace;
	UPROPERTY()
	TObjectPtr<UFont> Display;
	UPROPERTY()
	TObjectPtr<UFont> Label;
	UPROPERTY()
	TObjectPtr<USoundBase> ButtonSound;
};
