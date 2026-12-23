// Copyright Remne Technologies AB.

#include "Race/RaceHud.h"

#include "BeaconBox/OpenRace.h"
#include "CanvasItem.h"
#include "Course/Courses.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Race/RaceCamera.h"
#include "Race/RaceSeries.h"
#include "Race/RaceState.h"
#include "Rendering/SlateRenderer.h"
#include "Runner/Runner.h"
#include "Runner/RunnerMovement.h"
#include "UI/Parts.h"

namespace
{
	const FLinearColor& Bright = ULook::Bright;
	const FLinearColor& Quiet = ULook::Quiet;
	const FLinearColor& Accent = ULook::Accent;
	const FLinearColor& Hot = ULook::Hot;
	const FLinearColor& Empty = ULook::Empty;
	const FLinearColor& Shadow = ULook::Shadow;
	const FLinearColor& Panel = ULook::Panel;

	constexpr float DesignHeight = 1080;
	constexpr float Margin = 64;
	constexpr double KmhPerSpeed = 0.036;
	constexpr int32 DashSegments = 12;
	constexpr float BarHeight = 96;
	/** Above a runner's middle, and how far away a name is still shown, in cm. */
	constexpr double NameHeight = 120;
	constexpr double NameFar = 9000;
	constexpr double GoSeconds = 0.9;
	/** The countdown's numbers shrink from this size to their own. */
	constexpr float PopZoom = 1.35f;

	FLinearColor Faded(const FLinearColor& Color, float Share)
	{
		return Color.CopyWithNewOpacity(Color.A * Share);
	}
}

void ARaceHud::BeginPlay()
{
	Super::BeginPlay();
	const ULook& Look = ULook::Get(*this);
	Display = Look.GetDisplay();
	Label = Look.GetLabel();
}


void ARaceHud::DrawUnreachable()
{
	const UOpenRace* OpenRace = GetGameInstance()->GetSubsystem<UOpenRace>();
	if (OpenRace != nullptr && OpenRace->IsUnreachable())
	{
		Write(TEXT("A FRIEND COULD NOT REACH YOUR RACE. FORWARD UDP PORTS 7777 AND 7778 IN YOUR ROUTER."), Wide / 2, DesignHeight - 150, { .Font = Label, .Height = 26, .Color = Hot, .Anchor = 0.5f });
	}
}

