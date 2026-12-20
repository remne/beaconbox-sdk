// Copyright Remne Technologies AB.

#include "OnlineCloudBeaconBox.h"

#include "BeaconBoxSubsystem.h"

bool FOnlineUserCloudBeaconBox::GetFileContents(const FUniqueNetId& UserId, const FString& FileName, TArray<uint8>& FileContents)
{
	const TArray<uint8>* Found = Identity->IsMe(UserId) ? Contents.Find(FileName) : nullptr;
	if (Found == nullptr)
	{
		return false;
	}
	FileContents = *Found;
	return true;
}

bool FOnlineUserCloudBeaconBox::ClearFiles(const FUniqueNetId& UserId)
{
	if (!Identity->IsMe(UserId))
	{
		return false;
	}
	Contents.Reset();
	return true;
}

bool FOnlineUserCloudBeaconBox::ClearFile(const FUniqueNetId& UserId, const FString& FileName)
{
	return Identity->IsMe(UserId) && Contents.Remove(FileName) > 0;
}

void FOnlineUserCloudBeaconBox::EnumerateUserFiles(const FUniqueNetId& UserId)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(UserId))
	{
		TriggerOnEnumerateUserFilesCompleteDelegates(false, UserId);
		return;
	}
	BeaconBox->CloudList(FBeaconBoxCloudListed::CreateSPLambda(this, [this, User = UserId.AsShared()](const FBeaconBoxResult& Result, const TArray<FBeaconBoxCloudFile>& Files)
	{
		if (Result.IsOk())
		{
			Headers.Reset();
			for (const FBeaconBoxCloudFile& File : Files)
			{
				Headers.Emplace(File.Path, File.Path, static_cast<int32>(FMath::Min<int64>(File.Size, MAX_int32)));
			}
		}
		TriggerOnEnumerateUserFilesCompleteDelegates(Result.IsOk(), *User);
	}));
}

void FOnlineUserCloudBeaconBox::GetUserFileList(const FUniqueNetId& UserId, TArray<FCloudFileHeader>& UserFiles)
{
	UserFiles = Identity->IsMe(UserId) ? Headers : TArray<FCloudFileHeader>();
}

bool FOnlineUserCloudBeaconBox::ReadUserFile(const FUniqueNetId& UserId, const FString& FileName)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(UserId))
	{
		TriggerOnReadUserFileCompleteDelegates(false, UserId, FileName);
		return false;
	}
	BeaconBox->CloudRead(FileName, FBeaconBoxCloudRead::CreateSPLambda(this, [this, User = UserId.AsShared(), FileName](const FBeaconBoxResult& Result, const TArray<uint8>& Data)
	{
		if (Result.IsOk())
		{
			Contents.Add(FileName, Data);
		}
		TriggerOnReadUserFileCompleteDelegates(Result.IsOk(), *User, FileName);
	}));
	return true;
}

bool FOnlineUserCloudBeaconBox::WriteUserFile(const FUniqueNetId& UserId, const FString& FileName, TArray<uint8>& FileContents, bool)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(UserId))
	{
		TriggerOnWriteUserFileCompleteDelegates(false, UserId, FileName);
		return false;
	}
	BeaconBox->CloudWrite(FileName, FileContents, FBeaconBoxDone::CreateSPLambda(this, [this, User = UserId.AsShared(), FileName, Written = FileContents](const FBeaconBoxResult& Result)
	{
		if (Result.IsOk())
		{
			Contents.Add(FileName, Written);
			TriggerOnWriteUserFileProgress64Delegates(Written.Num(), *User, FileName);
		}
		TriggerOnWriteUserFileCompleteDelegates(Result.IsOk(), *User, FileName);
	}));
	return true;
}

bool FOnlineUserCloudBeaconBox::DeleteUserFile(const FUniqueNetId& UserId, const FString& FileName, bool bShouldCloudDelete, bool bShouldLocallyDelete)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(UserId))
	{
		TriggerOnDeleteUserFileCompleteDelegates(false, UserId, FileName);
		return false;
	}
	if (bShouldLocallyDelete)
	{
		Contents.Remove(FileName);
	}
	if (!bShouldCloudDelete)
	{
		TriggerOnDeleteUserFileCompleteDelegates(true, UserId, FileName);
		return true;
	}
	BeaconBox->CloudDelete(FileName, FBeaconBoxDone::CreateSPLambda(this, [this, User = UserId.AsShared(), FileName](const FBeaconBoxResult& Result)
	{
		TriggerOnDeleteUserFileCompleteDelegates(Result.IsOk(), *User, FileName);
	}));
	return true;
}

bool FOnlineUserCloudBeaconBox::RequestUsageInfo(const FUniqueNetId& UserId)
{
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	if (BeaconBox == nullptr || !Identity->IsMe(UserId))
	{
		TriggerOnRequestUsageInfoCompleteDelegates(false, UserId, 0, {});
		return false;
	}
	BeaconBox->CloudList(FBeaconBoxCloudListed::CreateSPLambda(this, [this, User = UserId.AsShared()](const FBeaconBoxResult& Result, const TArray<FBeaconBoxCloudFile>& Files)
	{
		int64 Used = 0;
		for (const FBeaconBoxCloudFile& File : Files)
		{
			Used += File.Size;
		}
		TriggerOnRequestUsageInfoCompleteDelegates(Result.IsOk(), *User, Used, {});
	}));
	return true;
}
