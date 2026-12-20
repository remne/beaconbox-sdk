// Copyright Remne Technologies AB.

#include "UI/Parts.h"

#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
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
	TSharedRef<SWidget> Content = Arguments._Content.Widget;
	if (Content == SNullWidget::NullWidget)
	{
		Content = SNew(STextBlock)
			.Text(Arguments._Text)
			.Font(Look.LabelFont(Height))
			.ColorAndOpacity_Lambda([this] { return FSlateColor(IsLit() ? ULook::Accent : ULook::Bright); });
	}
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
			+ SHorizontalBox::Slot().FillWidth(1).Padding(18, Height * 0.2f)
			[
				Content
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
	static const FSlateColorBrush Brush(FLinearColor(0.002f, 0.008f, 0.02f, 0.88f));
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

FEditableTextBoxStyle Parts::TextBoxStyle(const ULook& Look)
{
	constexpr float Height = 26;
	const FSlateColorBrush Field(FLinearColor(ULook::Quiet.R, ULook::Quiet.G, ULook::Quiet.B, 0.12f));
	FEditableTextBoxStyle Style = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
	Style.SetBackgroundImageNormal(Field).SetBackgroundImageHovered(Field).SetBackgroundImageFocused(Field);
	Style.SetForegroundColor(ULook::Bright).SetFocusedForegroundColor(ULook::Bright);
	Style.SetPadding(FMargin(14, 8));
	Style.TextStyle.SetFont(Look.LabelFont(Height)).SetColorAndOpacity(ULook::Bright);
	return Style;
}

FString Parts::TimeText(double Seconds)
{
	const int32 Hundredths = FMath::FloorToInt32(Seconds * 100);
	return FString::Printf(TEXT("%d:%02d.%02d"), Hundredths / 6000, Hundredths / 100 % 60, Hundredths % 100);
}

TSharedRef<SWidget> Parts::Note(const ULook& Look, const TAttribute<FText>& Text)
{
	return SNew(STextBlock).Text(Text).Font(Look.LabelFont(24)).ColorAndOpacity(ULook::Quiet).AutoWrapText(true);
}
