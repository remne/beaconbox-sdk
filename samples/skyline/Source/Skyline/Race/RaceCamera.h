// Copyright Remne Technologies AB.

#pragma once

#include "Camera/PlayerCameraManager.h"
#include "Runner/Robot.h"
#include "RaceCamera.generated.h"

class ACheckpoint;
class ARaceState;
class ARunner;
enum class ERacePhase : uint8;

/**
 * The camera of one player. Most of the time it shows what the runner's own
 * camera sees. Before the race it flies over the course, and after the finish
 * it shows the last moments again in slow motion. The race itself never slows
 * down: the replay is a recording, shown with a double of the robot.
 */
UCLASS()
class SKYLINE_API ARaceCamera : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	bool IsFlying() const { return View == EView::Flyover; }
	/** Also in the short moment between the finish and its replay. */
	bool IsReplaying() const { return View == EView::Replay || ReplayFrom > 0; }
	/** Ends what is shown. False if there is nothing to skip. */
	bool Skip();

	virtual void UpdateCamera(float DeltaTime) override;

protected:
	virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;

private:
	enum class EView : uint8 { Runner, Flyover, Replay };

	struct FMoment
	{
		double Time;
		FRobotPose Pose;
	};

	void Follow(const ARaceState& Race, ARunner& Runner, float DeltaTime);
	void Record(const ARunner& Runner);
	void StartFlyover(const ARaceState& Race);
	void StartReplay(const ARaceState& Race, ARunner& Runner);
	void StartView(EView NewView);
	void EndView();
	void PlayReplay(float DeltaTime);
	/** Seconds until the view ends. */
	double SecondsLeft() const;
	/** Cuts go through a moment of black. */
	void Fade(float DeltaTime);

	void ShowFlyover(FMinimalViewInfo& Shot) const;
	void ShowReplay(FMinimalViewInfo& Shot) const;

	/** Along the pieces of the course, from the start. */
	void FindPath();
	FVector PathAt(double Distance) const;
	/** The same without its corners. */
	FVector SmoothPathAt(double Distance) const;

	EView View = EView::Runner;
	/** Seconds since the view began, and how long it is. */
	double Age = 0;
	double Duration = 0;
	float Black = 0;

	ERacePhase Phase{};
	bool bHasFinished = false;

	TArray<FVector> Path;
	/** How far along the path each of its points is. */
	TArray<double> PathDistance;

	TArray<FMoment> Recording;
	/** When the replay starts, or 0. */
	double ReplayFrom = 0;
	/** The moment that is shown, and the one in which the robot passes the gate. */
	double ReplayTime = 0;
	double CrossedAt = 0;
	bool bGatePulsed = false;

	UPROPERTY(Transient)
	TObjectPtr<ARobotDouble> Double;
	UPROPERTY(Transient)
	TObjectPtr<ACheckpoint> Finish;
	TWeakObjectPtr<ARunner> Hidden;
	FLinearColor Color;
};
