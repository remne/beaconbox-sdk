// Copyright Remne Technologies AB.

#include "Course/Courses.h"

#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "Skyline"

const TArray<FCourse>& Courses::All()
{
	static const TArray<FCourse> List = {
		{ TEXT("cloudbreak"), TEXT("Cloudbreak"), LOCTEXT("Cloudbreak", "Sunset above the clouds. A good start: nothing moves but you."), TEXT("/Game/Courses/Cloudbreak"), TEXT("S_Music") },
		{ TEXT("nightfall"), TEXT("Nightfall"), LOCTEXT("Nightfall", "The same city at night, and harder: platforms that move, laser bars, walls that switch off, and a loop."), TEXT("/Game/Courses/Nightfall"), TEXT("S_MusicNight") }
	};
	return List;
}

const FCourse& Courses::Of(const UWorld& World)
{
	const FString Name = UWorld::RemovePIEPrefix(World.GetMapName());
	const FCourse* Found = All().FindByPredicate([&Name](const FCourse& Course) { return Course.Name == Name; });
	return Found != nullptr ? *Found : All()[0];
}

#undef LOCTEXT_NAMESPACE
