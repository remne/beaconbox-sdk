// Copyright Remne Technologies AB.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class UGameInstance;
class ULeaderboard;
class ULook;
struct FCourse;
enum class EBeaconBoxLeaderboardRange : uint8;
struct FBeaconBoxPlace;

/** The best times. */
class SLeaderboardPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLeaderboardPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, const UGameInstance& Game, const ULook& InLook);
	virtual ~SLeaderboardPage() override;

private:
	void Show();
	void ShowCourse(const FCourse& Course);
	TSharedRef<SWidget> MakeRangeButton(const FText& Text, EBeaconBoxLeaderboardRange Range);
	TSharedRef<SWidget> MakePageButton(const FText& Text, int32 Step);
	TSharedRef<SWidget> MakeRow(const FBeaconBoxPlace& Place);

	TWeakObjectPtr<ULeaderboard> Board;
	const ULook* Look = nullptr;
	TSharedPtr<SScrollBox> Rows;
	FDelegateHandle Changed;
};
