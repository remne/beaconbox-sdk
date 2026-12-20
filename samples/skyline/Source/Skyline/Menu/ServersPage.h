// Copyright Remne Technologies AB.

#pragma once

#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class UGameInstance;
class UJoining;
class ULook;
class UServerList;
struct FBeaconBoxServerEntry;

/** The server list. */
class SServersPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SServersPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook);
	virtual ~SServersPage() override;

private:
	TSharedRef<SWidget> MakeFilter(const FText& Text, bool* bValue);
	TSharedRef<SWidget> MakeRow(const FBeaconBoxServerEntry& Server);
	void Show();

	TWeakObjectPtr<UServerList> List;
	TWeakObjectPtr<UJoining> Joining;
	const ULook* Look = nullptr;
	FEditableTextBoxStyle TextStyle;
	TSharedPtr<SScrollBox> Rows;
	FDelegateHandle Changed;
};
