#include "Game/GDTRunPayout.h"

int32 GDTComputeRunPayout(int32 DeliveredValue, int32 Deaths, float MalusPerDeath)
{
	const float Malus = FMath::Clamp(FMath::Max(0, Deaths) * FMath::Max(0.f, MalusPerDeath), 0.f, 1.f);
	// Integer math in permille, so float error cannot round a whole credit away.
	const int64 KeepPermille = FMath::RoundToInt(1000.f * (1.f - Malus));
	return static_cast<int32>(FMath::Max<int64>(0, DeliveredValue) * KeepPermille / 1000);
}
