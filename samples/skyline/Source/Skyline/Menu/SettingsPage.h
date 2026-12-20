// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class ULook;
class UWorld;

/** Graphics quality, full screen and volume. */
class SSettingsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSettingsPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UWorld& InWorld, const ULook& InLook);

private:
	/** One of the values that a setting can have. */
	struct FChoice
	{
		FText Text;
		TFunction<bool()> IsChosen;
		TFunction<void()> Choose;
	};

	/** A name with its choices beside it. */
	TSharedRef<SWidget> MakeRow(const FText& Name, const TArray<FChoice>& Choices);

	TWeakObjectPtr<const UWorld> World;
	const ULook* Look = nullptr;
};
