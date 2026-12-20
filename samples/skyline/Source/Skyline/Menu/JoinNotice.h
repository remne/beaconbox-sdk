// Copyright Remne Technologies AB.

#pragma once

#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class UJoining;
class ULook;

/** Covers the menu while the player joins a server: asks for the password and says what went wrong. */
class SJoinNotice : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SJoinNotice) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Arguments, UJoining& InJoining, const ULook& InLook);
	virtual ~SJoinNotice() override;

private:
	void Show();
	void Go();

	TWeakObjectPtr<UJoining> Joining;
	const ULook* Look = nullptr;
	FEditableTextBoxStyle TextStyle;
	TSharedPtr<SEditableTextBox> Password;
	FDelegateHandle Changed;
};
