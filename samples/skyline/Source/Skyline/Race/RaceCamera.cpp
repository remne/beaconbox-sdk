// Copyright Remne Technologies AB.

#include "Race/RaceCamera.h"

#include "Algo/BinarySearch.h"
#include "Algo/MinElement.h"
#include "Course/CoursePieces.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Race/Checkpoint.h"
#include "Race/RaceMode.h"
#include "Race/RaceState.h"
#include "Runner/Runner.h"

namespace
{
	constexpr double FadeIn = 0.35;
	constexpr double FadeOut = 0.25;

	/** Over the course, and looking down to a point this far ahead, in cm. */
	constexpr double FlyHeight = 1600;
	constexpr double FlyAhead = 5500;
	constexpr float FlyView = 95;
	/** At this speed more would smear the whole city. */
	constexpr float FlyBlur = 0.08f;
	/** The path is the middle of this much of the course in both directions. */
	constexpr double SmoothReach = 5000;
	constexpr int32 SmoothSteps = 8;
	/** A flight shorter than this shows nothing, for somebody who joins late. */
	constexpr double ShortestFlight = 3;

	/** Seconds of the race before and after the gate that are shown again. */
	constexpr double ReplayBefore = 1.0;
	constexpr double ReplayAfter = 0.5;
	/** How fast, far from the gate and at the gate. */
	constexpr double ReplaySpeed = 0.6;
	constexpr double ReplaySlowest = 0.14;
	/** It slows down within this time of the gate. */
	constexpr double ReplaySlowing = 0.6;
	/** A little more than the replay needs. */
	constexpr double KeptSeconds = 3;
	/** A longer step, in cm, is a new place and no movement. */
	constexpr double LongestStep = 1000;

	/** Behind the gate, a little to its side and near the ground. */
	const FVector ReplayPlace(1900, -300, 110);
	/** The camera moves this much while it watches. */
	const FVector ReplayMove(-160, 60, 0);
	/** First the whole gate, then close to the robot. */
	constexpr float ReplayViewWide = 62;
	constexpr float ReplayViewClose = 28;
	const FVector ReplayGateMiddle(0, 0, 330);
	/** It turns from the gate to the robot between these times around the crossing. */
	constexpr double ReplayTurnFrom = -0.1;
	constexpr double ReplayTurnTo = 0.35;
	constexpr float ReplayFstop = 1.6f;
	/** The middle of the robot over its axle. */
	const FVector RobotMiddle(0, 0, 45);
}

void ARaceCamera::UpdateCamera(float DeltaTime)
{
	const ARaceState* Race = GetWorld()->GetGameState<ARaceState>();
	ARunner* Runner = PCOwner != nullptr && PCOwner->IsLocalController() ? PCOwner->GetPawn<ARunner>() : nullptr;
	if (Race != nullptr && Runner != nullptr)
	{
		Follow(*Race, *Runner, DeltaTime);
		Fade(DeltaTime);
	}
	else if (View != EView::Runner)
	{
		EndView();
	}
	Super::UpdateCamera(DeltaTime);
}

void ARaceCamera::Follow(const ARaceState& Race, ARunner& Runner, float DeltaTime)
{
	Age += DeltaTime;
	if (Phase != Race.GetPhase())
	{
		Phase = Race.GetPhase();
		if (Phase != ERacePhase::Results)
		{
			ReplayFrom = 0;
			if (View != EView::Runner)
			{
				EndView();
			}
		}
		if (Phase == ERacePhase::Flyover)
		{
			StartFlyover(Race);
		}
	}

	const ARunnerState* State = Runner.GetPlayerState<ARunnerState>();
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bFinishedBefore = bHasFinished;
	bHasFinished = State != nullptr && State->HasFinished();
	if (bHasFinished && !bFinishedBefore)
	{
		ReplayFrom = Now + ReplayAfter;
	}
	if (View == EView::Runner)
	{
		Record(Runner);
	}
	if (ReplayFrom > 0 && Now >= ReplayFrom)
	{
		ReplayFrom = 0;
		StartReplay(Race, Runner);
	}

	if (View == EView::Replay)
	{
		PlayReplay(DeltaTime);
	}
	if (View != EView::Runner && SecondsLeft() <= 0)
	{
		EndView();
	}
}

bool ARaceCamera::Skip()
{
	if (View == EView::Runner)
	{
		return false;
	}
	if (View == EView::Flyover)
	{
		// Alone there is nobody to wait for.
		if (ARaceMode* Mode = GetWorld()->GetAuthGameMode<ARaceMode>())
		{
			Mode->SkipFlyover();
		}
	}
	EndView();
	return true;
}

