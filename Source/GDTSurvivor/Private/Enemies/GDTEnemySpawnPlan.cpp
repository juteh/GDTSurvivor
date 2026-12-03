#include "Enemies/GDTEnemySpawnPlan.h"

#include "Enemies/GDTEnemyDefinition.h"

UGDTEnemySpawnPlan::UGDTEnemySpawnPlan()
{
	FRichCurve* Curve = EnemyCountByIntensity.GetRichCurve();
	Curve->AddKey(0.f, 5.f);
	Curve->AddKey(100.f, 80.f);
}

int32 UGDTEnemySpawnPlan::GetTargetEnemyCount(float Intensity, int32 PlayerCount) const
{
	const float PerPlayer = EnemyCountByIntensity.GetRichCurveConst()->Eval(Intensity, 0.f);
	const float Count = PerPlayer * (1.f + ExtraPlayerFactor * FMath::Max(PlayerCount - 1, 0));
	return FMath::Clamp(FMath::RoundToInt(Count), 0, MaxEnemies);
}

const FGDTEnemySpawnEntry* UGDTEnemySpawnPlan::PickEntry(float Intensity) const
{
	float TotalWeight = 0.f;
	for (const FGDTEnemySpawnEntry& Entry : Entries)
	{
		if (Entry.Enemy && Intensity >= Entry.MinIntensity && Intensity <= Entry.MaxIntensity)
		{
			TotalWeight += Entry.Weight;
		}
	}
	if (TotalWeight <= 0.f)
	{
		return nullptr;
	}

	float Roll = FMath::FRand() * TotalWeight;
	for (const FGDTEnemySpawnEntry& Entry : Entries)
	{
		if (Entry.Enemy && Intensity >= Entry.MinIntensity && Intensity <= Entry.MaxIntensity)
		{
			Roll -= Entry.Weight;
			if (Roll <= 0.f)
			{
				return &Entry;
			}
		}
	}
	return nullptr;
}
