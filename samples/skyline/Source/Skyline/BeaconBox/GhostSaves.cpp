// Copyright Remne Technologies AB.

#include "BeaconBox/GhostSaves.h"

#include "BeaconBoxSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Race/GhostRace.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogGhosts, Log, All);

namespace
{
	const FString Folder(TEXT("ghosts/cloudbreak/"));
	const FString Ending(TEXT(".ghost"));
	constexpr double MillisecondsPerSecond = 1000;
	/** Each player has only so much space in the cloud. */
	constexpr int32 MostSaved = 5;
}

void UGhostSaves::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ARunnerState::OnFinished.AddUObject(this, &UGhostSaves::Finished);
	Refresh();
}

void UGhostSaves::Deinitialize()
{
	ARunnerState::OnFinished.RemoveAll(this);
	Super::Deinitialize();
}

void UGhostSaves::Refresh()
{
	UBeaconBoxSubsystem::Get()->CloudList(FBeaconBoxCloudListed::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const TArray<FBeaconBoxCloudFile>& Files)
	{
		Problem = Result.Message;
		Saved.Reset();
		for (const FBeaconBoxCloudFile& File : Files)
		{
			const double Milliseconds = FCString::Atod(*FPaths::GetBaseFilename(File.Path));
			if (File.Path.StartsWith(Folder) && File.Path.EndsWith(Ending) && Milliseconds > 0)
			{
				Saved.Add({ File.Path, Milliseconds / MillisecondsPerSecond, File.ModifiedAt });
			}
		}
		Saved.Sort([](const FSavedGhost& A, const FSavedGhost& B) { return A.FinishTime < B.FinishTime; });
		const bool bNewBest = !bChosen && Saved.Num() > 0 && Saved[0].Path != RivalPath;
		OnChanged.Broadcast();
		if (bNewBest)
		{
			Choose(Saved[0].Path);
			bChosen = false;
		}
	}));
}

void UGhostSaves::Choose(const FString& Path)
{
	bChosen = true;
	RivalPath = Path;
	Rival.Reset();
	OnChanged.Broadcast();
	if (Path.IsEmpty())
	{
		return;
	}
	UBeaconBoxSubsystem::Get()->CloudRead(Path, FBeaconBoxCloudRead::CreateWeakLambda(this, [this, Path](const FBeaconBoxResult& Result, const TArray<uint8>& File)
	{
		// The player may have chosen another one meanwhile.
		if (Path != RivalPath)
		{
			return;
		}
		Problem = Result.Message;
		FGhost Loaded;
		if (Result.IsOk() && Loaded.FromFile(File))
		{
			Rival = MoveTemp(Loaded);
			UE_LOG(LogGhosts, Log, TEXT("Racing against %s"), *Path);
		}
		else
		{
			RivalPath.Empty();
			UE_LOG(LogGhosts, Warning, TEXT("%s cannot be used: %s"), *Path, *Result.Message);
		}
		OnChanged.Broadcast();
	}));
}

void UGhostSaves::Delete(const FString& Path)
{
	UBeaconBoxSubsystem::Get()->CloudDelete(Path, FBeaconBoxDone::CreateWeakLambda(this, [this, Path](const FBeaconBoxResult& Result)
	{
		if (Result.IsOk() && Path == RivalPath)
		{
			Rival.Reset();
			RivalPath.Empty();
			bChosen = false;
		}
		Refresh();
	}));
}

void UGhostSaves::Finished(ARunnerState& Runner)
{
	const APlayerController* Player = Runner.GetPlayerController();
	if (Player == nullptr || !Player->IsLocalController() || Player->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	const bool bFull = Saved.Num() >= MostSaved;
	if (bFull && Runner.FinishTime >= Saved.Last().FinishTime)
	{
		return;
	}
	FGhost Ghost = Runner.GetWorld()->GetSubsystem<UGhostRace>()->GetRecording();
	if (Ghost.Moments.IsEmpty())
	{
		return;
	}
	Ghost.FinishTime = Runner.FinishTime;
	const FString Slowest = bFull ? Saved.Last().Path : FString();
	const FString Path = FString::Printf(TEXT("%s%d%s"), *Folder, FMath::RoundToInt32(Runner.FinishTime * MillisecondsPerSecond), *Ending);
	UBeaconBoxSubsystem::Get()->CloudWrite(Path, Ghost.ToFile(), FBeaconBoxDone::CreateWeakLambda(this, [this, Path, Slowest](const FBeaconBoxResult& Result)
	{
		UE_LOG(LogGhosts, Log, TEXT("%s: %s"), *Path, Result.IsOk() ? TEXT("saved") : *Result.Message);
		if (Result.IsOk() && !Slowest.IsEmpty())
		{
			Delete(Slowest);
		}
		else
		{
			Refresh();
		}
	}));
}
