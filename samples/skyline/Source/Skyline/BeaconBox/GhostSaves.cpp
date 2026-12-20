// Copyright Remne Technologies AB.

#include "BeaconBox/GhostSaves.h"

#include "BeaconBoxSubsystem.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Race/GhostRace.h"
#include "Race/RaceState.h"

DEFINE_LOG_CATEGORY_STATIC(LogGhosts, Log, All);

namespace
{
	const FString Ending(TEXT(".ghost"));
	constexpr double MillisecondsPerSecond = 1000;
	/** On each course. Each player has only so much space in the cloud. */
	constexpr int32 MostSaved = 5;

	FString FolderOf(const FCourse& Course)
	{
		return FString::Printf(TEXT("ghosts/%s/"), *Course.Id);
	}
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
			if (File.Path.StartsWith(TEXT("ghosts/")) && File.Path.EndsWith(Ending) && Milliseconds > 0)
			{
				Saved.Add({ File.Path, Milliseconds / MillisecondsPerSecond, File.ModifiedAt });
			}
		}
		Saved.Sort([](const FSavedGhost& A, const FSavedGhost& B) { return A.FinishTime < B.FinishTime; });
		OnChanged.Broadcast();
		for (const FCourse& Course : Courses::All())
		{
			const TArray<FSavedGhost> Best = GetSaved(Course);
			const FRival& Rival = Rivals.FindOrAdd(Course.Id);
			if (!Rival.bChosen && Best.Num() > 0 && Best[0].Path != Rival.Path)
			{
				Load(Course, Best[0].Path);
			}
		}
	}));
}

TArray<FSavedGhost> UGhostSaves::GetSaved(const FCourse& Course) const
{
	return Saved.FilterByPredicate([Folder = FolderOf(Course)](const FSavedGhost& Ghost) { return Ghost.Path.StartsWith(Folder); });
}

const FGhost* UGhostSaves::GetRival(const FCourse& Course) const
{
	const FRival* Rival = Rivals.Find(Course.Id);
	return Rival != nullptr && Rival->Ghost.IsSet() ? &Rival->Ghost.GetValue() : nullptr;
}

FString UGhostSaves::GetRivalPath(const FCourse& Course) const
{
	const FRival* Rival = Rivals.Find(Course.Id);
	return Rival != nullptr ? Rival->Path : FString();
}

void UGhostSaves::Choose(const FCourse& Course, const FString& Path)
{
	Rivals.FindOrAdd(Course.Id).bChosen = true;
	Load(Course, Path);
}

void UGhostSaves::Load(const FCourse& Course, const FString& Path)
{
	FRival& Wanted = Rivals.FindOrAdd(Course.Id);
	Wanted.Path = Path;
	Wanted.Ghost.Reset();
	OnChanged.Broadcast();
	if (Path.IsEmpty())
	{
		return;
	}
	UBeaconBoxSubsystem::Get()->CloudRead(Path, FBeaconBoxCloudRead::CreateWeakLambda(this, [this, Path, Id = Course.Id](const FBeaconBoxResult& Result, const TArray<uint8>& File)
	{
		// The player may have chosen another one meanwhile.
		FRival& Rival = Rivals.FindOrAdd(Id);
		if (Path != Rival.Path)
		{
			return;
		}
		Problem = Result.Message;
		FGhost Loaded;
		if (Result.IsOk() && Loaded.FromFile(File))
		{
			Rival.Ghost = MoveTemp(Loaded);
			UE_LOG(LogGhosts, Log, TEXT("Racing against %s"), *Path);
		}
		else
		{
			Rival.Path.Empty();
			UE_LOG(LogGhosts, Warning, TEXT("%s cannot be used: %s"), *Path, *Result.Message);
		}
		OnChanged.Broadcast();
	}));
}

void UGhostSaves::Delete(const FString& Path)
{
	UBeaconBoxSubsystem::Get()->CloudDelete(Path, FBeaconBoxDone::CreateWeakLambda(this, [this, Path](const FBeaconBoxResult& Result)
	{
		for (TPair<FString, FRival>& Rival : Rivals)
		{
			if (Result.IsOk() && Path == Rival.Value.Path)
			{
				Rival.Value = FRival();
			}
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
	const FCourse& Course = Courses::Of(*Runner.GetWorld());
	const TArray<FSavedGhost> Best = GetSaved(Course);
	const bool bFull = Best.Num() >= MostSaved;
	if (bFull && Runner.FinishTime >= Best.Last().FinishTime)
	{
		return;
	}
	FGhost Ghost = Runner.GetWorld()->GetSubsystem<UGhostRace>()->GetRecording();
	if (Ghost.Moments.IsEmpty())
	{
		return;
	}
	Ghost.FinishTime = Runner.FinishTime;
	const FString Slowest = bFull ? Best.Last().Path : FString();
	const FString Path = FString::Printf(TEXT("%s%d%s"), *FolderOf(Course), FMath::RoundToInt32(Runner.FinishTime * MillisecondsPerSecond), *Ending);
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
