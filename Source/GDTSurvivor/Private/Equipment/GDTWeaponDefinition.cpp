#include "Equipment/GDTWeaponDefinition.h"

UGDTWeaponDefinition::UGDTWeaponDefinition()
{
	SlotType = EGDTSlotType::PrimaryWeapon;
}

FGDTWeaponValues UGDTWeaponDefinition::GetValues(const TArray<FGDTWeaponEffect>& WeaponEffects) const
{
	auto Apply = [&WeaponEffects](EGDTWeaponStat Stat, float Base)
	{
		float Additive = 0.f;
		float Multiplier = 1.f;
		for (const FGDTWeaponEffect& Effect : WeaponEffects)
		{
			if (Effect.Stat == Stat)
			{
				Additive += Effect.Additive;
				Multiplier *= Effect.Multiplier;
			}
		}
		return (Base + Additive) * Multiplier;
	};

	FGDTWeaponValues Values;
	Values.ProjectileCount = FMath::Clamp(FMath::RoundToInt(Apply(EGDTWeaponStat::ProjectileCount, ProjectileCount)), 1, MaxProjectileCount);
	Values.SpreadAngle = FMath::Max(0.f, Apply(EGDTWeaponStat::SpreadAngle, SpreadAngle));
	Values.Damage = FMath::Max(0.f, Apply(EGDTWeaponStat::Damage, Damage));
	Values.FireInterval = FMath::Max(MinFireInterval, Apply(EGDTWeaponStat::FireInterval, FireInterval));
	return Values;
}

void UGDTWeaponDefinition::GetShotYaws(EGDTFireDirection InDirection, int32 Count, float Spread, TArray<float>& OutYaws)
{
	OutYaws.Reset();
	Count = FMath::Max(1, Count);
	const float Step = Count > 1 ? Spread / (Count - 1) : 0.f;
	const float First = Count > 1 ? -Spread / 2.f : 0.f;

	const TArray<float> Centers = InDirection == EGDTFireDirection::Sides ? TArray<float>{ -90.f, 90.f } : TArray<float>{ 0.f };
	for (const float Center : Centers)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			OutYaws.Add(Center + First + Index * Step);
		}
	}
	OutYaws.Sort();
}
