// Copyright Remne Technologies AB.

#include "UI/Look.h"

#include "Engine/FontFace.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** A font with one face. The canvas draws only text whose font is a UFont. */
	UFont* FontOf(UObject* Owner, const UFontFace* Face)
	{
		UFont* Font = NewObject<UFont>(Owner);
		Font->FontCacheType = EFontCacheType::Runtime;
		FTypefaceEntry& Entry = Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
		Entry.Name = TEXT("Default");
		Entry.Font = FFontData(Face);
		return Font;
	}
}

ULook::ULook()
{
	static const ConstructorHelpers::FObjectFinder<UFontFace> DisplayFont(TEXT("/Game/UI/FF_Display.FF_Display"));
	static const ConstructorHelpers::FObjectFinder<UFontFace> LabelFont(TEXT("/Game/UI/FF_Label.FF_Label"));
	static const ConstructorHelpers::FObjectFinder<USoundBase> Button(TEXT("/Game/Sounds/S_Button.S_Button"));
	DisplayFace = DisplayFont.Object;
	LabelFace = LabelFont.Object;
	ButtonSound = Button.Object;
}

ULook& ULook::Get(const UObject& Context)
{
	return *Context.GetWorld()->GetGameInstance()->GetSubsystem<ULook>();
}

void ULook::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Display = FontOf(this, DisplayFace);
	Label = FontOf(this, LabelFace);
}
