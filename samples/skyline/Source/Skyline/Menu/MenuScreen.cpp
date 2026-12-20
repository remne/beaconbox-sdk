// Copyright Remne Technologies AB.

#include "Menu/MenuScreen.h"

#include "BeaconBox/Joining.h"
#include "BeaconBox/Profile.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Menu/JoinNotice.h"
#include "Menu/MenuMode.h"
#include "Menu/ServersPage.h"
#include "UI/Parts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float Margin = 72;
	constexpr float MenuWidth = 520;
	constexpr float PageWidth = 1120;
	constexpr float PictureSize = 72;
}

void SMenuScreen::Construct(const FArguments& Arguments, AMenuPlayer& InPlayer)
{
	Player = &InPlayer;
	Look = &ULook::Get(InPlayer);
	Profile = InPlayer.GetGameInstance()->GetSubsystem<UProfile>();

	const UGameInstance& Game = *InPlayer.GetGameInstance();
	UJoining& Joining = *Game.GetSubsystem<UJoining>();
	const TSharedRef<SVerticalBox> Buttons = SNew(SVerticalBox);
	AddButton(*Buttons, LOCTEXT("RaceAlone", "RACE ALONE"), [this] { AMenuMode::StartRace(*Player); });
	AddPage(*Buttons, LOCTEXT("Servers", "SERVERS"), TEXT("Servers"), [this, &Game] { return SNew(SServersPage, Game, *Look); });
	AddButton(*Buttons, LOCTEXT("Quit", "QUIT"), [this] { UKismetSystemLibrary::QuitGame(Player.Get(), Player.Get(), EQuitPreference::Quit, false); });

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left)
		[
			SNew(SBox).WidthOverride(MenuWidth)
			[
				SNew(SBorder).BorderImage(Parts::PanelBrush()).Padding(FMargin(Margin, Margin, 24, Margin))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Parts::Heading(*Look, LOCTEXT("Title", "SKYLINE"), 96) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 56)[ Parts::Line(*Look, LOCTEXT("Below", "RACE ABOVE THE CLOUDS"), 24, ULook::Quiet) ]
					+ SVerticalBox::Slot().FillHeight(1)[ Buttons ]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Margin, 48)
		[
			MakeProfile()
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(Margin, 160, Margin, Margin)
		[
			SAssignNew(Page, SBox).WidthOverride(PageWidth)
		]
		+ SOverlay::Slot()
		[
			SNew(SJoinNotice, Joining, *Look)
		]
	];

	ProfileChanged = Profile->OnChanged.AddSP(this, &SMenuScreen::ShowProfile);
	ShowProfile();
	Joining.TakeRequest();
}

SMenuScreen::~SMenuScreen()
{
	if (Profile.IsValid())
	{
		Profile->OnChanged.Remove(ProfileChanged);
	}
}

void SMenuScreen::AddButton(SVerticalBox& Box, const FText& Text, TFunction<void()> Pressed, FName OwnPage)
{
	TSharedPtr<SMenuButton> Button;
	Box.AddSlot().AutoHeight().Padding(0, 4)
	[
		SAssignNew(Button, SMenuButton, *Look)
		.Text(Text)
		.IsChosen_Lambda([this, OwnPage] { return !OwnPage.IsNone() && OwnPage == OpenPage; })
		.OnPressed_Lambda([this, Pressed = MoveTemp(Pressed)]
		{
			if (Player.IsValid())
			{
				Pressed();
			}
		})
	];
	if (!First.IsValid())
	{
		First = Button->GetFocusWidget();
	}
}

void SMenuScreen::AddPage(SVerticalBox& Box, const FText& Text, FName Name, FMakePage Make)
{
	AddButton(Box, Text, [this, Name, Text, Make = MoveTemp(Make)]
	{
		OpenPage = Name;
		Page->SetContent(
			SNew(SBorder).BorderImage(Parts::PanelBrush()).Padding(48)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 28)[ Parts::Heading(*Look, Text) ]
				+ SVerticalBox::Slot().FillHeight(1)[ Make() ]
			]);
	}, Name);
}

TSharedRef<SWidget> SMenuScreen::MakeProfile()
{
	const auto Name = [this] { return FText::FromString(Profile.IsValid() ? Profile->GetName() : FString()); };
	const auto Status = [this]
	{
		return Profile.IsValid() && Profile->IsSignedIn()
			? LOCTEXT("SignedIn", "PLAYING WITH BEACONBOX")
			: LOCTEXT("SignedOut", "START SKYLINE FROM BEACONBOX TO PLAY WITH OTHERS");
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 20, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ Parts::Line(*Look, TAttribute<FText>::CreateLambda(Name), 36) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ Parts::Line(*Look, TAttribute<FText>::CreateLambda(Status), 20, ULook::Quiet) ]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SAssignNew(Picture, SBox).WidthOverride(PictureSize).HeightOverride(PictureSize)
		];
}

void SMenuScreen::ShowProfile()
{
	UTexture2D* Loaded = Profile->GetPicture();
	PictureBrush = FSlateRoundedBoxBrush(Loaded != nullptr ? FLinearColor::White : ULook::Accent * 0.35f, PictureSize / 2, FLinearColor(ULook::Accent), 2.f);
	PictureBrush.SetResourceObject(Loaded);
	// The first letter of the name until there is a picture.
	Picture->SetContent(
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SImage).Image(&PictureBrush) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			Parts::Heading(*Look, FText::FromString(Loaded != nullptr ? FString() : Profile->GetName().Left(1).ToUpper()), 40)
		]);
}

#undef LOCTEXT_NAMESPACE
