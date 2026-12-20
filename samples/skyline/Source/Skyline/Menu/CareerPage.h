// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class UCareer;
class UGameInstance;
class ULook;
struct FBeaconBoxAchievement;

/** The achievements and stats. */
class SCareerPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCareerPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook);
	virtual ~SCareerPage() override;

private:
	void Show();
	TSharedRef<SWidget> MakeStats();
	TSharedRef<SWidget> MakeRow(const FBeaconBoxAchievement& Achievement);

	TWeakObjectPtr<UCareer> Career;
	const ULook* Look = nullptr;
	TSharedPtr<SScrollBox> Rows;
	FDelegateHandle Changed;
};
