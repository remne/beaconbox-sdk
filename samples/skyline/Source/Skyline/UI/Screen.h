// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SBox;
class SOverlay;
class SVerticalBox;
class ULook;

/** A screen with buttons on the left and the open page on the right. */
class SScreen : public SCompoundWidget
{
public:
	/** The first button, for the keyboard. */
	TSharedPtr<SWidget> GetFocusWidget() const { return First; }

protected:
	/** Puts the empty screen together. Returns its layers, for more on top. */
	SOverlay& Build(const ULook& InLook, const FText& Title, const FText& Below);
	void AddButton(const TAttribute<FText>& Text, TFunction<void()> Pressed, const TAttribute<bool>& IsChosen = false);
	/** A button that opens a page with the same name. */
	void AddPage(const FText& Text, TFunction<TSharedRef<SWidget>()> Make);
	/** Opens the page of AddPage with this name, as its button does. */
	void ShowPage(const FText& Text);

	const ULook* Look = nullptr;

private:
	TSharedPtr<SVerticalBox> Buttons;
	TSharedPtr<SBox> Page;
	TSharedPtr<SWidget> First;
	FText OpenPage;
	/** What each page's button does, by its name. */
	TMap<FString, TFunction<void()>> Openers;
};
