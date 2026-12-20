// Copyright Remne Technologies AB.

#include "Runner/RunnerEffects.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Runner/Runner.h"
#include "Runner/RunnerMovement.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName ColorParameter(TEXT("User.Color"));
	const FName RateParameter(TEXT("User.Rate"));

	/** A dash starts above this share of its speed, and is over below the second. */
	constexpr double DashStarts = 0.8;
	constexpr double DashEnds = 0.6;
	/** The wheel and the wall meet this far to the side and below the robot's middle, in cm. */
	constexpr double WallDistance = 40;
	constexpr double WallDepth = 25;
	/** Speed lines appear between these speeds, in cm/s, up to this many in a second. */
	constexpr double LinesFrom = 1500;
	constexpr double LinesFull = 3000;
	constexpr float LinesMost = 260;
	/** This far before the camera, in cm. */
	constexpr double LinesAhead = 1100;
}

URunnerEffects::URunnerEffects()
{
	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> Dash(TEXT("/Game/Effects/NS_Dash.NS_Dash"));
	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> Wall(TEXT("/Game/Effects/NS_WallSparks.NS_WallSparks"));
	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> Speed(TEXT("/Game/Effects/NS_SpeedLines.NS_SpeedLines"));
	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> Wisp(TEXT("/Game/Effects/NS_Wisps.NS_Wisps"));
	DashSystem = Dash.Object;
	WallSystem = Wall.Object;
	SpeedSystem = Speed.Object;
	WispSystem = Wisp.Object;
}

UNiagaraComponent* URunnerEffects::Attach(UNiagaraSystem* System, USceneComponent& Parent) const
{
	return UNiagaraFunctionLibrary::SpawnSystemAttached(System, &Parent, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false, false);
}

void URunnerEffects::Show(const ARunner& Runner, const FLinearColor& Color, USceneComponent& Robot, USceneComponent& View)
{
	ShowDash(Runner, Color, Robot);
	ShowWall(Runner, Color, Robot);
	if (Runner.IsLocallyControlled())
	{
		ShowSpeed(Runner, View);
	}
}

void URunnerEffects::ShowDash(const ARunner& Runner, const FLinearColor& Color, USceneComponent& Robot)
{
	const double Speed = Runner.GetVelocity().Size2D() / Runner.GetRunnerMovement()->DashSpeed;
	const bool bWasDashing = bDashing;
	bDashing = Speed > (bDashing ? DashEnds : DashStarts);
	if (bDashing && !bWasDashing)
	{
		// One for each dash. It ends and goes by itself.
		if (UNiagaraComponent* Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(DashSystem, &Robot, NAME_None, FVector(-25, 0, 35), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true))
		{
			Trail->SetVariableLinearColor(ColorParameter, Color);
		}
	}
}

void URunnerEffects::ShowWall(const ARunner& Runner, const FLinearColor& Color, USceneComponent& Robot)
{
	const float Side = Runner.GetRunnerMovement()->WallSide();
	if (Side == 0)
	{
		if (WallSparks != nullptr)
		{
			WallSparks->Deactivate();
		}
		return;
	}
	if (WallSparks == nullptr)
	{
		WallSparks = Attach(WallSystem, Robot);
	}
	if (WallSparks == nullptr)
	{
		return;
	}
	// The sparks fly along the effect's X: backwards, away from the wall and a little up.
	const FVector ToWall = Runner.GetActorRightVector() * Side;
	const FVector Away = -Runner.GetActorForwardVector() - ToWall * 0.7 + FVector(0, 0, 0.35);
	WallSparks->SetWorldLocationAndRotation(Runner.GetActorLocation() + ToWall * WallDistance - FVector(0, 0, WallDepth), Away.Rotation());
	WallSparks->SetVariableLinearColor(ColorParameter, Color);
	if (!WallSparks->IsActive())
	{
		WallSparks->Activate();
	}
}

void URunnerEffects::ShowSpeed(const ARunner& Runner, USceneComponent& View)
{
	if (SpeedLines == nullptr)
	{
		SpeedLines = Attach(SpeedSystem, View);
		Wisps = Attach(WispSystem, *Runner.GetRootComponent());
		if (SpeedLines == nullptr || Wisps == nullptr)
		{
			return;
		}
		SpeedLines->SetRelativeLocation(FVector(LinesAhead, 0, 0));
		SpeedLines->Activate();
		// The wind does not turn with the runner.
		Wisps->SetUsingAbsoluteRotation(true);
		Wisps->Activate();
	}
	const double Speed = Runner.GetVelocity().Size();
	SpeedLines->SetVariableFloat(RateParameter, LinesMost * FMath::GetMappedRangeValueClamped(FVector2D(LinesFrom, LinesFull), FVector2D(0, 1), Speed));
}
