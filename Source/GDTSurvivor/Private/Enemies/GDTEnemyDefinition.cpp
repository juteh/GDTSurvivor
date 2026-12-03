#include "Enemies/GDTEnemyDefinition.h"

const FGDTEnemyTier& UGDTEnemyDefinition::GetTier(int32 TierIndex) const
{
	static const FGDTEnemyTier DefaultTier;
	if (Tiers.IsEmpty())
	{
		return DefaultTier;
	}
	return Tiers[FMath::Clamp(TierIndex, 0, Tiers.Num() - 1)];
}
