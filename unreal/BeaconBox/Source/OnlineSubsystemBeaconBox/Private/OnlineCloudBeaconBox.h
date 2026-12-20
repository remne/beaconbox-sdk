// Copyright Remne Technologies AB.

#pragma once

#include "Interfaces/OnlineUserCloudInterface.h"
#include "OnlineIdentityBeaconBox.h"

/** The player's cloud saves. File names may hold folders, such as slots/1.sav. */
class FOnlineUserCloudBeaconBox : public IOnlineUserCloud, public TSharedFromThis<FOnlineUserCloudBeaconBox, ESPMode::ThreadSafe>
{
public:
	explicit FOnlineUserCloudBeaconBox(const FOnlineIdentityBeaconBoxRef& InIdentity) : Identity(InIdentity) {}

	virtual bool GetFileContents(const FUniqueNetId& UserId, const FString& FileName, TArray<uint8>& FileContents) override;
	virtual bool ClearFiles(const FUniqueNetId& UserId) override;
	virtual bool ClearFile(const FUniqueNetId& UserId, const FString& FileName) override;
	virtual void EnumerateUserFiles(const FUniqueNetId& UserId) override;
	virtual void GetUserFileList(const FUniqueNetId& UserId, TArray<FCloudFileHeader>& UserFiles) override;
	virtual bool ReadUserFile(const FUniqueNetId& UserId, const FString& FileName) override;
	virtual bool WriteUserFile(const FUniqueNetId& UserId, const FString& FileName, TArray<uint8>& FileContents, bool bCompressBeforeUpload) override;
	/** A file is written whole or not at all, at once: nothing to cancel. */
	virtual void CancelWriteUserFile(const FUniqueNetId&, const FString&) override {}
	virtual bool DeleteUserFile(const FUniqueNetId& UserId, const FString& FileName, bool bShouldCloudDelete, bool bShouldLocallyDelete) override;
	virtual bool RequestUsageInfo(const FUniqueNetId& UserId) override;
	virtual void DumpCloudState(const FUniqueNetId&) override {}
	virtual void DumpCloudFileState(const FUniqueNetId&, const FString&) override {}

private:
	FOnlineIdentityBeaconBoxRef Identity;
	TArray<FCloudFileHeader> Headers;
	/** Contents that were read or written, until ClearFile. */
	TMap<FString, TArray<uint8>> Contents;
};