float ARaceHud::Write(const FString& Text, float X, float Y, const FStyle& Style)
{
	// A growing text has glyphs of its largest size, so that they never stretch.
	const float Largest = Style.Zoom > 1 ? PopZoom : 1;
	const FSlateFontInfo Font(Style.Font, Style.Height * Unit * ULook::PointsPerPixel * Largest);
	const float Scale = Style.Zoom / Largest;
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2D Size = FVector2D(Measure->Measure(Text, Font)) * Scale;

	const auto Draw = [this, &Font, &Style, Scale](const FString& Part, float Left, float Top)
	{
		FCanvasTextItem Item(FVector2D(Left, Top), FText::AsCultureInvariant(Part), Font, Style.Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Item.Scale = FVector2D(Scale);
		Item.EnableShadow(Faded(Shadow, Style.Color.A), FVector2D(0, 2 * Unit));
		Canvas->DrawItem(Item);
	};
	const float Top = Y * Unit - Size.Y / 2;
	if (!Style.bSteadyDigits)
	{
		Draw(Text, X * Unit - Size.X * Style.Anchor, Top);
		return Size.X / Unit;
	}

	const float DigitWidth = Measure->Measure(TEXT("0"), Font).X * Scale;
	const auto WidthOf = [&](TCHAR Character) { return FChar::IsDigit(Character) ? DigitWidth : static_cast<float>(Measure->Measure(FString::Chr(Character), Font).X) * Scale; };
	float Width = 0;
	for (const TCHAR Character : Text)
	{
		Width += WidthOf(Character);
	}
	float Left = X * Unit - Width * Style.Anchor;
	for (const TCHAR Character : Text)
	{
		const FString Part = FString::Chr(Character);
		const float Own = Measure->Measure(Part, Font).X * Scale;
		Draw(Part, Left + (WidthOf(Character) - Own) / 2, Top);
		Left += WidthOf(Character);
	}
	return Width / Unit;
}

void ARaceHud::Fill(const FLinearColor& Color, float X, float Y, float Width, float Height)
{
	// Whole pixels keep the edges sharp.
	const float Left = FMath::RoundToFloat(X * Unit);
	const float Top = FMath::RoundToFloat(Y * Unit);
	FCanvasTileItem Item(FVector2D(Left, Top), FVector2D(FMath::RoundToFloat((X + Width) * Unit) - Left, FMath::RoundToFloat((Y + Height) * Unit) - Top), Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ARaceHud::DrawHUD()
{
	Super::DrawHUD();
	const ARaceState* Race = GetWorld()->GetGameState<ARaceState>();
	const ARunner* Runner = Cast<ARunner>(GetOwningPawn());
	ARunnerState* Me = Runner != nullptr ? Runner->GetPlayerState<ARunnerState>() : nullptr;
	if (Race == nullptr || Me == nullptr || Display == nullptr || !FSlateApplication::IsInitialized())
	{
		return;
	}
	Unit = Canvas->SizeY / DesignHeight;
	Wide = Canvas->SizeX / Unit;
	const ARaceCamera* Camera = Cast<ARaceCamera>(GetOwningPlayerController()->PlayerCameraManager);
	if (Camera != nullptr && Camera->IsFlying())
	{
		DrawTitle();
		return;
	}
	if (Camera != nullptr && Camera->IsReplaying())
	{
		DrawFinish(*Me);
		return;
	}
	DrawNames(*Runner);
	DrawProgress(*Race, *Me);
	DrawSpeed(*Runner);
	DrawPhase(*Race, *Me);
	DrawUnreachable();
}

void ARaceHud::DrawProgress(const ARaceState& Race, ARunnerState& Me)
{
	const double Time = Me.HasFinished() ? Me.FinishTime : Race.GetRaceTime();
	Write(Parts::TimeText(Time), Wide / 2, 84, { .Font = Display, .Height = 68, .Anchor = 0.5f, .bSteadyDigits = true });

	const TArray<ARunnerState*> Ranking = Race.GetRanking();
	float Y = 84;
	// Alone there is no place to show.
	if (Ranking.Num() > 1)
	{
		const float Width = Write(FString::FromInt(Ranking.Find(&Me) + 1), Margin, Y, { .Font = Display, .Height = 92 });
		Write(FString::Printf(TEXT("/ %d"), Ranking.Num()), Margin + Width + 12, Y + 14, { .Font = Label, .Height = 36, .Color = Quiet });
		Y += 72;
	}

	// One mark for each gate.
	const int32 Gates = Race.GetCheckpoints().Num();
	Write(TEXT("GATE"), Margin, Y, { .Font = Label, .Height = 24, .Color = Quiet });
	for (int32 Gate = 0; Gate < Gates; ++Gate)
	{
		Fill(Gate < Me.Checkpoint ? Accent : Empty, Margin + 34 * Gate, Y + 24, 28, 6);
	}
}

void ARaceHud::DrawSpeed(const ARunner& Runner)
{
	const URunnerMovement& Movement = *Runner.GetRunnerMovement();
	ShownSpeed = FMath::FInterpTo(ShownSpeed, static_cast<float>(Movement.GetRollSpeed() * KmhPerSpeed), RenderDelta, 14);
	const float Right = Wide - Margin;
	const FLinearColor Color = FMath::Lerp(Bright, Accent, Movement.IsDashing() ? 1.f : 0.f);
	Write(FString::FromInt(FMath::RoundToInt32(ShownSpeed)), Right - 84, 942, { .Font = Display, .Height = 116, .Color = Color, .Anchor = 1, .bSteadyDigits = true });
	Write(TEXT("KM/H"), Right, 966, { .Font = Label, .Height = 28, .Color = Quiet, .Anchor = 1 });

	const float Charge = Movement.DashCharge() * DashSegments;
	const float Step = 24;
	const float Left = Right - Step * DashSegments + 4;
	Write(TEXT("DASH"), Left - 16, 1019, { .Font = Label, .Height = 22, .Color = Charge < DashSegments ? Quiet : Accent, .Anchor = 1 });
	for (int32 Segment = 0; Segment < DashSegments; ++Segment)
	{
		const float Filled = FMath::Clamp(Charge - Segment, 0.f, 1.f);
		Fill(FMath::Lerp(Empty, Charge < DashSegments ? Quiet : Accent, Filled), Left + Step * Segment, 1014, Step - 4, 10);
	}
}

void ARaceHud::DrawBars()
{
	Fill(FLinearColor::Black, 0, 0, Wide, BarHeight);
	Fill(FLinearColor::Black, 0, DesignHeight - BarHeight, Wide, BarHeight);
	Write(TEXT("JUMP TO SKIP"), Wide - Margin, DesignHeight - BarHeight / 2, { .Font = Label, .Height = 26, .Color = Quiet, .Anchor = 1 });
}

void ARaceHud::DrawTitle()
{
	DrawBars();
	const FString Course = Courses::Of(*GetWorld()).Name.ToUpper();
	Fill(Panel, Margin, 770, 740, 180);
	Fill(Accent, Margin, 770, 8, 180);
	Write(Course, Margin + 36, 838, { .Font = Display, .Height = 104 });
	Write(FString::Printf(TEXT("%d GATES"), GetWorld()->GetGameState<ARaceState>()->GetCheckpoints().Num()), Margin + 40, 912, { .Font = Label, .Height = 34, .Color = Quiet });
}

void ARaceHud::DrawFinish(const ARunnerState& Me)
{
	DrawBars();
	Fill(Panel, Margin, 770, 480, 180);
	Fill(Hot, Margin, 770, 8, 180);
	Write(TEXT("FINISH"), Margin + 40, 826, { .Font = Label, .Height = 40, .Color = Quiet });
	Write(Parts::TimeText(Me.FinishTime), Margin + 36, 892, { .Font = Display, .Height = 104 });
}

void ARaceHud::DrawNames(const ARunner& Mine)
{
	for (TActorIterator<ARunner> Runner(GetWorld()); Runner; ++Runner)
	{
		const ARunnerState* State = Runner->GetPlayerState<ARunnerState>();
		const double Distance = FVector::Dist(Runner->GetActorLocation(), Mine.GetActorLocation());
		if (*Runner == &Mine || State == nullptr || Distance > NameFar)
		{
			continue;
		}
		// Z is 0 behind the camera.
		const FVector Place = Project(Runner->GetActorLocation() + FVector(0, 0, NameHeight));
		if (Place.Z > 0)
		{
			const float Share = static_cast<float>(1 - Distance / NameFar);
			const FLinearColor Color = FMath::Lerp(State->GetColor(), Bright, 0.5f);
			Write(State->GetPlayerName(), Place.X / Unit, Place.Y / Unit, { .Font = Label, .Height = FMath::Lerp(20.f, 32.f, Share), .Color = Faded(Color, FMath::Min(1.f, Share * 3)), .Anchor = 0.5f });
		}
	}
}

void ARaceHud::DrawPhase(const ARaceState& Race, const ARunnerState& Me)
{
	const double Left = Race.GetPhaseEnd() - Race.GetServerWorldTimeSeconds();
	const auto Pop = [this](const FString& Text, float Age, const FLinearColor& Color)
	{
		// In fast, then still, then gone.
		const float Zoom = FMath::Lerp(PopZoom, 1.f, FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Age / 0.25f, 0.f, 1.f), 3.f));
		const float Seen = FMath::Min(FMath::Clamp(Age / 0.08f, 0.f, 1.f), FMath::Clamp((1 - Age) / 0.3f, 0.f, 1.f));
		Write(Text, Wide / 2, 430, { .Font = Display, .Height = 300, .Color = Faded(Color, Seen), .Anchor = 0.5f, .Zoom = Zoom });
	};
	switch (Race.GetPhase())
	{
	case ERacePhase::Gathering:
	case ERacePhase::Flyover:
		if (Left > 0)
		{
			Write(FString::Printf(TEXT("THE RACE STARTS IN %d"), FMath::CeilToInt32(Left)), Wide / 2, 220, { .Font = Label, .Height = 44, .Anchor = 0.5f });
		}
		break;
	case ERacePhase::Countdown:
		if (Left > 0)
		{
			const int32 Number = FMath::CeilToInt32(Left);
			Pop(FString::FromInt(Number), static_cast<float>(Number - Left), Bright);
		}
		break;
	case ERacePhase::Racing:
		if (Race.GetRaceTime() < GoSeconds)
		{
			Pop(TEXT("GO"), static_cast<float>(Race.GetRaceTime() / GoSeconds), Accent);
		}
		break;
	case ERacePhase::Results:
		DrawResults(Race, Me);
		break;
	}
}

void ARaceHud::DrawResults(const ARaceState& Race, const ARunnerState& Me)
{
	constexpr float Width = 860;
	constexpr float Row = 62;
	const TArray<ARunnerState*> Ranking = Race.GetRanking();
	const float Left = (Wide - Width) / 2;
	const float Top = 230;
	Fill(Panel, Left, Top, Width, 150 + Row * Ranking.Num());
	Fill(Accent, Left, Top, Width, 4);
	Write(TEXT("RESULTS"), Left + 40, Top + 62, { .Font = Display, .Height = 60 });
	const bool bSeries = Race.GetSeriesRaces() > 0;
	if (bSeries)
	{
		// A lobby's series: the race, and the points of the teams or runners so far.
		FString Standing = FString::Printf(TEXT("RACE %d OF %d"), Race.GetSeriesRace(), Race.GetSeriesRaces());
		const TArray<int32>& Teams = Race.GetTeamPoints();
		if (Teams.Num() == URaceSeries::TeamCount && Ranking.ContainsByPredicate([](const ARunnerState* Runner) { return Runner->Team >= 0; }))
		{
			Standing += FString::Printf(TEXT("   %s %d   %s %d"), *URaceSeries::TeamName(0), Teams[0], *URaceSeries::TeamName(1), Teams[1]);
		}
		Write(Standing, Left + Width - 40, Top + 62, { .Font = Label, .Height = 32, .Color = Quiet, .Anchor = 1 });
	}
	float Y = Top + 150;
	for (int32 Index = 0; Index < Ranking.Num(); ++Index)
	{
		const ARunnerState& Entry = *Ranking[Index];
		const FLinearColor& Color = &Entry == &Me ? Accent : Bright;
		Write(FString::FromInt(Index + 1), Left + 40, Y, { .Font = Display, .Height = 40, .Color = Index == 0 ? Hot : Quiet });
		Write(Entry.GetPlayerName(), Left + 110, Y, { .Font = Label, .Height = 36, .Color = bSeries && Entry.Team >= 0 ? Entry.GetColor() : Color });
		if (bSeries)
		{
			Write(FString::Printf(TEXT("%d PTS"), Entry.SeriesPoints), Left + Width - 300, Y, { .Font = Label, .Height = 32, .Color = Quiet, .Anchor = 1 });
		}
		Write(Entry.HasFinished() ? Parts::TimeText(Entry.FinishTime) : FString(TEXT("DID NOT FINISH")), Left + Width - 40, Y,
			{ .Font = Display, .Height = 36, .Color = Entry.HasFinished() ? Color : Quiet, .Anchor = 1, .bSteadyDigits = Entry.HasFinished() });
		Y += Row;
	}
}
