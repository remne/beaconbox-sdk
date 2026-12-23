// Copyright Remne Technologies AB.

#include "UI/Screen.h"

#include "UI/Parts.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace
{
	constexpr float Margin = 72;
	constexpr float MenuWidth = 520;
	constexpr float PageWidth = 1120;
	constexpr float PageTop = 160;
}

SOverlay& SScreen::Build(const ULook& InLook, const FText& Title, const FText& Below)
{
	Look = &InLook;
	TSharedPtr<SOverlay> Layers;
	ChildSlot
	[
		SAssignNew(Layers, SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left)
		[
			SNew(SBox).WidthOverride(MenuWidth)
			[
				SNew(SBorder).BorderImage(Parts::PanelBrush()).Padding(FMargin(Margin, Margin, 24, Margin))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Parts::Heading(InLook, Title, 96) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 56)[ Parts::Line(InLook, Below, 24, ULook::Quiet) ]
					+ SVerticalBox::Slot().FillHeight(1)[ SAssignNew(Buttons, SVerticalBox) ]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(Margin, PageTop, Margin, Margin)
		[
			SAssignNew(Page, SBox).WidthOverride(PageWidth)
		]
	];
	return *Layers;
}

void SScreen::AddButton(const TAttribute<FText>& Text, TFunction<void()> Pressed, const TAttribute<bool>& IsChosen)
{
	TSharedPtr<SMenuButton> Button;
	Buttons->AddSlot().AutoHeight().Padding(0, 4)
	[
		SAssignNew(Button, SMenuButton, *Look).Text(Text).IsChosen(IsChosen).OnPressed_Lambda(MoveTemp(Pressed))
	];
	if (!First.IsValid())
	{
		First = Button->GetFocusWidget();
	}
}

void SScreen::AddPage(const FText& Text, TFunction<TSharedRef<SWidget>()> Make)
{
	const auto Open = [this, Text, Make = MoveTemp(Make)]
	{
		OpenPage = Text;
		Page->SetContent(
			SNew(SBorder).BorderImage(Parts::PanelBrush()).Padding(48)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 28)[ Parts::Heading(*Look, Text) ]
				+ SVerticalBox::Slot().FillHeight(1)[ Make() ]
			]);
	};
	Openers.Add(Text.ToString(), Open);
	AddButton(Text, Open, TAttribute<bool>::CreateLambda([this, Text] { return OpenPage.EqualTo(Text); }));
}

void SScreen::ShowPage(const FText& Text)
{
	if (const TFunction<void()>* Open = Openers.Find(Text.ToString()))
	{
		(*Open)();
	}
}
