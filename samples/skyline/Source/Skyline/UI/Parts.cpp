// Copyright Remne Technologies AB.

#include "UI/Parts.h"

#include "Sound/SoundBase.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SMenuButton::Construct(const FArguments& Arguments, const ULook& Look)
{
	IsChosen = Arguments._IsChosen;
	const FSlateNoResource Nothing;
	Style.SetNormal(Nothing).SetHovered(Nothing).SetPressed(Nothing).SetDisabled(Nothing);
	Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
	FSlateSound Sound;
	Sound.SetResourceObject(Look.GetButtonSound());
	Style.SetPressedSound(Sound);

	const FSimpleDelegate OnPressed = Arguments._OnPressed;
	const float Height = Arguments._Height;
	SetCursor(EMouseCursor::Hand);
	ChildSlot
	[
		SAssignNew(Button, SButton)
		.ButtonStyle(&Style)
		.OnClicked_Lambda([OnPressed]
		{
			OnPressed.ExecuteIfBound();
			return FReply::Handled();
		})
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(6)
				[
					SNew(SBorder).BorderImage(Parts::WhiteBrush())
					.BorderBackgroundColor_Lambda([this] { return FSlateColor(IsLit() ? ULook::Accent : FLinearColor::Transparent); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(18, Height * 0.2f)
			[
				SNew(STextBlock)
				.Text(Arguments._Text)
				.Font(Look.LabelFont(Height))
				.ColorAndOpacity_Lambda([this] { return FSlateColor(IsLit() ? ULook::Accent : ULook::Bright); })
			]
		]
	];
}

bool SMenuButton::IsLit() const
{
	return IsChosen.Get() || (Button.IsValid() && (Button->IsHovered() || Button->HasKeyboardFocus()));
}

const FSlateBrush* Parts::PanelBrush()
{
	static const FSlateColorBrush Brush(FLinearColor(0.002f, 0.008f, 0.02f, 0.78f));
	return &Brush;
}

const FSlateBrush* Parts::WhiteBrush()
{
	static const FSlateColorBrush Brush(FLinearColor::White);
	return &Brush;
}

TSharedRef<SWidget> Parts::Heading(const ULook& Look, const TAttribute<FText>& Text, float Height)
{
	return SNew(STextBlock).Text(Text).Font(Look.DisplayFont(Height)).ColorAndOpacity(ULook::Bright);
}

TSharedRef<SWidget> Parts::Line(const ULook& Look, const TAttribute<FText>& Text, float Height, const FSlateColor& Color)
{
	return SNew(STextBlock).Text(Text).Font(Look.LabelFont(Height)).ColorAndOpacity(Color);
}

TSharedRef<SWidget> Parts::Note(const ULook& Look, const TAttribute<FText>& Text)
{
	return SNew(STextBlock).Text(Text).Font(Look.LabelFont(24)).ColorAndOpacity(ULook::Quiet).AutoWrapText(true);
}
