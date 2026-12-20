// Copyright Remne Technologies AB.

#pragma once

#include "Brushes/SlateColorBrush.h"
#include "Styling/SlateTypes.h"
#include "UI/Look.h"
#include "Widgets/SCompoundWidget.h"

/** A line of text, or other content, that can be pressed. It lights up under the mouse and with the keyboard or gamepad on it. */
class SMenuButton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenuButton) : _Height(40), _IsChosen(false) {}
		SLATE_ATTRIBUTE(FText, Text)
		SLATE_ARGUMENT(float, Height)
		/** Whether what it opens is open. */
		SLATE_ATTRIBUTE(bool, IsChosen)
		SLATE_EVENT(FSimpleDelegate, OnPressed)
		/** Instead of the text. */
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const ULook& Look);

	/** What the keyboard goes to. */
	TSharedPtr<SWidget> GetFocusWidget() const { return Button; }

private:
	bool IsLit() const;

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
