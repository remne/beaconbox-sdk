// Copyright Remne Technologies AB.

#include "Menu/MenuScreen.h"

#include "BeaconBox/Joining.h"
#include "BeaconBox/Lobby.h"
#include "BeaconBox/Profile.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Menu/CareerPage.h"
#include "Menu/CoursesPage.h"
#include "Menu/FriendsPage.h"
#include "Menu/GhostsPage.h"
#include "Menu/JoinNotice.h"
#include "Menu/LeaderboardPage.h"
#include "Menu/LobbyPage.h"
#include "Menu/MenuMode.h"
#include "Menu/ServersPage.h"
#include "Menu/SettingsPage.h"
#include "UI/Parts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	constexpr float Margin = 72;
	constexpr float PictureSize = 72;
}

void SMenuScreen::Construct(const FArguments& Arguments, AMenuPlayer& InPlayer)
{
	Player = &InPlayer;
	const UGameInstance& Game = *InPlayer.GetGameInstance();
	Profile = Game.GetSubsystem<UProfile>();
	UJoining& Joining = *Game.GetSubsystem<UJoining>();

	SOverlay& Layers = Build(ULook::Get(InPlayer), LOCTEXT("Title", "SKYLINE"), LOCTEXT("Below", "RACE ABOVE THE CLOUDS"));
	AddPage(LOCTEXT("RaceAlone", "RACE ALONE"), [this, &InPlayer] { return SNew(SCoursesPage, InPlayer, *Look); });
	AddPage(LOCTEXT("Servers", "SERVERS"), [this, &Game] { return SNew(SServersPage, Game, *Look); });
	AddPage(LOCTEXT("Friends", "FRIENDS"), [this, &Game] { return SNew(SFriendsPage, Game, *Look); });
	AddPage(LobbyTitle(), [this, &Game] { return SNew(SLobbyPage, Game, *Look); });
	AddPage(LOCTEXT("Leaderboard", "LEADERBOARD"), [this, &Game] { return SNew(SLeaderboardPage, Game, *Look); });
	AddPage(LOCTEXT("Ghosts", "GHOSTS"), [this, &Game] { return SNew(SGhostsPage, Game, *Look); });
	AddPage(LOCTEXT("Career", "CAREER"), [this, &Game] { return SNew(SCareerPage, Game, *Look); });
	AddPage(LOCTEXT("Settings", "SETTINGS"), [this, &InPlayer] { return SNew(SSettingsPage, *InPlayer.GetWorld(), *Look); });
	AddButton(LOCTEXT("Quit", "QUIT"), [this] { UKismetSystemLibrary::QuitGame(Player.Get(), Player.Get(), EQuitPreference::Quit, false); });

	Layers.AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Margin, 48)[ MakeProfile() ];
	Layers.AddSlot()[ SNew(SJoinNotice, Joining, *Look) ];

	ProfileChanged = Profile->OnChanged.AddSP(this, &SMenuScreen::ShowProfile);
	ShowProfile();
	// A player in a lobby, or who comes into one, sees it.
	Lobby = Game.GetSubsystem<ULobby>();
	LobbyEntered = Lobby->OnEntered.AddLambda([this] { ShowPage(LobbyTitle()); });
	if (Lobby->IsIn())
	{
		ShowPage(LobbyTitle());
	}
	Joining.TakeRequest();
}

SMenuScreen::~SMenuScreen()
{
	if (Profile.IsValid())
	{
		Profile->OnChanged.Remove(ProfileChanged);
	}
	if (Lobby.IsValid())
	{
		Lobby->OnEntered.Remove(LobbyEntered);
	}
}

FText SMenuScreen::LobbyTitle()
{
	return LOCTEXT("Lobby", "LOBBY");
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