void ARaceCamera::StartView(EView NewView)
{
	View = NewView;
	Age = 0;
	Black = 1;
	SetGameCameraCutThisFrame();
}

void ARaceCamera::EndView()
{
	if (Double != nullptr)
	{
		Double->Destroy();
		Double = nullptr;
	}
	if (ARunner* Runner = Hidden.Get())
	{
		Runner->GetRobot().SetVisibility(true, true);
	}
	Hidden.Reset();
	Recording.Reset();
	StartView(EView::Runner);
}

double ARaceCamera::SecondsLeft() const
{
	return View == EView::Replay ? (CrossedAt + ReplayAfter - ReplayTime) / ReplaySpeed : Duration - Age;
}

void ARaceCamera::Fade(float DeltaTime)
{
	const bool bWasBlack = Black > 0;
	Black = FMath::Max(0.f, Black - DeltaTime / static_cast<float>(FadeIn));
	if (View != EView::Runner)
	{
		Black = FMath::Max(Black, 1 - static_cast<float>(FMath::Clamp(SecondsLeft() / FadeOut, 0.0, 1.0)));
	}
	if (Black > 0)
	{
		SetManualCameraFade(Black, FLinearColor::Black, false);
	}
	else if (bWasBlack)
	{
		StopCameraFade();
	}
}

void ARaceCamera::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
	Super::UpdateViewTargetInternal(OutVT, DeltaTime);
	if (View == EView::Flyover)
	{
		ShowFlyover(OutVT.POV);
	}
	else if (View == EView::Replay)
	{
		ShowReplay(OutVT.POV);
	}
}

// The flight over the course

void ARaceCamera::StartFlyover(const ARaceState& Race)
{
	FindPath();
	Duration = Race.GetPhaseEnd() - Race.GetServerWorldTimeSeconds();
	if (Duration > ShortestFlight && PathDistance.Num() > 1)
	{
		StartView(EView::Flyover);
	}
}

void ARaceCamera::FindPath()
{
	Path.Reset();
	PathDistance.Reset();
	const TActorIterator<APlayerStart> Start(GetWorld());
	if (!Start)
	{
		return;
	}
	TArray<const ACoursePiece*> Pieces;
	for (TActorIterator<ACoursePiece> Piece(GetWorld()); Piece; ++Piece)
	{
		Pieces.Add(*Piece);
	}
	// Each piece begins near the end of the one before.
	FVector End = Start->GetActorLocation();
	while (Pieces.Num() > 0)
	{
		int32 Next = 0;
		for (int32 Index = 1; Index < Pieces.Num(); ++Index)
		{
			if (FVector::DistSquared(Pieces[Index]->GetActorLocation(), End) < FVector::DistSquared(Pieces[Next]->GetActorLocation(), End))
			{
				Next = Index;
			}
		}
		const ACoursePiece* Piece = Pieces[Next];
		Pieces.RemoveAtSwap(Next);
		End = Piece->GetActorLocation() + Piece->GetActorForwardVector() * Piece->Length;
		for (const FVector& Point : { Piece->GetActorLocation(), End })
		{
			PathDistance.Add(Path.Num() > 0 ? PathDistance.Last() + FVector::Dist(Path.Last(), Point) : 0);
			Path.Add(Point);
		}
	}
}

FVector ARaceCamera::PathAt(double Distance) const
{
	const int32 Next = FMath::Clamp(Algo::LowerBound(PathDistance, Distance), 1, Path.Num() - 1);
	const double Share = FMath::GetRangePct(PathDistance[Next - 1], PathDistance[Next], Distance);
	return FMath::Lerp(Path[Next - 1], Path[Next], FMath::Clamp(Share, 0.0, 1.0));
}

FVector ARaceCamera::SmoothPathAt(double Distance) const
{
	FVector Sum = FVector::ZeroVector;
	for (int32 Step = -SmoothSteps; Step <= SmoothSteps; ++Step)
	{
		Sum += PathAt(Distance + SmoothReach * Step / SmoothSteps);
	}
	return Sum / (2 * SmoothSteps + 1);
}

