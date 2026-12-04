#pragma once

#include "CoreMinimal.h"

// Damage of one projectile after the crit roll.
struct GDTSURVIVOR_API FGDTDamageRoll
{
	float Damage = 0.f;
	bool bCritical = false;
};

// Crit if Roll01 < CritChance; a crit multiplies the damage by CritMultiplier. Roll01 is a random value in [0, 1).
GDTSURVIVOR_API FGDTDamageRoll GDTRollDamage(float BaseDamage, float CritChance, float CritMultiplier, float Roll01);
