// Copyright Remne Technologies AB.

#include "Race/Ghost.h"

#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	/** Changes when the format or the course does. */
	constexpr int32 Version = 1;
	constexpr int32 MostMoments = 20000;

	void Exchange(FArchive& File, FGhost::FMoment& Moment)
	{
		File << Moment.Location.X << Moment.Location.Y << Moment.Location.Z;
		// Two bytes for an angle are enough.
		for (float* Angle : { &Moment.Rotation.Pitch, &Moment.Rotation.Yaw, &Moment.Rotation.Roll })
		{
			uint16 Short = FRotator3f::CompressAxisToShort(*Angle);
			File << Short;
			*Angle = FRotator3f::DecompressAxisFromShort(Short);
		}
	}
}

FTransform FGhost::At(double Time) const
{
	check(Moments.Num() > 0);
	const double Place = FMath::Clamp(Time / Step, 0.0, Moments.Num() - 1.0);
	const int32 Index = FMath::FloorToInt32(Place);
	const FMoment& From = Moments[Index];
	const FMoment& To = Moments[FMath::Min(Index + 1, Moments.Num() - 1)];
	const double Share = Place - Index;
	const FQuat Rotation = FQuat::Slerp(FQuat(FRotator(From.Rotation)), FQuat(FRotator(To.Rotation)), Share);
	return FTransform(Rotation, FMath::Lerp(FVector(From.Location), FVector(To.Location), Share));
}

TArray<uint8> FGhost::ToFile() const
{
	TArray<uint8> Bytes;
	FMemoryWriter File(Bytes);
	int32 Format = Version;
	float Time = FinishTime;
	int32 Count = Moments.Num();
	File << Format << Time << Count;
	for (FMoment Moment : Moments)
	{
		Exchange(File, Moment);
	}
	return Bytes;
}

bool FGhost::FromFile(const TArray<uint8>& Bytes)
{
	FMemoryReader File(Bytes);
	int32 Format = 0;
	int32 Count = 0;
	File << Format << FinishTime << Count;
	if (File.IsError() || Format != Version || Count < 1 || Count > MostMoments)
	{
		return false;
	}
	Moments.SetNum(Count);
	for (FMoment& Moment : Moments)
	{
		Exchange(File, Moment);
	}
	return !File.IsError();
}
