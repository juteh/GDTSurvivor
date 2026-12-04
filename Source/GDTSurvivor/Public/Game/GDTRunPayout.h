#pragma once

#include "CoreMinimal.h"

// Money for one run: DeliveredValue × (1 − Deaths × MalusPerDeath), rounded down. The malus stacks per death
// and stops at 100 %, so the payout is never negative.
GDTSURVIVOR_API int32 GDTComputeRunPayout(int32 DeliveredValue, int32 Deaths, float MalusPerDeath);
