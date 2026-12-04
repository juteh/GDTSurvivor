#include "Combat/GDTDamageRoll.h"

FGDTDamageRoll GDTRollDamage(float BaseDamage, float CritChance, float CritMultiplier, float Roll01)
{
	FGDTDamageRoll Result;
	Result.bCritical = Roll01 < CritChance;
	Result.Damage = Result.bCritical ? BaseDamage * CritMultiplier : BaseDamage;
	return Result;
}
