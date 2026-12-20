// Copyright Remne Technologies AB.

#pragma once

#include "Camera/PlayerCameraManager.h"
#include "Course/CoursePath.h"
#include "Runner/Robot.h"
#include "RaceCamera.generated.h"

class ACheckpoint;
class ALoop;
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
	/** Watches from the side while the runner rides a loop, so that the player keeps the view. */
	void ShowLoop(FMinimalViewInfo& Shot, float DeltaTime);
	void ShowReplay(FMinimalViewInfo& Shot) const;

	EView View = EView::Runner;
	/** Seconds since the view began, and how long it is. */
	double Age = 0;
	double Duration = 0;
	float Black = 0;

	ERacePhase Phase{};
	bool bHasFinished = false;

	FCoursePath Path;

	/** The loop that is or was ridden, and how much of the view is beside it, from 0 to 1. */
	TWeakObjectPtr<const ALoop> Loop;
	double LoopShare = 0;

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
