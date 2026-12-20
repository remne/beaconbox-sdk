// Copyright Remne Technologies AB.

#pragma once

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/SCompoundWidget.h"

class AMenuPlayer;
class SBox;
class SVerticalBox;
class ULook;
class UProfile;

/** The main menu: what to do on the left, the open page on the right. */
class SMenuScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, AMenuPlayer& InPlayer);
	virtual ~SMenuScreen() override;

	/** The first button. */
	TSharedPtr<SWidget> GetFocusWidget() const { return First; }

private:
	using FMakePage = TFunction<TSharedRef<SWidget>()>;

	void AddButton(SVerticalBox& Box, const FText& Text, TFunction<void()> Pressed, FName OwnPage = NAME_None);
	void AddPage(SVerticalBox& Box, const FText& Text, FName Name, FMakePage Make);
	/** The player's picture and name. */
	TSharedRef<SWidget> MakeProfile();
	void ShowProfile();

	TWeakObjectPtr<AMenuPlayer> Player;
	TWeakObjectPtr<UProfile> Profile;
	const ULook* Look = nullptr;
	TSharedPtr<SWidget> First;
	TSharedPtr<SBox> Page;
	FName OpenPage;

	TSharedPtr<SBox> Picture;
	FSlateRoundedBoxBrush PictureBrush{ FLinearColor::White, 0.f };
	FDelegateHandle ProfileChanged;
};