void ARaceCamera::ShowFlyover(FMinimalViewInfo& Shot) const
{
	const double Share = FMath::InterpEaseInOut(0.0, 1.0, FMath::Clamp(Age / Duration, 0.0, 1.0), 1.4);
	const double Distance = Share * FMath::Max(0.0, PathDistance.Last() - FlyAhead - SmoothReach);
	Shot.Location = SmoothPathAt(Distance) + FVector(0, 0, FlyHeight);
	Shot.Rotation = (SmoothPathAt(Distance + FlyAhead) - Shot.Location).Rotation();
	Shot.FOV = FlyView;
	Shot.PostProcessSettings.bOverride_MotionBlurAmount = true;
	Shot.PostProcessSettings.MotionBlurAmount = FlyBlur;
	Shot.PostProcessBlendWeight = 1;
}

// The finish in slow motion

void ARaceCamera::Record(const ARunner& Runner)
{
	const FRobotPose Pose = Runner.GetRobot().GetPose();
	if (Recording.Num() > 0 && FVector::Dist(Recording.Last().Pose.Location, Pose.Location) > LongestStep)
	{
		Recording.Reset();
	}
	const double Now = GetWorld()->GetTimeSeconds();
	Recording.Add({ Now, Pose });
	const int32 Old = Algo::LowerBoundBy(Recording, Now - KeptSeconds, &FMoment::Time);
	Recording.RemoveAt(0, Old, EAllowShrinking::No);
}

void ARaceCamera::StartReplay(const ARaceState& Race, ARunner& Runner)
{
	if (Race.GetCheckpoints().IsEmpty() || Recording.Num() < 2)
	{
		return;
	}
	Finish = Race.GetCheckpoints().Last();
	const auto ToGate = [this](const FMoment& Moment)
	{
		return FMath::Abs(Finish->GetActorTransform().InverseTransformPosition(Moment.Pose.Location).X);
	};
	const FMoment* Crossing = Algo::MinElementBy(Recording, ToGate);
	CrossedAt = Crossing->Time;
	ReplayTime = FMath::Max(CrossedAt - ReplayBefore, Recording[0].Time);
	bGatePulsed = false;

	Double = GetWorld()->SpawnActor<ARobotDouble>();
	if (Double == nullptr)
	{
		return;
	}
	Color = Runner.GetPlayerState<ARunnerState>()->GetColor();
	Double->GetRobot().SetColor(Color);
	Runner.GetRobot().SetVisibility(false, true);
	Hidden = &Runner;
	StartView(EView::Replay);
}

void ARaceCamera::PlayReplay(float DeltaTime)
{
	const double ToGate = FMath::Abs(ReplayTime - CrossedAt) / ReplaySlowing;
	ReplayTime += DeltaTime * FMath::Lerp(ReplaySlowest, ReplaySpeed, FMath::SmoothStep(0.0, 1.0, ToGate));
	const int32 Next = FMath::Clamp(Algo::LowerBoundBy(Recording, ReplayTime, &FMoment::Time), 1, Recording.Num() - 1);
	const FMoment& From = Recording[Next - 1];
	const FMoment& To = Recording[Next];
	const double Share = FMath::Clamp(FMath::GetRangePct(From.Time, To.Time, ReplayTime), 0.0, 1.0);
	Double->GetRobot().SetPose(FRobotPose::Between(From.Pose, To.Pose, static_cast<float>(Share)));
	if (!bGatePulsed && ReplayTime >= CrossedAt)
	{
		bGatePulsed = true;
		Finish->Pulse(Color);
	}
}

void ARaceCamera::ShowReplay(FMinimalViewInfo& Shot) const
{
	const double Share = FMath::Clamp((ReplayTime - CrossedAt + ReplayBefore) / (ReplayBefore + ReplayAfter), 0.0, 1.0);
	const FVector Robot = Double->GetActorLocation() + RobotMiddle;
	Shot.Location = Finish->GetActorTransform().TransformPosition(ReplayPlace + ReplayMove * Share);
	const double Turn = FMath::SmoothStep(ReplayTurnFrom, ReplayTurnTo, ReplayTime - CrossedAt);
	const FVector Gate = Finish->GetActorTransform().TransformPosition(ReplayGateMiddle);
	Shot.Rotation = (FMath::Lerp(Gate, Robot, Turn) - Shot.Location).Rotation();
	Shot.FOV = FMath::Lerp(ReplayViewWide, ReplayViewClose, static_cast<float>(Turn));
	// Only the robot is sharp.
	FPostProcessSettings& Lens = Shot.PostProcessSettings;
	Lens.bOverride_DepthOfFieldFocalDistance = true;
	Lens.DepthOfFieldFocalDistance = static_cast<float>(FVector::Dist(Robot, Shot.Location));
	Lens.bOverride_DepthOfFieldFstop = true;
	Lens.DepthOfFieldFstop = ReplayFstop;
	Shot.PostProcessBlendWeight = 1;
}
