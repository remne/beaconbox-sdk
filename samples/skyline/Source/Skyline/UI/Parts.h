// Copyright Remne Technologies AB.

#pragma once

#include "Brushes/SlateColorBrush.h"
#include "Styling/SlateTypes.h"
#include "UI/Look.h"
#include "Widgets/SCompoundWidget.h"

/** A line of text, or other content, that can be pressed. It has a soft background under the mouse and with the keyboard or gamepad on it, and the accent color while it is chosen. */
class SMenuButton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuButton) : _Height(40), _IsChosen(false), _IsSwitch(false) {}
		SLATE_ATTRIBUTE(FText, Text)
		SLATE_ARGUMENT(float, Height)
		/** Whether what it opens is open, or what it switches is on. */
		SLATE_ATTRIBUTE(bool, IsChosen)
		/** Shows a box that is filled while it is chosen, for something to turn on and off. */
		SLATE_ARGUMENT(bool, IsSwitch)
		SLATE_EVENT(FSimpleDelegate, OnPressed)
		/** Instead of the text. */
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const ULook& Look);

	/** What the keyboard goes to. */
	TSharedPtr<SWidget> GetFocusWidget() const { return Button; }

private:
	/** Whether the mouse, keyboard or gamepad is on it. */
	bool IsPointedAt() const;
	/** What shows beside the text whether it is chosen. */
	TSharedRef<SWidget> MakeMark(bool bSwitch, float Height) const;

	FButtonStyle Style;
	TAttribute<bool> IsChosen;
	TSharedPtr<SWidget> Button;
};

/** Small pieces that all screens are made of. */
namespace Parts
{
	/** A dark surface behind text. */
	const FSlateBrush* PanelBrush();
	const FSlateBrush* WhiteBrush();

	TSharedRef<SWidget> Heading(const ULook& Look, const TAttribute<FText>& Text, float Height = 56);
	TSharedRef<SWidget> Line(const ULook& Look, const TAttribute<FText>& Text, float Height = 28, const FSlateColor& Color = ULook::Bright);
	/** For a field to type in. The field keeps a pointer to it. */
	FEditableTextBoxStyle TextBoxStyle(const ULook& Look);
	/** Minutes, seconds and hundredths. */
	FString TimeText(double Seconds);
	/** Small text that breaks at the width. */
	TSharedRef<SWidget> Note(const ULook& Look, const TAttribute<FText>& Text);
}
